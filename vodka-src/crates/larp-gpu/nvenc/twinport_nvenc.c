/* TwinPort Remote (R5): H.264 by NVENC straight from the runner's D3D12 device.
 *
 * A thin C layer over NVIDIA's own header (nvEncodeAPI.h, FFmpeg
 * nv-codec-headers n12.2.72.0, MIT; see PROVENANCE.txt) so the struct layouts
 * are NVIDIA's, not a hand translation. D3D12 objects stay opaque pointers:
 * the Rust side (src/nvenc.rs) makes the textures, buffers and fences.
 *
 * Per frame, in slot s (an NV12 texture and a read-back bitstream buffer):
 * tp_nvenc_encode maps both and queues the picture; the encoder waits on the
 * input fence on the card and signals the output fence when done (on D3D12,
 * mapping gives no synchronisation of its own). Once the output fence is
 * reached, tp_nvenc_lock gives the bitstream and tp_nvenc_unlock frees the slot.
 */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "nvEncodeAPI.h"

#define TP_SLOTS 4

typedef NVENCSTATUS(NVENCAPI *create_fn)(NV_ENCODE_API_FUNCTION_LIST *);
typedef NVENCSTATUS(NVENCAPI *max_version_fn)(uint32_t *);

typedef struct {
    NV_ENC_REGISTERED_PTR in_reg, out_reg;
    NV_ENC_INPUT_PTR in_map, out_map;
    NV_ENC_INPUT_RESOURCE_D3D12 in_res;
    NV_ENC_OUTPUT_RESOURCE_D3D12 out_res;
    int mapped;
} tp_slot;

typedef struct {
    NV_ENCODE_API_FUNCTION_LIST api;
    void *encoder;
    uint32_t width, height, frame;
    tp_slot slots[TP_SLOTS];
} tp_nvenc;

static void say(char *err, size_t len, const char *what, NVENCSTATUS status) {
    if (err && len) snprintf(err, len, "%s (NVENCSTATUS %d)", what, (int)status);
}

/* NULL on failure, with the reason in err. */
void *tp_nvenc_open(void *device, uint32_t width, uint32_t height, uint32_t fps, uint32_t bitrate,
                                          char *err, size_t err_len) {
    HMODULE dll = LoadLibraryW(L"nvEncodeAPI64.dll");
    if (!dll) { say(err, err_len, "nvEncodeAPI64.dll not found (no NVIDIA driver)", 0); return NULL; }
    max_version_fn max_version = (max_version_fn)GetProcAddress(dll, "NvEncodeAPIGetMaxSupportedVersion");
    create_fn create = (create_fn)GetProcAddress(dll, "NvEncodeAPICreateInstance");
    if (!max_version || !create) { say(err, err_len, "nvEncodeAPI64.dll lacks its entry points", 0); return NULL; }
    uint32_t have = 0;
    NVENCSTATUS st = max_version(&have);
    uint32_t want = (NVENCAPI_MAJOR_VERSION << 4) | NVENCAPI_MINOR_VERSION;
    if (st != NV_ENC_SUCCESS || have < want) {
        if (err && err_len) snprintf(err, err_len, "driver NVENC API %u.%u, 12.2 needed (status %d)", have >> 4, have & 15, (int)st);
        return NULL;
    }
    tp_nvenc *e = (tp_nvenc *)calloc(1, sizeof *e);
    if (!e) return NULL;
    e->width = width; e->height = height;
    e->api.version = NV_ENCODE_API_FUNCTION_LIST_VER;
    if ((st = create(&e->api)) != NV_ENC_SUCCESS) { say(err, err_len, "NvEncodeAPICreateInstance", st); free(e); return NULL; }

    NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS open;
    memset(&open, 0, sizeof open);
    open.version = NV_ENC_OPEN_ENCODE_SESSION_EX_PARAMS_VER;
    open.deviceType = NV_ENC_DEVICE_TYPE_DIRECTX;
    open.device = device;
    open.apiVersion = NVENCAPI_VERSION;
    if ((st = e->api.nvEncOpenEncodeSessionEx(&open, &e->encoder)) != NV_ENC_SUCCESS) {
        say(err, err_len, "nvEncOpenEncodeSessionEx on the D3D12 device", st);
        free(e);
        return NULL;
    }

    static NV_ENC_PRESET_CONFIG preset; /* large: off the stack; opened once */
    memset(&preset, 0, sizeof preset);
    preset.version = NV_ENC_PRESET_CONFIG_VER;
    preset.presetCfg.version = NV_ENC_CONFIG_VER;
    st = e->api.nvEncGetEncodePresetConfigEx(e->encoder, NV_ENC_CODEC_H264_GUID, NV_ENC_PRESET_P1_GUID,
                                             NV_ENC_TUNING_INFO_ULTRA_LOW_LATENCY, &preset);
    if (st != NV_ENC_SUCCESS) { say(err, err_len, "nvEncGetEncodePresetConfigEx", st); goto fail; }
    NV_ENC_CONFIG *config = &preset.presetCfg;
    config->profileGUID = NV_ENC_H264_PROFILE_BASELINE_GUID; /* what the WebRTC side offers (42e01f) */
    config->gopLength = NVENC_INFINITE_GOPLENGTH;            /* key frames on demand only */
    config->frameIntervalP = 1;                              /* no B frames */
    config->rcParams.rateControlMode = NV_ENC_PARAMS_RC_CBR;
    config->rcParams.averageBitRate = bitrate;
    config->rcParams.maxBitRate = bitrate;
    config->rcParams.vbvBufferSize = bitrate / (fps ? fps : 30); /* one frame: low latency */
    config->rcParams.vbvInitialDelay = config->rcParams.vbvBufferSize;
    config->encodeCodecConfig.h264Config.idrPeriod = NVENC_INFINITE_GOPLENGTH;
    config->encodeCodecConfig.h264Config.repeatSPSPPS = 1;

    static NV_ENC_INITIALIZE_PARAMS init;
    memset(&init, 0, sizeof init);
    init.version = NV_ENC_INITIALIZE_PARAMS_VER;
    init.encodeGUID = NV_ENC_CODEC_H264_GUID;
    init.presetGUID = NV_ENC_PRESET_P1_GUID;
    init.encodeWidth = init.darWidth = init.maxEncodeWidth = width;
    init.encodeHeight = init.darHeight = init.maxEncodeHeight = height;
    init.frameRateNum = fps ? fps : 30;
    init.frameRateDen = 1;
    init.enablePTD = 1;
    init.encodeConfig = config;
    init.tuningInfo = NV_ENC_TUNING_INFO_ULTRA_LOW_LATENCY;
    init.bufferFormat = NV_ENC_BUFFER_FORMAT_NV12; /* needed with D3D12 */
    if ((st = e->api.nvEncInitializeEncoder(e->encoder, &init)) != NV_ENC_SUCCESS) {
        say(err, err_len, "nvEncInitializeEncoder (H.264 P1 ultra-low-latency, NV12)", st);
        goto fail;
    }
    return e;
fail:
    e->api.nvEncDestroyEncoder(e->encoder);
    free(e);
    return NULL;
}

