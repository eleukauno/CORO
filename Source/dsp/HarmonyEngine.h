// CORO - motor de armonias (sin dependencias de JUCE, se puede testear offline)
#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace coro
{
constexpr float kPi = 3.14159265358979f;
constexpr int kNumVoices = 8;

inline int floorDiv (int a, int b) { int q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) --q; return q; }
inline int posMod (int a, int b)   { int m = a % b; return m < 0 ? m + b : m; }

//==============================================================================
// Pitch shifter por linea de retardo con dos lecturas cruzadas (ventana Hann).
// Latencia baja y un caracter levemente "chorus" que le queda bien a un coro.
class PitchShifter
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        int needed = (int) (sr * 0.20) + 8;          // 200 ms de margen
        size = 1; while (size < needed) size <<= 1;
        mask = size - 1;
        buffer.assign ((size_t) size, 0.0f);
        window = (float) (sr * 0.045);               // ventana de 45 ms
        minDelay = (float) (sr * 0.002);
        reset();
    }

    void reset()
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writePos = 0; phase = 0.0f; ratio = targetRatio;
    }

    void setRatio (float r, bool immediate = false) { targetRatio = r; if (immediate) ratio = r; }
    void setGlideCoef (float c) { glideCoef = c; }

    // extraDelay: retardo adicional en samples (humanizado)
    float process (float x, float extraDelay)
    {
        buffer[(size_t) writePos] = x;

        ratio += (targetRatio - ratio) * glideCoef;

        phase += (1.0f - ratio) / window;
        phase -= std::floor (phase);
        float p2 = phase + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;

        const float base = minDelay + extraDelay;
        const float g1 = 0.5f - 0.5f * std::cos (2.0f * kPi * phase);
        const float g2 = 1.0f - g1;

        const float y = g1 * read (base + phase * window) + g2 * read (base + p2 * window);
        writePos = (writePos + 1) & mask;
        return y;
    }

private:
    float read (float delay) const
    {
        float pos = (float) writePos - delay;
        while (pos < 0.0f) pos += (float) size;
        const int i1 = (int) pos;
        const float f = pos - (float) i1;
        const float y0 = buffer[(size_t) ((i1 - 1) & mask)];
        const float y1 = buffer[(size_t) (i1 & mask)];
        const float y2 = buffer[(size_t) ((i1 + 1) & mask)];
        const float y3 = buffer[(size_t) ((i1 + 2) & mask)];
        // Hermite 4 puntos
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    std::vector<float> buffer;
    int size = 0, mask = 0, writePos = 0;
    double sampleRate = 44100.0;
    float window = 2000.0f, minDelay = 88.0f;
    float phase = 0.0f, ratio = 1.0f, targetRatio = 1.0f, glideCoef = 0.01f;
};

//==============================================================================
// Detector de tono YIN sobre una version decimada de la voz.
class PitchDetector
{
public:
    void prepare (double sr)
    {
        decim = std::max (1, (int) std::lround (sr / 24000.0));
        dsr = sr / decim;
        tauMax = (int) (dsr / 65.0);       // ~65 Hz grave
        tauMin = (int) (dsr / 1100.0);     // ~1100 Hz agudo
        win = std::max (512, tauMax + 16);
        ring.assign ((size_t) (win + tauMax + 4), 0.0f);
        lin.assign (ring.size(), 0.0f);
        diff.assign ((size_t) tauMax + 2, 0.0f);
        hop = (int) (dsr * 0.008);
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        ringPos = 0; acc = 0.0f; accCount = 0; hopCount = 0;
        hz.store (0.0f); voiced.store (false);
    }

    void push (float x)
    {
        acc += x;
        if (++accCount < decim) return;
        ring[(size_t) ringPos] = acc / (float) decim;
        ringPos = (ringPos + 1) % (int) ring.size();
        acc = 0.0f; accCount = 0;
        if (++hopCount >= hop) { hopCount = 0; analyse(); }
    }

