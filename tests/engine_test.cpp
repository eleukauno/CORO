// Test offline del motor: genera una "voz" sintetica, la armoniza y escribe WAVs
#include "../Source/dsp/HarmonyEngine.h"
#include <cstdio>
#include <cstring>
#include <chrono>

static void writeWav (const char* path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path, "wb");
    const int n = (int) L.size(), ch = 2, bytes = n * ch * 2;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (ch); w32 (sr); w32 (sr * ch * 2); w16 (ch * 2); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (bytes);
    for (int i = 0; i < n; ++i)
        for (float s : { L[(size_t) i], R[(size_t) i] })
            w16 ((uint16_t) (int16_t) std::lround (std::clamp (s, -1.0f, 1.0f) * 32767.0f));
    std::fclose (f);
}

int main (int argc, char** argv)
{
    const int sr = 48000;
    const int voiceIdx = argc > 1 ? std::atoi (argv[1]) : 0; // semis para test de una voz
    const bool scaleMode = argc > 2 ? std::atoi (argv[2]) != 0 : true;
    // Melodia en Do mayor: C4 D4 E4 F4 G4 A4 B4 C5, 0.6 s cada una
    const int notes[] = { 60, 62, 64, 65, 67, 69, 71, 72 };
    const int noteLen = (int) (0.6 * sr);
    const int n = noteLen * 8;
    std::vector<float> in ((size_t) n);
    double ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const int k = i / noteLen;
        const double hz = 440.0 * std::pow (2.0, (notes[k] - 69) / 12.0) * (1.0 + 0.004 * std::sin (2 * M_PI * 5.5 * i / sr));
        ph += hz / sr; ph -= std::floor (ph);
        // armonicos tipo vocal
        double s = 0; for (int h = 1; h <= 12; ++h) s += std::sin (2 * M_PI * h * ph) / (h * (1.0 + 0.15 * std::abs (h - 3)));
        in[(size_t) i] = (float) (0.25 * s);
    }

    coro::HarmonyEngine eng;
    eng.prepare (sr);
    coro::GlobalParams g; g.scaleMode = scaleMode; g.key = 0; g.scale = 0; g.humanize = 0.0f; g.glideMs = 20;
    std::array<coro::VoiceParams, coro::kNumVoices> v {};
    v[0].on = true; v[0].semis = voiceIdx; v[0].gain = 1.0f;
    eng.setParams (g, v);

    std::vector<float> L ((size_t) n, 0.0f), R ((size_t) n, 0.0f);
    const int block = 256;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < n; i += block)
    {
        const int len = std::min (block, n - i);
        eng.process (in.data() + i, L.data() + i, R.data() + i, len);
        if ((i / block) % 40 == 0)
            std::printf ("t=%.2fs detect=%.1fHz shift=%d\n", (double) i / sr, eng.getDetectedHz(), eng.getCurrentShift (0));
    }
    auto t1 = std::chrono::steady_clock::now();
    std::vector<float> mono ((size_t) n);
    for (int i = 0; i < n; ++i) mono[(size_t) i] = L[(size_t) i] + R[(size_t) i];
    writeWav ("/tmp/coro_in.wav", in, in, sr);
    writeWav ("/tmp/coro_voice.wav", mono, mono, sr);

    // Test de CPU con las 8 voces dobladas
    coro::HarmonyEngine full; full.prepare (sr);
    for (int k = 0; k < 8; ++k) { v[(size_t) k].on = true; v[(size_t) k].doubled = true; v[(size_t) k].semis = (k * 5) % 24 - 12; v[(size_t) k].gain = 0.3f; v[(size_t) k].pan = (k - 3.5f) / 4.0f; }
    g.humanize = 0.5f; g.ensemble = true; g.ensVoices = 5; g.offTime = 1.0f; full.setParams (g, v);
    std::fill (L.begin(), L.end(), 0.0f); std::fill (R.begin(), R.end(), 0.0f);
    auto t2 = std::chrono::steady_clock::now();
    for (int i = 0; i < n; i += block) full.process (in.data() + i, L.data() + i, R.data() + i, std::min (block, n - i));
    auto t3 = std::chrono::steady_clock::now();
    writeWav ("/tmp/coro_full.wav", L, R, sr);
    const double audioSec = (double) n / sr;
    std::printf ("CPU 1 voz: %.2f%%  |  8 voces x 6 copias (MULTIVOZ al maximo): %.2f%% de tiempo real\n",
                 100.0 * std::chrono::duration<double> (t1 - t0).count() / audioSec,
                 100.0 * std::chrono::duration<double> (t3 - t2).count() / audioSec);
    return 0;
}
