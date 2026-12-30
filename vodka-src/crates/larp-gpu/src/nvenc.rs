//! TwinPort Remote (R5): the second view encoded to H.264 by NVENC on the
//! runner's own D3D12 device (`nvenc/twinport_nvenc.c`), straight from the
//! NV12 picture the card made (`crate::coopview::record_nv12`): no pixel
//! reaches the CPU. The access units go to the host through a shared ring,
//! [`RING_NAME`]; the host sends them as they are. Any failure (no NVIDIA
//! card, an old driver) leaves the R4 path: NV12 pixels in the shared frame.
//!
//! Each slot of the second view's read backs (`Host::read_view`) has an NV12
//! texture and a read-back bitstream buffer here. The read back's list copies
//! the picture into the texture; the encoder waits on the card for that
//! list's fence and signals [`Encoder::done`] when the unit is written; a
//! later present takes the units whose signal was reached, in order.

use std::collections::VecDeque;
use std::ffi::c_void;
use std::sync::OnceLock;
use std::sync::atomic::{AtomicU32, AtomicU64, Ordering, fence};

use windows::Win32::Graphics::Direct3D12::*;
use windows::Win32::Graphics::Dxgi::Common::{DXGI_FORMAT_NV12, DXGI_FORMAT_R8_UNORM, DXGI_FORMAT_R8G8_UNORM, DXGI_SAMPLE_DESC};
use windows::core::Interface;

unsafe extern "C" {
    fn tp_nvenc_open(device: *mut c_void, width: u32, height: u32, fps: u32, bitrate: u32, err: *mut u8, err_len: usize) -> *mut c_void;
    fn tp_nvenc_register(e: *mut c_void, slot: u32, texture: *mut c_void, bitstream: *mut c_void, bytes: u32) -> i32;
    fn tp_nvenc_encode(e: *mut c_void, slot: u32, in_fence: *mut c_void, wait: u64, out_fence: *mut c_void, signal: u64, key: i32) -> i32;
    fn tp_nvenc_lock(e: *mut c_void, slot: u32, data: *mut *const u8, size: *mut u32, key: *mut i32) -> i32;
    fn tp_nvenc_unlock(e: *mut c_void, slot: u32, locked: i32);
    fn tp_nvenc_last_error(e: *mut c_void) -> *const std::ffi::c_char;
}

/// The ring's name and shape: a 4096-byte header ([`RingHeader`]), then
/// [`UNITS`] slots of [`UNIT_BYTES`], each a [`Unit`] then its bytes at +64.
pub const RING_NAME: &str = "Local\\TwinPortSecondViewH264";
pub const RING_MAGIC: u32 = u32::from_le_bytes(*b"TPH1");
const HEADER_BYTES: usize = 4096;
const UNITS: usize = 8;
const UNIT_BYTES: usize = 1 << 20;
const UNIT_HEAD: usize = 64;
/// The encoder's read-back buffer for one unit (a key frame at 720p is a few hundred KB).
const BITSTREAM_BYTES: u32 = 2 << 20;
const SLOTS: usize = 4;
const BITRATE: u32 = 6_000_000;

#[repr(C)]
struct RingHeader {
    magic: u32,
    version: u32,
    /// Units written since the start; unit n (from 1) is in slot (n - 1) % UNITS.
    written: AtomicU64,
    /// Bumped by the host to ask for a key frame (a new viewer, a unit lost).
    key_asked: AtomicU32,
    width: u32,
    height: u32,
    units: u32,
    unit_bytes: u32,
}

#[repr(C)]
struct Unit {
    /// n once unit n is whole, 0 while it is written.
    number: AtomicU64,
    len: u32,
    key: u32,
    frame: u64,
    written_us: u64,
}
const _: () = assert!(std::mem::size_of::<RingHeader>() == 40 && std::mem::size_of::<Unit>() == 32);

/// Whether the second view is encoded here (`TWINPORT_VIEW_ENCODE=off`: the R4 path).
pub(crate) fn wanted() -> bool {
    crate::coopview::nv12_size().is_some() && !std::env::var("TWINPORT_VIEW_ENCODE").is_ok_and(|v| v.eq_ignore_ascii_case("off"))
}