    float getHz() const      { return hz.load(); }
    bool  isVoiced() const   { return voiced.load(); }

private:
    void analyse()
    {
        const int n = (int) ring.size();
        double energy = 0.0;
        for (int i = 0; i < n; ++i)
        {
            lin[(size_t) i] = ring[(size_t) ((ringPos + i) % n)];
            energy += lin[(size_t) i] * lin[(size_t) i];
        }
        if (energy / n < 1.0e-6) { voiced.store (false); return; }  // ~ -60 dBFS

        diff[0] = 1.0f;
        double running = 0.0;
        int found = -1;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            double s = 0.0;
            const float* a = lin.data();
            const float* b = lin.data() + tau;
            for (int j = 0; j < win; ++j) { const float d = a[j] - b[j]; s += d * d; }
            running += s;
            diff[(size_t) tau] = running > 0.0 ? (float) (s * tau / running) : 1.0f;
        }
        for (int tau = std::max (2, tauMin); tau < tauMax; ++tau)
        {
            if (diff[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < tauMax && diff[(size_t) tau + 1] < diff[(size_t) tau]) ++tau;
                found = tau; break;
            }
        }
        if (found < 0) { voiced.store (false); return; }

        float t = (float) found;
        const float s0 = diff[(size_t) found - 1], s1 = diff[(size_t) found], s2 = diff[(size_t) found + 1];
        const float den = s0 + s2 - 2.0f * s1;
        if (std::abs (den) > 1.0e-9f) t += 0.5f * (s0 - s2) / den;

        hz.store ((float) (dsr / t));
        voiced.store (true);
    }

    std::vector<float> ring, lin, diff;
    int ringPos = 0, decim = 2, win = 512, tauMax = 300, tauMin = 20, hop = 200, hopCount = 0, accCount = 0;
    float acc = 0.0f;
    double dsr = 24000.0;
    std::atomic<float> hz { 0.0f };
    std::atomic<bool>  voiced { false };
};

//==============================================================================
namespace scales
{
    // Escalas de 7 notas
    inline const std::array<std::array<int, 7>, 7>& table()
    {
        static const std::array<std::array<int, 7>, 7> t {{
            { 0, 2, 4, 5, 7, 9, 11 },   // Mayor
            { 0, 2, 3, 5, 7, 8, 10 },   // Menor natural
            { 0, 2, 3, 5, 7, 8, 11 },   // Menor armonica
            { 0, 2, 3, 5, 7, 9, 10 },   // Dorica
            { 0, 1, 3, 5, 7, 8, 10 },   // Frigia
            { 0, 2, 4, 5, 7, 9, 10 },   // Mixolidia
            { 0, 1, 3, 5, 6, 8, 10 },   // Locria
        }};
        return t;
    }

    // Intervalo en semitonos -> cantidad de grados de la escala (3ra = 2 grados, 5ta = 4...)
    inline int semisToDegrees (int semis)
    {
        static const int map[12] = { 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 };
        const int o = floorDiv (semis, 12);
        return map[semis - 12 * o] + 7 * o;
    }

    // Desplazamiento en semitonos para armonizar la nota "midiNote" dentro de la escala
    inline int diatonicShift (int midiNote, int key, int scaleIdx, int semis)
    {
        const auto& sc = table()[(size_t) std::clamp (scaleIdx, 0, 6)];
        const int pc = posMod (midiNote - key, 12);
        int bestDeg = 0, bestDelta = 99;
        for (int d = 0; d < 7; ++d)
        {
            int delta = sc[(size_t) d] - pc;
            if (delta > 6) delta -= 12;
            if (delta < -6) delta += 12;
            if (std::abs (delta) < std::abs (bestDelta)) { bestDelta = delta; bestDeg = d; }
        }
        const int snapped = midiNote + bestDelta;
        const int octave = floorDiv (snapped - key, 12);
        const int target = bestDeg + semisToDegrees (semis);
        const int to = floorDiv (target, 7);
        const int td = target - 7 * to;
        const int targetNote = key + 12 * (octave + to) + sc[(size_t) td];
        return targetNote - snapped;
    }
}

//==============================================================================
struct VoiceParams
{
    bool  on = false;
    int   semis = 0;       // -24..+24
    float gain = 1.0f;     // lineal
    float pan = 0.0f;      // -1..1
    float detuneCents = 0.0f;
    bool  doubled = false;
};