/* Registers slot s: an NV12 texture (layout COMMON when encoded) and a read-back buffer of `bytes`. */
int tp_nvenc_register(void *handle, uint32_t s, void *texture, void *bitstream, uint32_t bytes) {
    tp_nvenc *e = (tp_nvenc *)handle;
    if (s >= TP_SLOTS) return NV_ENC_ERR_INVALID_PARAM;
    tp_slot *slot = &e->slots[s];
    static NV_ENC_REGISTER_RESOURCE reg;
    memset(&reg, 0, sizeof reg);
    reg.version = NV_ENC_REGISTER_RESOURCE_VER;
    reg.resourceType = NV_ENC_INPUT_RESOURCE_TYPE_DIRECTX;
    reg.width = e->width;
    reg.height = e->height;
    reg.resourceToRegister = texture;
    reg.bufferFormat = NV_ENC_BUFFER_FORMAT_NV12;
    reg.bufferUsage = NV_ENC_INPUT_IMAGE;
    NVENCSTATUS st = e->api.nvEncRegisterResource(e->encoder, &reg);
    if (st != NV_ENC_SUCCESS) return st;
    slot->in_reg = reg.registeredResource;
    memset(&reg, 0, sizeof reg);
    reg.version = NV_ENC_REGISTER_RESOURCE_VER;
    reg.resourceType = NV_ENC_INPUT_RESOURCE_TYPE_DIRECTX;
    reg.width = bytes;
    reg.height = 1;
    reg.resourceToRegister = bitstream;
    reg.bufferFormat = NV_ENC_BUFFER_FORMAT_U8;
    reg.bufferUsage = NV_ENC_OUTPUT_BITSTREAM;
    st = e->api.nvEncRegisterResource(e->encoder, &reg);
    if (st != NV_ENC_SUCCESS) {
        e->api.nvEncUnregisterResource(e->encoder, slot->in_reg);
        slot->in_reg = NULL;
        return st;
    }
    slot->out_reg = reg.registeredResource;
    return NV_ENC_SUCCESS;
}

