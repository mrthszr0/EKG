#include "audio.hpp"

#ifdef __3DS__
#include <3ds.h>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ekg3ds {
namespace audio {

namespace {

constexpr int   kRate        = 22050;
constexpr int   kTickLen     = 220;   // 10 ms
constexpr int   kConfLen     = 1100;  // 50 ms
constexpr int   kErrLen      = 2400;  // 110 ms
constexpr int   kBeepLen     = 1200;  // 54 ms ICU QRS pulse beep
constexpr float kTwoPi       = 6.28318530f;

enum Slot : int {
    kSlotTick = 0,
    kSlotConf = 1,
    kSlotErr  = 2,
    kSlotBeep = 3,
    kSlotCnt  = 4
};

bool        g_ready  = false;
bool        g_failed = false;
int16_t*    g_pcm[kSlotCnt] = {nullptr, nullptr, nullptr, nullptr};
ndspWaveBuf g_wbuf[kSlotCnt]{};

int16_t clamp_pcm(float s) {
    int v = static_cast<int>(s * 32767.0f);
    if (v >  32767) v =  32767;
    if (v < -32767) v = -32767;
    return static_cast<int16_t>(v);
}

bool ensure_init() {
    if (g_ready)  return true;
    if (g_failed) return false;

    if (R_FAILED(ndspInit())) {
        g_failed = true;
        return false;
    }

    const int lens[kSlotCnt] = {kTickLen, kConfLen, kErrLen, kBeepLen};
    for (int s = 0; s < kSlotCnt; ++s) {
        g_pcm[s] = static_cast<int16_t*>(linearAlloc(static_cast<size_t>(lens[s]) * sizeof(int16_t)));
        if (!g_pcm[s]) {
            for (int k = 0; k < s; ++k) { linearFree(g_pcm[k]); g_pcm[k] = nullptr; }
            ndspExit();
            g_failed = true;
            return false;
        }
    }

    // 1. Soft UI tick
    for (int i = 0; i < kTickLen; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kTickLen);
        float env = std::exp(-7.5f * t) * 0.5f * (1.0f - std::cos(kTwoPi * t));
        float ph  = kTwoPi * (500.0f - 160.0f * t) * (static_cast<float>(i) / static_cast<float>(kRate));
        g_pcm[kSlotTick][i] = clamp_pcm(std::sin(ph) * env * 0.16f);
    }

    // 2. Pleasant rising two-note confirm chime
    for (int i = 0; i < kConfLen; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate);
        float t   = static_cast<float>(i) / static_cast<float>(kConfLen);
        float f   = (t < 0.45f) ? 660.0f : 990.0f;
        float env = (t < 0.45f) ? std::exp(-7.0f * t) : std::exp(-6.5f * (t - 0.45f));
        g_pcm[kSlotConf][i] = clamp_pcm(std::sin(kTwoPi * f * sec) * env * 0.22f);
    }

    // 3. Soft low double-pulse wrong answer tone
    for (int i = 0; i < kErrLen; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate);
        float t   = static_cast<float>(i) / static_cast<float>(kErrLen);
        float env = std::exp(-4.5f * t) * std::sin(3.14159265f * t);
        g_pcm[kSlotErr][i] = clamp_pcm((std::sin(kTwoPi * 240.0f * sec) * 0.18f + std::sin(kTwoPi * 185.0f * sec) * 0.10f) * env);
    }

    // 4. Clean clinical ICU QRS pulse monitor beep (880 Hz pure sine with smooth cosine ramps)
    for (int i = 0; i < kBeepLen; ++i) {
        float sec = static_cast<float>(i) / static_cast<float>(kRate);
        float ramp = 1.0f;
        if (i < 80) ramp = static_cast<float>(i) / 80.0f;
        else if (i > kBeepLen - 160) ramp = static_cast<float>(kBeepLen - i) / 160.0f;
        g_pcm[kSlotBeep][i] = clamp_pcm(std::sin(kTwoPi * 880.0f * sec) * ramp * 0.13f);
    }

    for (int s = 0; s < kSlotCnt; ++s) {
        DSP_FlushDataCache(g_pcm[s], static_cast<u32>(lens[s] * sizeof(int16_t)));
        std::memset(&g_wbuf[s], 0, sizeof(g_wbuf[s]));
        g_wbuf[s].data_vaddr = g_pcm[s];
        g_wbuf[s].nsamples   = static_cast<u32>(lens[s]);
    }

    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    for (int ch = 0; ch < 2; ++ch) {
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, static_cast<float>(kRate));
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        float mix[12] = {0.42f, 0.42f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        ndspChnSetMix(ch, mix);
    }

    g_ready = true;
    return true;
}

void trigger(int ch, int slot, bool enabled) {
    if (!enabled) return;
    if (!ensure_init() || !g_pcm[slot]) return;
    ndspChnWaveBufClear(ch);
    g_wbuf[slot].status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(ch, &g_wbuf[slot]);
}

} // namespace

void init() {}

void exit() {
    if (!g_ready) return;
    ndspChnWaveBufClear(0);
    ndspChnWaveBufClear(1);
    for (int s = 0; s < kSlotCnt; ++s) {
        if (g_pcm[s]) { linearFree(g_pcm[s]); g_pcm[s] = nullptr; }
    }
    ndspExit();
    g_ready = false;
}

void play_tick(bool enabled)     { trigger(0, kSlotTick, enabled); }
void play_confirm(bool enabled)  { trigger(0, kSlotConf, enabled); }
void play_error(bool enabled)    { trigger(0, kSlotErr,  enabled); }
void play_qrs_beep(bool enabled) { trigger(1, kSlotBeep, enabled); } // Dedicated channel 1 so monitor beep never cuts UI clicks!

} // namespace audio
} // namespace ekg3ds
#else
namespace ekg3ds {
namespace audio {
void init() {}
void exit() {}
void play_tick(bool) {}
void play_confirm(bool) {}
void play_error(bool) {}
void play_qrs_beep(bool) {}
} // namespace audio
} // namespace ekg3ds
#endif