struct GlobalParams
{
    bool  scaleMode = true;
    int   key = 0;          // 0 = Do
    int   scale = 0;
    float width = 1.0f;     // 0..1.5
    float humanize = 0.4f;  // 0..1
    float glideMs = 40.0f;
    float lowCutHz = 120.0f;
};

class HarmonyEngine
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        detector.prepare (sr);
        uint32_t seed = 0x9E3779B9u;
        auto rnd = [&seed] { seed = seed * 1664525u + 1013904223u; return (float) ((seed >> 8) & 0xFFFF) / 65535.0f; };
        for (int v = 0; v < kNumVoices; ++v)
        {
            auto& vs = voices[(size_t) v];
            vs.main.prepare (sr);
            vs.dbl.prepare (sr);
            vs.randDelay = rnd();
            vs.randDelay2 = rnd();
            vs.lfoRate = 0.13f + 0.37f * rnd();
            vs.lfoPhase = rnd();
            vs.dblDetune = 6.0f + 6.0f * rnd();
            vs.gainSm = 0.0f; vs.dblSm = 0.0f;
            vs.panL = vs.panR = 0.7071f;
        }
        gainCoef = 1.0f - std::exp (-1.0f / (float) (0.015 * sr));
        hpL = hpR = {};
        updateHighPass();
        lastShift.fill (0);
        haveNote = false;
    }

    void setParams (const GlobalParams& g, const std::array<VoiceParams, kNumVoices>& v)
    {
        const bool hpChanged = std::abs (g.lowCutHz - global.lowCutHz) > 0.5f;
        global = g; vp = v;
        if (hpChanged) updateHighPass();
        const float glideCoef = 1.0f - std::exp (-1.0f / (float) (std::max (1.0f, global.glideMs) * 0.001 * sampleRate));
        for (auto& vs : voices) { vs.main.setGlideCoef (glideCoef); vs.dbl.setGlideCoef (glideCoef); }
    }

    // in: mono de la voz principal; outL/outR: solo el coro (se suma)
    void process (const float* in, float* outL, float* outR, int n)
    {
        updateRatios();
        const float humanMs = global.humanize * 28.0f;
        const float lfoDepth = (float) (sampleRate * 0.0012) * global.humanize;
        for (int v = 0; v < kNumVoices; ++v)
        {
            auto& vs = voices[(size_t) v];
            const auto& p = vp[(size_t) v];
            const float pan = std::clamp (p.pan * global.width, -1.0f, 1.0f);
            const float a = (pan + 1.0f) * 0.25f * kPi;
            vs.panL = std::cos (a); vs.panR = std::sin (a);
            const float dpan = std::clamp ((std::abs (p.pan) < 1.0e-4f ? 0.45f : -p.pan) * global.width, -1.0f, 1.0f);
            const float b = (dpan + 1.0f) * 0.25f * kPi;
            vs.dPanL = std::cos (b); vs.dPanR = std::sin (b);
            vs.baseDelay = (float) (sampleRate * 0.001) * (2.0f + humanMs * vs.randDelay);
            vs.dblDelay  = (float) (sampleRate * 0.001) * (9.0f + humanMs * (0.5f + vs.randDelay2));
            vs.lfoInc = vs.lfoRate / (float) sampleRate;
        }

        float choirPeak[kNumVoices] = {};
        for (int i = 0; i < n; ++i)
        {
            const float x = in[i];
            detector.push (x);
            const float xf = highPass (x);
            float l = 0.0f, r = 0.0f;
            for (int v = 0; v < kNumVoices; ++v)
            {
                auto& vs = voices[(size_t) v];
                const auto& p = vp[(size_t) v];
                const float tg = p.on ? p.gain : 0.0f;
                const float td = (p.on && p.doubled) ? p.gain * 0.8f : 0.0f;
                vs.gainSm += (tg - vs.gainSm) * gainCoef;
                vs.dblSm  += (td - vs.dblSm)  * gainCoef;

                vs.lfoPhase += vs.lfoInc; if (vs.lfoPhase >= 1.0f) vs.lfoPhase -= 1.0f;
                const float lfo = std::sin (2.0f * kPi * vs.lfoPhase) * lfoDepth;

                const float y = vs.main.process (xf, vs.baseDelay + lfoDepth + lfo);
                const float yd = vs.dbl.process (xf, vs.dblDelay + lfoDepth - lfo);

                const float s = y * vs.gainSm;
                const float sd = yd * vs.dblSm;
                l += s * vs.panL + sd * vs.dPanL;
                r += s * vs.panR + sd * vs.dPanR;
                choirPeak[v] = std::max (choirPeak[v], std::abs (s) + std::abs (sd));
            }
            outL[i] += l;
            outR[i] += r;
        }
        for (int v = 0; v < kNumVoices; ++v)
        {
            float m = meters[(size_t) v].load();
            m = std::max (choirPeak[v], m * 0.85f);
            meters[(size_t) v].store (m);
        }
    }

    float getDetectedHz() const { return detector.isVoiced() ? detector.getHz() : 0.0f; }
    float getMeter (int v) const { return meters[(size_t) v].load(); }
    int   getCurrentShift (int v) const { return currentShift[(size_t) v].load(); }