fn ring() -> Option<*mut u8> {
    static VIEW: OnceLock<usize> = OnceLock::new();
    let at = *VIEW.get_or_init(|| {
        use windows_sys::Win32::Foundation::INVALID_HANDLE_VALUE;
        use windows_sys::Win32::System::Memory::{CreateFileMappingW, FILE_MAP_ALL_ACCESS, MapViewOfFile, PAGE_READWRITE};
        let name: Vec<u16> = RING_NAME.encode_utf16().chain([0]).collect();
        let size = (HEADER_BYTES + UNITS * UNIT_BYTES) as u64;
        // SAFETY: a page-file mapping of our own (or the host's, same size); the name is terminated.
        unsafe {
            let mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, std::ptr::null(), PAGE_READWRITE, (size >> 32) as u32, size as u32, name.as_ptr());
            if mapping.is_null() {
                return 0;
            }
            // The mapping stays for the run: its handle is never closed.
            let view = MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, 0);
            view.Value as usize
        }
    });
    (at != 0).then_some(at as *mut u8)
}

struct Slot {
    texture: ID3D12Resource,
    #[allow(dead_code)] // never read here: held so the buffer NVENC writes into stays alive while registered
    bitstream: ID3D12Resource,
}

pub(crate) struct Encoder {
    raw: *mut c_void,
    size: [u32; 2],
    slots: Vec<Option<Slot>>,
    done: ID3D12Fence,
    signalled: u64,
    /// The ring's `key_asked` last acted on, and whether the next unit must be a key frame.
    asked: u32,
    key_next: bool,
    /// Units in the air, oldest first: slot, frame, the value `done` reaches.
    in_air: VecDeque<(usize, u64, u64)>,
    written: u64,
    start: std::time::Instant,
}

// SAFETY: the encoder is used under the presenter's lock only; D3D12 objects are free-threaded.
unsafe impl Send for Encoder {}

impl Encoder {
    /// An encoder of the second view's size on `device`, or None (said once) where NVENC cannot.
    pub(crate) fn open(device: &ID3D12Device) -> Option<Self> {
        let size = crate::coopview::nv12_size()?;
        let base = ring()?;
        let mut err = [0u8; 256];
        // SAFETY: a live device; `err` is as long as said.
        let raw = unsafe { tp_nvenc_open(device.as_raw(), size[0], size[1], 30, BITRATE, err.as_mut_ptr(), err.len()) };
        if raw.is_null() {
            let why = String::from_utf8_lossy(&err[..err.iter().position(|&b| b == 0).unwrap_or(err.len())]).into_owned();
            tracing::warn!("TwinPort second view: no NVENC on the card ({why}); NV12 pixels go to the shared frame instead (R4)");
            return None;
        }
        // SAFETY: plain creation.
        let done: ID3D12Fence = unsafe { device.CreateFence(0, D3D12_FENCE_FLAG_NONE) }.ok()?;
        // SAFETY: the ring spans its header; only this thread writes it but for `key_asked`.
        let asked = unsafe {
            let header = &mut *(base as *mut RingHeader);
            header.magic = RING_MAGIC;
            header.version = 1;
            header.width = size[0];
            header.height = size[1];
            header.units = UNITS as u32;
            header.unit_bytes = UNIT_BYTES as u32;
            header.key_asked.load(Ordering::Acquire)
        };
        tracing::info!(width = size[0], height = size[1], bitrate = BITRATE, ring = RING_NAME, "TwinPort second view: H.264 by NVENC on the card (R5)");
        Some(Self {
            raw,
            size,
            slots: (0..SLOTS).map(|_| None).collect(),
            done,
            signalled: 0,
            asked,
            key_next: true,
            in_air: VecDeque::new(),
            written: 0,
            start: std::time::Instant::now(),
        })
    }

    fn last_error(&self) -> String {
        // SAFETY: a live encoder; NVENC's own terminated string.
        unsafe { std::ffi::CStr::from_ptr(tp_nvenc_last_error(self.raw)) }.to_string_lossy().into_owned()
    }

