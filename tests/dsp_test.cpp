// Frostz DSP tests: the core effect measured on the engine, then the Lab set's common tests on the real plugin.
// Build and run: python tools/run_tests.py
#include "../src/Frostz.cpp"
#include "gc_stress.h"
#include "lab_test.h"

using frs::Engine;

namespace {

struct Run
{
    Engine e;
    float v[Engine::kNum];
    std::vector<float> oL, oR;
    Run() { for (int i = 0; i < Engine::kNum; ++i) v[i] = Engine::kDesc[i].def; e.prepare(48000.0f); }
    template <class F> void go(int frames, F in)
    {
        float iL[lab::kChunk], iR[lab::kChunk], wL[lab::kChunk], wR[lab::kChunk];
        for (int pos = 0; pos < frames; pos += lab::kChunk)
        {
            const int n = std::min(lab::kChunk, frames - pos);
            for (int i = 0; i < n; ++i) iL[i] = iR[i] = in((int)oL.size() + i);
            e.process(v, iL, iR, wL, wR, n);
            oL.insert(oL.end(), wL, wL + n); oR.insert(oR.end(), wR, wR + n);
        }
    }
};

float sine(int i, double hz) { return 0.5f * (float)std::sin(6.283185307 * hz * i / 48000.0); }

// the frequency of the strongest component near `around`: a fine DFT scan, then the power-weighted mean of the lines
// within 4 Hz of the peak (a loop repeats, so one tone shows as a few lines a loop-rate apart)
double pitchHz(const std::vector<float>& a, size_t from, size_t to, double around)
{
    std::vector<double> hz, pw;
    for (double f = around * 0.9; f <= around * 1.1; f += 0.2)
    {
        double re = 0, im = 0;
        for (size_t i = from; i < to; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos(6.283185307 * (double)(i - from) / (double)(to - from));
            re += w * a[i] * std::cos(6.283185307 * f * (double)i / 48000.0);
            im += w * a[i] * std::sin(6.283185307 * f * (double)i / 48000.0);
        }
        hz.push_back(f); pw.push_back(re * re + im * im);
    }
    const size_t best = (size_t)(std::max_element(pw.begin(), pw.end()) - pw.begin());
    double s = 0, sf = 0;
    for (size_t i = 0; i < hz.size(); ++i)
        if (std::fabs(hz[i] - hz[best]) <= 4.0) { s += pw[i]; sf += pw[i] * hz[i]; }
    return sf / s;
}

}  // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    using namespace frs;
    {   // Freeze holds the sound through ten seconds of silence, at the right pitch
        for (float st : { 0.0f, 12.0f, -12.0f })
        {
            Run r;
            r.v[kDetune] = 0; r.v[kPitch] = st;
            r.go(48000 * 3, [](int i) { return sine(i, 440.0); });
            r.v[kFreeze] = 1;
            r.go(48000 * 10, [](int) { return 0.0f; });
            const size_t end = r.oL.size();
            const double tail = lab::test::rmsDb(r.oL, end - 48000 * 4), want = 440.0 * std::pow(2.0, st / 12.0);
            const double hz = pitchHz(r.oL, end - 48000 * 4, end, want);
            LAB_CHECK(tail > -30.0, "Freeze, pitch %+.0f: tail %.1f dB", (double)st, tail);
            LAB_CHECK(std::fabs(hz / want - 1.0) < 0.01, "Freeze, pitch %+.0f st: %.1f Hz, wanted %.1f", (double)st, hz, want);
            std::printf("  frozen, pitch %+3.0f st: %.2f Hz (wanted %.1f), %.1f dB after 10 s\n", (double)st, hz, want, tail);
        }
    }
    {   // without Freeze, silence in falls silent
        Run r;
        r.go(48000 * 3, [](int i) { return sine(i, 440.0); });
        r.go(48000 * 8, [](int) { return 0.0f; });
        const double tail = lab::test::rmsDb(r.oL, r.oL.size() - 24000);
        LAB_CHECK(tail < -90.0, "Freeze off: tail %.1f dB", tail);
        std::printf("  Freeze off: %.1f dB after 8 s of silence\n", tail);
    }
    {   // a steady sine, no detune: the wet is about as loud as the input, at every loop count
        const double inDb = 20.0 * std::log10(0.5 / std::sqrt(2.0));
        for (float loops : { 2.0f, 6.0f, 16.0f })
        {
            Run r;
            r.v[kDetune] = 0; r.v[kLoops] = loops;
            r.go(48000 * 12, [](int i) { return sine(i, 440.0); });
            const double l = lab::test::rmsDb(r.oL, 48000 * 2), rr = lab::test::rmsDb(r.oR, 48000 * 2);
            const double db = 10.0 * std::log10(0.5 * (std::pow(10.0, l / 10.0) + std::pow(10.0, rr / 10.0))) - inDb;
            LAB_CHECK(std::fabs(db) < 3.0, "level, %.0f loops: %+.1f dB", (double)loops, db);
            std::printf("  level, %2.0f loops: %+.1f dB re input (L-R %+.1f)\n", (double)loops, db, l - rr);
        }
    }
    {   // the pad jumping while a sine plays: no hard click (a 0.5 sine at 440 Hz steps 0.029 a sample)
        Run r;
        r.v[kDetune] = 0; r.v[kWidth] = 2000;
        r.go(48000 * 3, [](int i) { return sine(i, 440.0); });
        const size_t from = r.oL.size();
        for (int k = 0; k < 20; ++k)
        {
            r.v[kPosition] = (float)((k * 37) % 100); r.v[kWidth] = k % 2 ? 30.0f : 3000.0f; r.v[kLoops] = (float)(2 + (k * 5) % 15);
            r.go(4800, [](int i) { return sine(i, 440.0); });
        }
        float step = 0.0f;
        for (size_t i = from; i < r.oL.size(); ++i) step = std::max(step, std::fabs(r.oL[i] - r.oL[i - 1]));
        LAB_CHECK(step < 0.2f, "pad jumps: largest step %.3f", (double)step);
        std::printf("  pad jumps: largest sample step %.3f\n", (double)step);
    }
    {   // worst case: 16 loops on a full-scale input, live and frozen, at both ends of Fade and Pitch
        float pk = 0.0f;
        for (int c = 0; c < 8; ++c)
        {
            Run r;
            r.v[kLoops] = 16; r.v[kDetune] = 0; r.v[kScatter] = 0; r.v[kRandDur] = 0;
            r.v[kFade] = (c & 1) ? 100.0f : 0.0f; r.v[kPitch] = (c & 2) ? 24.0f : 0.0f; r.v[kStereo] = 100;
            auto in = [](int i) { return 2.0f * sine(i, 220.0); };
            r.go(48000 * 10, in);
            r.v[kFreeze] = (c & 4) ? 1.0f : 0.0f;
            r.go(48000 * 10, in);
            pk = std::max({ pk, lab::test::peakOf(r.oL), lab::test::peakOf(r.oR) });
        }
        LAB_CHECK(std::isfinite(pk) && pk < 6.0f, "worst case: peak %.2f", (double)pk);
        std::printf("  16 loops, full-scale input: peak %.2f\n", (double)pk);
    }
    {   // speed on this computer
        Run r;
        r.v[kLoops] = 16; r.v[kWidth] = 10; r.v[kDetune] = 100; r.v[kRandPitch] = 100; r.v[kPitch] = 24;
        const auto t0 = std::chrono::steady_clock::now();
        r.go(48000 * 20, [](int i) { return sine(i, 220.0); });
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  engine, 16 short loops: %.2f %% of one core on this computer\n", s / 20.0 * 100.0);
    }
    return lab::test::common<Engine>() ? 1 : 0;
}