private:
    struct Voice
    {
        PitchShifter main, dbl;
        float randDelay = 0, randDelay2 = 0, lfoRate = 0.2f, lfoPhase = 0, lfoInc = 0, dblDetune = 8;
        float gainSm = 0, dblSm = 0, panL = 0.7f, panR = 0.7f, dPanL = 0.7f, dPanR = 0.7f;
        float baseDelay = 0, dblDelay = 0;
    };

    struct Biquad { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0; };

    void updateHighPass()
    {
        const float f = std::clamp (global.lowCutHz, 20.0f, 1000.0f);
        const float w = 2.0f * kPi * f / (float) sampleRate;
        const float cw = std::cos (w), sw = std::sin (w);
        const float alpha = sw / (2.0f * 0.7071f);
        const float a0 = 1.0f + alpha;
        Biquad c;
        c.b0 = (1.0f + cw) * 0.5f / a0; c.b1 = -(1.0f + cw) / a0; c.b2 = c.b0;
        c.a1 = -2.0f * cw / a0; c.a2 = (1.0f - alpha) / a0;
        c.z1 = hpL.z1; c.z2 = hpL.z2;
        hpL = c;
    }

    float highPass (float x)
    {
        auto& c = hpL;
        const float y = c.b0 * x + c.z1;
        c.z1 = c.b1 * x - c.a1 * y + c.z2;
        c.z2 = c.b2 * x - c.a2 * y;
        return y;
    }

    void updateRatios()
    {
        const float hz = detector.isVoiced() ? detector.getHz() : 0.0f;
        int note = lastNote;
        if (hz > 40.0f)
        {
            const float midi = 69.0f + 12.0f * std::log2 (hz / 440.0f);
            const int rounded = (int) std::lround (midi);
            // histeresis para que no salte entre notas vecinas
            if (! haveNote || std::abs (midi - (float) lastNote) > 0.65f) { note = rounded; lastNote = note; haveNote = true; }
        }

        for (int v = 0; v < kNumVoices; ++v)
        {
            const auto& p = vp[(size_t) v];
            int shift = p.semis;
            if (global.scaleMode)
            {
                if (haveNote) { shift = scales::diatonicShift (note, global.key, global.scale, p.semis); lastShift[(size_t) v] = shift; }
                else shift = lastShift[(size_t) v] != 0 ? lastShift[(size_t) v] : p.semis;
            }
            currentShift[(size_t) v].store (shift);
            auto& vs = voices[(size_t) v];
            vs.main.setRatio (std::exp2 (((float) shift + p.detuneCents / 100.0f) / 12.0f));
            vs.dbl.setRatio  (std::exp2 (((float) shift + (p.detuneCents - vs.dblDetune) / 100.0f) / 12.0f));
        }
    }

    double sampleRate = 44100.0;
    PitchDetector detector;
    std::array<Voice, kNumVoices> voices;
    std::array<VoiceParams, kNumVoices> vp {};
    GlobalParams global;
    std::array<int, kNumVoices> lastShift {};
    std::array<std::atomic<float>, kNumVoices> meters {};
    std::array<std::atomic<int>, kNumVoices> currentShift {};
    Biquad hpL, hpR;
    float gainCoef = 0.01f;
    int lastNote = 60;
    bool haveNote = false;
};
} // namespace coro