    /// Slot `i`'s texture and buffer, made and registered the first time.
    fn slot(&mut self, device: &ID3D12Device, i: usize) -> Option<&Slot> {
        if i >= SLOTS {
            return None;
        }
        if self.slots[i].is_none() {
            let [width, height] = self.size;
            let make = |heap: D3D12_HEAP_TYPE, desc: D3D12_RESOURCE_DESC, state: D3D12_RESOURCE_STATES| {
                let props = D3D12_HEAP_PROPERTIES { Type: heap, ..Default::default() };
                let mut made: Option<ID3D12Resource> = None;
                // SAFETY: plain creation.
                unsafe { device.CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, &desc, state, None, &mut made) }.ok()?;
                let made = made?;
                crate::hostmem::committed(crate::hostmem::Pool::Diagnostics, &props, &made);
                Some(made)
            };
            let texture = make(
                D3D12_HEAP_TYPE_DEFAULT,
                D3D12_RESOURCE_DESC {
                    Dimension: D3D12_RESOURCE_DIMENSION_TEXTURE2D,
                    Width: u64::from(width),
                    Height: height,
                    DepthOrArraySize: 1,
                    MipLevels: 1,
                    Format: DXGI_FORMAT_NV12,
                    SampleDesc: DXGI_SAMPLE_DESC { Count: 1, Quality: 0 },
                    ..Default::default()
                },
                D3D12_RESOURCE_STATE_COMMON,
            )?;
            let bitstream = make(
                D3D12_HEAP_TYPE_READBACK,
                D3D12_RESOURCE_DESC {
                    Dimension: D3D12_RESOURCE_DIMENSION_BUFFER,
                    Width: u64::from(BITSTREAM_BYTES),
                    Height: 1,
                    DepthOrArraySize: 1,
                    MipLevels: 1,
                    SampleDesc: DXGI_SAMPLE_DESC { Count: 1, Quality: 0 },
                    Layout: D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
                    ..Default::default()
                },
                D3D12_RESOURCE_STATE_COPY_DEST,
            )?;
            // SAFETY: a live encoder and live resources, kept with the slot for the run.
            let status = unsafe { tp_nvenc_register(self.raw, i as u32, texture.as_raw(), bitstream.as_raw(), BITSTREAM_BYTES) };
            if status != 0 {
                tracing::warn!(status, error = self.last_error(), "TwinPort second view: NVENC refused a slot's texture or buffer");
                return None;
            }
            self.slots[i] = Some(Slot { texture, bitstream });
        }
        self.slots[i].as_ref()
    }

    /// Records into `list` the copy of the NV12 picture in `buffer` (written
    /// by the pass in the same list, `footprint` from `record_nv12`) to slot `i`'s texture.
    pub(crate) fn record_copy(
        &mut self,
        device: &ID3D12Device,
        list: &ID3D12GraphicsCommandList,
        i: usize,
        buffer: &ID3D12Resource,
        footprint: &D3D12_PLACED_SUBRESOURCE_FOOTPRINT,
    ) -> bool {
        use crate::barriers as b;
        let Some(slot) = self.slot(device, i) else { return false };
        let f = footprint.Footprint;
        let planes = [
            (0, D3D12_SUBRESOURCE_FOOTPRINT { Format: DXGI_FORMAT_R8_UNORM, Width: f.Width, Height: f.Height, Depth: 1, RowPitch: f.RowPitch }),
            (
                u64::from(f.RowPitch) * u64::from(f.Height),
                D3D12_SUBRESOURCE_FOOTPRINT { Format: DXGI_FORMAT_R8G8_UNORM, Width: f.Width / 2, Height: f.Height / 2, Depth: 1, RowPitch: f.RowPitch },
            ),
        ];
        b::record_global(list, b::Global { sync: [b::SYNC_COMPUTE_SHADING, b::SYNC_COPY], access: [b::ACCESS_UNORDERED_ACCESS, b::ACCESS_COPY_SOURCE] });
        let [to, back] = b::around(&slot.texture, b::WHOLE, b::LAYOUT_COMMON, b::ACCESS_COPY_DEST);
        b::record_textures(list, &[to]);
        for (plane, (offset, footprint)) in planes.into_iter().enumerate() {
            // SAFETY: an open list; locations naming live resources.
            unsafe {
                let dst = D3D12_TEXTURE_COPY_LOCATION {
                    pResource: std::mem::transmute_copy(&slot.texture),
                    Type: D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
                    Anonymous: D3D12_TEXTURE_COPY_LOCATION_0 { SubresourceIndex: plane as u32 },
                };
                let src = D3D12_TEXTURE_COPY_LOCATION {
                    pResource: std::mem::transmute_copy(buffer),
                    Type: D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT,
                    Anonymous: D3D12_TEXTURE_COPY_LOCATION_0 { PlacedFootprint: D3D12_PLACED_SUBRESOURCE_FOOTPRINT { Offset: offset, Footprint: footprint } },
                };
                list.CopyTextureRegion(&dst, 0, 0, 0, &src, None);
            }
        }
        b::record_textures(list, &[back]);
        true
    }

    /// Queues slot `i`'s picture once `fence` reaches `wait` (the list that copied it). False: the encoder failed.
    pub(crate) fn encode(&mut self, i: usize, frame: u64, fence: &ID3D12Fence, wait: u64) -> bool {
        let started = std::time::Instant::now();
        // SAFETY: the ring's header; `key_asked` is the host's to write.
        let asked = ring().map_or(self.asked, |base| unsafe { &*(base as *const RingHeader) }.key_asked.load(Ordering::Acquire));
        let key = self.key_next || asked != self.asked;
        self.asked = asked;
        self.signalled += 1;
        // SAFETY: a live encoder; slot `i` registered (`record_copy`); live fences.
        let status = unsafe { tp_nvenc_encode(self.raw, i as u32, fence.as_raw(), wait, self.done.as_raw(), self.signalled, key.into()) };
        crate::coopview::PUBLISH_US.fetch_add(started.elapsed().as_micros() as u64, Ordering::Relaxed);
        if status != 0 {
            tracing::warn!(status, error = self.last_error(), "TwinPort second view: NVENC failed a picture; back to NV12 pixels in the shared frame (R4)");
            return false;
        }
        self.key_next = false;
        self.in_air.push_back((i, frame, self.signalled));
        true
    }

    /// Writes the units whose encoding is done to the ring, oldest first,
    /// and calls `freed` with each one's slot.
    pub(crate) fn drain(&mut self, mut freed: impl FnMut(usize)) {
        // SAFETY: a live fence.
        let reached = unsafe { self.done.GetCompletedValue() };
        while let Some(&(i, frame, signal)) = self.in_air.front()
            && signal <= reached
        {
            self.in_air.pop_front();
            let started = std::time::Instant::now();
            let (mut data, mut size, mut key) = (std::ptr::null(), 0u32, 0i32);
            // SAFETY: a live encoder; slot `i`'s unit is done (its signal was reached).
            let status = unsafe { tp_nvenc_lock(self.raw, i as u32, &mut data, &mut size, &mut key) };
            if status == 0 {
                // SAFETY: NVENC's locked bytes, until the unlock below.
                let bytes = unsafe { std::slice::from_raw_parts(data, size as usize) };
                if !self.write(frame, bytes, key != 0) {
                    self.key_next = true;
                }
            } else {
                self.key_next = true;
                tracing::warn!(status, error = self.last_error(), "TwinPort second view: an NVENC unit could not be read");
            }
            // SAFETY: as above; the slot is free for a new picture after this.
            unsafe { tp_nvenc_unlock(self.raw, i as u32, i32::from(status == 0)) };
            crate::coopview::PUBLISH_US.fetch_add(started.elapsed().as_micros() as u64, Ordering::Relaxed);
            freed(i);
        }
    }

    /// Unit number `written + 1` into the ring; false where it does not fit.
    fn write(&mut self, frame: u64, bytes: &[u8], key: bool) -> bool {
        let Some(base) = ring() else { return false };
        if bytes.len() > UNIT_BYTES - UNIT_HEAD {
            tracing::warn!(bytes = bytes.len(), "TwinPort second view: an H.264 unit is larger than the ring's slot; a key frame follows");
            return false;
        }
        let n = self.written + 1;
        // SAFETY: the ring spans its header and UNITS slots; only this thread writes them.
        unsafe {
            let at = base.add(HEADER_BYTES + (n as usize - 1) % UNITS * UNIT_BYTES);
            let unit = &mut *(at as *mut Unit);
            unit.number.store(0, Ordering::Relaxed);
            fence(Ordering::Release);
            unit.len = bytes.len() as u32;
            unit.key = key.into();
            unit.frame = frame;
            unit.written_us = self.start.elapsed().as_micros() as u64;
            std::ptr::copy_nonoverlapping(bytes.as_ptr(), at.add(UNIT_HEAD), bytes.len());
            unit.number.store(n, Ordering::Release);
            (*(base as *const RingHeader)).written.store(n, Ordering::Release);
        }
        self.written = n;
        crate::coopview::PUBLISHED.fetch_add(1, Ordering::Relaxed);
        ENCODED_BYTES.fetch_add(bytes.len() as u64, Ordering::Relaxed);
        true
    }
}

/// Bytes of H.264 written to the ring since the start.
pub(crate) static ENCODED_BYTES: AtomicU64 = AtomicU64::new(0);