/* Queues slot s's picture: waits (on the card) for in_fence >= wait, signals out_fence = signal when encoded. */
int tp_nvenc_encode(void *handle, uint32_t s, void *in_fence, uint64_t wait, void *out_fence,
                                          uint64_t signal, int key) {
    tp_nvenc *e = (tp_nvenc *)handle;
    if (s >= TP_SLOTS || e->slots[s].mapped || !e->slots[s].in_reg) return NV_ENC_ERR_INVALID_PARAM;
    tp_slot *slot = &e->slots[s];
    NV_ENC_MAP_INPUT_RESOURCE map;
    memset(&map, 0, sizeof map);
    map.version = NV_ENC_MAP_INPUT_RESOURCE_VER;
    map.registeredResource = slot->in_reg;
    NVENCSTATUS st = e->api.nvEncMapInputResource(e->encoder, &map);
    if (st != NV_ENC_SUCCESS) return st;
    slot->in_map = map.mappedResource;
    memset(&map, 0, sizeof map);
    map.version = NV_ENC_MAP_INPUT_RESOURCE_VER;
    map.registeredResource = slot->out_reg;
    if ((st = e->api.nvEncMapInputResource(e->encoder, &map)) != NV_ENC_SUCCESS) {
        e->api.nvEncUnmapInputResource(e->encoder, slot->in_map);
        return st;
    }
    slot->out_map = map.mappedResource;

    memset(&slot->in_res, 0, sizeof slot->in_res);
    slot->in_res.version = NV_ENC_INPUT_RESOURCE_D3D12_VER;
    slot->in_res.pInputBuffer = slot->in_map;
    slot->in_res.inputFencePoint.version = NV_ENC_FENCE_POINT_D3D12_VER;
    slot->in_res.inputFencePoint.pFence = in_fence;
    slot->in_res.inputFencePoint.waitValue = wait;
    slot->in_res.inputFencePoint.bWait = 1;
    memset(&slot->out_res, 0, sizeof slot->out_res);
    slot->out_res.version = NV_ENC_OUTPUT_RESOURCE_D3D12_VER;
    slot->out_res.pOutputBuffer = slot->out_map;
    slot->out_res.outputFencePoint.version = NV_ENC_FENCE_POINT_D3D12_VER;
    slot->out_res.outputFencePoint.pFence = out_fence;
    slot->out_res.outputFencePoint.signalValue = signal;
    slot->out_res.outputFencePoint.bSignal = 1;

    static NV_ENC_PIC_PARAMS pic;
    memset(&pic, 0, sizeof pic);
    pic.version = NV_ENC_PIC_PARAMS_VER;
    pic.inputWidth = e->width;
    pic.inputHeight = e->height;
    pic.inputPitch = e->width;
    pic.encodePicFlags = key ? (NV_ENC_PIC_FLAG_FORCEIDR | NV_ENC_PIC_FLAG_OUTPUT_SPSPPS) : 0;
    pic.frameIdx = e->frame;
    pic.inputTimeStamp = e->frame++;
    pic.inputBuffer = &slot->in_res;
    pic.outputBitstream = &slot->out_res;
    pic.bufferFmt = NV_ENC_BUFFER_FORMAT_NV12;
    pic.pictureStruct = NV_ENC_PIC_STRUCT_FRAME;
    st = e->api.nvEncEncodePicture(e->encoder, &pic);
    if (st != NV_ENC_SUCCESS && st != NV_ENC_ERR_NEED_MORE_INPUT) {
        e->api.nvEncUnmapInputResource(e->encoder, slot->out_map);
        e->api.nvEncUnmapInputResource(e->encoder, slot->in_map);
        return st;
    }
    slot->mapped = 1;
    return NV_ENC_SUCCESS;
}

/* Slot s's bitstream, once its output fence is reached. *key is 1 for an IDR picture. */
int tp_nvenc_lock(void *handle, uint32_t s, const void **data, uint32_t *size, int *key) {
    tp_nvenc *e = (tp_nvenc *)handle;
    if (s >= TP_SLOTS || !e->slots[s].mapped) return NV_ENC_ERR_INVALID_PARAM;
    static NV_ENC_LOCK_BITSTREAM lock;
    memset(&lock, 0, sizeof lock);
    lock.version = NV_ENC_LOCK_BITSTREAM_VER;
    lock.outputBitstream = &e->slots[s].out_res;
    NVENCSTATUS st = e->api.nvEncLockBitstream(e->encoder, &lock);
    if (st != NV_ENC_SUCCESS) return st;
    *data = lock.bitstreamBufferPtr;
    *size = lock.bitstreamSizeInBytes;
    *key = lock.pictureType == NV_ENC_PIC_TYPE_IDR;
    return NV_ENC_SUCCESS;
}

/* Ends slot s's frame (after tp_nvenc_lock, or instead of it to drop the frame). */
void tp_nvenc_unlock(void *handle, uint32_t s, int locked) {
    tp_nvenc *e = (tp_nvenc *)handle;
    if (s >= TP_SLOTS || !e->slots[s].mapped) return;
    tp_slot *slot = &e->slots[s];
    if (locked) e->api.nvEncUnlockBitstream(e->encoder, &slot->out_res);
    e->api.nvEncUnmapInputResource(e->encoder, slot->out_map);
    e->api.nvEncUnmapInputResource(e->encoder, slot->in_map);
    slot->mapped = 0;
}

const char *tp_nvenc_last_error(void *handle) {
    tp_nvenc *e = (tp_nvenc *)handle;
    return e && e->encoder ? e->api.nvEncGetLastErrorString(e->encoder) : "";
}
