// frs_engine.h - Frostz: the sound, the parameter table and the factory programs.
//
// A freezer for sound design. It keeps the last six seconds of what it hears, and up to sixteen loop players read one
// stretch of that memory over and over, each at its own speed, length and place in the stereo field. Press Freeze and
// the recording stops: the moment stays for as long as you like.
//
// Signal flow (stereo):
//
//   in --> memory (the last 6 s; Freeze stops the writing) --> 2..16 windowed loop players --> x 1/sqrt(loops) --> wet
//                                                              ^ region: Position +- Width/2
//
// The players start spread out, so their fades overlap into a steady sound. Every time a player wraps round it draws a
// new length, start point, pitch, direction and pan. With Freeze off the loops read the running memory: a live cloud
// that trails the input. There is no feedback path.
//
// Controls (the order is permanent once released: append only):
//   Position   where in the 6 s memory the loops play, 0 % = oldest, 100 % = newest      (pad, left / right)
//   Width      length of the stretch they loop, 10 ms .. 6 s                              (pad, up / down)
//   Loops      how many players, 2 .. 16
//   Pitch      varispeed, -48 .. +24 semitones (a lower pitch also plays slower)
//   Detune     fans the players apart, 100 % = from one semitone below to one above
//   Rand Pitch a random interval drawn at every wrap, 100 % = up to an octave either way
//   Rand Dur   up to this much extra length drawn at every wrap, 0 .. 400 ms
//   Stereo     how far the loops are thrown left and right
//   Fade       the loop's fade in and out, from hard to smooth
//   Reverse    chance that a loop plays backwards
//   Scatter    random start inside the region (the loop gets shorter to fit, down to half at 100 %)
//   Freeze     stop recording: the loops keep playing what is in the memory
//
// Our reading of the classic "freeze" idea; no code, numbers or artwork were taken from anywhere (docs/DESIGN.md).
// CPU: at most 16 players x two cubic reads per sample (up to 32 during a short crossfade); no transcendental
// functions per sample (pow once when a loop wraps).
//
// SPDX-License-Identifier: MIT
#ifndef FRS_ENGINE_H
#define FRS_ENGINE_H

#include "lab_kit.h"

namespace frs {

using namespace lab;

enum P { kPosition, kWidth, kLoops, kPitch, kDetune, kRandPitch, kRandDur, kStereo, kFade, kReverse, kScatter, kFreeze, kNum };

class Engine
{
public:
    static constexpr int kNum = frs::kNum;
    static constexpr int kPadX = kPosition, kPadY = kWidth;
    static constexpr Desc kDesc[kNum] = {
        { "position",  "Position",   0.0f,   100.0f,  85.0f,  kLin,    uPct,  true,  nullptr },
        { "width",     "Width",      10.0f,  6000.0f, 400.0f, kLog,    uMs,   true,  nullptr },
        { "loops",     "Loops",      2.0f,   16.0f,   6.0f,   kLin,    uInt,  false, nullptr },
        { "pitch",     "Pitch",     -48.0f,  24.0f,   0.0f,   kLin,    uSemi, true,  nullptr },
        { "detune",    "Detune",     0.0f,   100.0f,  10.0f,  kLin,    uPct,  true,  nullptr },
        { "randpitch", "Rand Pitch", 0.0f,   100.0f,  0.0f,   kLin,    uPct,  true,  nullptr },
        { "randdur",   "Rand Dur",   0.0f,   400.0f,  40.0f,  kSkew,   uMs,   true,  nullptr },
        { "stereo",    "Stereo",     0.0f,   100.0f,  80.0f,  kLin,    uPct,  true,  nullptr },
        { "fade",      "Fade",       0.0f,   100.0f,  70.0f,  kLin,    uPct,  true,  nullptr },
        { "reverse",   "Reverse",    0.0f,   100.0f,  0.0f,   kLin,    uPct,  true,  nullptr },
        { "scatter",   "Scatter",    0.0f,   100.0f,  20.0f,  kLin,    uPct,  true,  nullptr },
        { "freeze",    "Freeze",     0.0f,   1.0f,    0.0f,   kSwitch, uNone, false, nullptr },
    };
    static bool format(int, float, char*, size_t) { return false; }

    struct Prog { const char* name; float v[kNum]; float mix, glide, wander; };
    //                      pos  width loops pitch det rPit rDur ster fade rev  scat frz    mix  glide wander
    static constexpr Prog kProgs[] = {
        { "Still Frame",     { 85, 400,  6,    0,    10,  0,   40,  80,  70,  0,   20,  0 },   100, 2.0f, 0 },
        { "Held Breath",     { 80, 1400, 8,    0,    6,   0,   120, 70,  100, 0,   30,  0 },   100, 4.0f, 0 },
        { "Ice Choir",       { 82, 700,  12,   12,   28,  0,   90,  100, 100, 10,  40,  0 },   80,  3.0f, 10 },
        { "Permafrost",      { 75, 2600, 8,   -12,   14,  0,   300, 90,  100, 25,  35,  0 },   100, 6.0f, 15 },
        { "Sub Glacier",     { 95, 900,  8,   -15,  8,   0,   100, 50,  100, 0,   30,  0 },   100, 5.0f, 0 },
        { "Stuck Needle",    { 92, 90,   2,    0,    0,   0,   0,   20,  12,  0,   0,   0 },   100, 0.5f, 0 },
        { "Frost Grain",     { 85, 45,   16,   0,    20,  4,   25,  100, 80,  20,  80,  0 },   100, 1.5f, 0 },
        { "Crystal Shards",  { 88, 120,  12,   19,   30,  35,  80,  100, 60,  30,  70,  0 },   75,  2.0f, 20 },
        { "Mirror Lake",     { 84, 900,  8,    0,    12,  0,   100, 80,  90,  100, 20,  0 },   100, 3.0f, 0 },
        { "Meltwater",       { 60, 500,  10,  -5,    40,  10,  250, 90,  75,  45,  60,  0 },   85,  3.0f, 35 },
        { "Whiteout",        { 55, 4500, 16,   0,    100, 8,   400, 100, 100, 50,  100, 0 },   100, 6.0f, 25 },
        { "Slow Drift",      { 50, 650,  7,    0,    12,  0,   150, 80,  85,  0,   40,  0 },   100, 5.0f, 70 },
    };
    static constexpr int kNumProgs = (int)(sizeof(kProgs) / sizeof(kProgs[0]));

    void prepare(float fs)
    {
        fs_ = fs;
        mem_[0].alloc((int)(fs * kMemSeconds) + 64);       // rounded up to a power of two: the spare holds slow loops
        mem_[1].alloc((int)(fs * kMemSeconds) + 64);
        reset();
    }

    void reset()
    {
        mem_[0].clear(); mem_[1].clear();
        for (Player& p : player_) { p.cur = 0; p.voice[0].on = p.voice[1].on = false; }
        rng_.seed(0xf2057u);
        filled_ = 0;
        writeGain_ = 0.0f;
        side_ = 1.0f;
        first_ = true;
    }

    // n <= lab::kChunk; in and out never overlap. Writes the wet signal only.
    void process(const float* v, const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        const bool frozen = v[kFreeze] >= 0.5f;
        set_.adv = frozen ? 0.0f : 1.0f;
        set_.position = clampf(v[kPosition], 0.0f, 100.0f) * 0.01f;
        set_.width = clampf(v[kWidth], 10.0f, 6000.0f) * 0.001f * fs_;
        set_.loops = (int)(clampf(v[kLoops], 2.0f, 16.0f) + 0.5f);
        set_.pitch = clampf(v[kPitch], -48.0f, 24.0f);
        set_.detune = clampf(v[kDetune], 0.0f, 100.0f) * 0.01f;               // semitones either side
        set_.randPitch = clampf(v[kRandPitch], 0.0f, 100.0f) * 0.12f;         // 100 % = 12 semitones
        set_.randDur = clampf(v[kRandDur], 0.0f, 400.0f) * 0.001f * fs_;
        set_.stereo = clampf(v[kStereo], 0.0f, 100.0f) * 0.01f;
        set_.reverse = clampf(v[kReverse], 0.0f, 100.0f) * 0.01f;
        set_.scatter = clampf(v[kScatter], 0.0f, 100.0f) * 0.01f;
        const float edgeT = 0.02f + 0.48f * clampf(v[kFade], 0.0f, 100.0f) * 0.01f;
        // incoherent loops: the mean power of one window is 1 - 1.25 edge. 0.84 = -1.5 dB of room for the
        // moments when several loops meet on the same beat
        const float gainT = 0.84f / std::sqrt((float)set_.loops * (1.0f - 1.25f * edgeT));
        if (first_) { edge_ = edgeT; gain_ = gainT; }
        const float a = OnePole::coef(0.03f, fs_ / (float)n);
        edge_ += a * (edgeT - edge_);
        const float gainEnd = gain_ + a * (gainT - gain_);
        const float gainStep = (gainEnd - gain_) / (float)n;

        steer();
        first_ = false;

        const float top = (float)(mem_[0].size() - 8);
        const float writeStep = 1.0f / (0.005f * fs_);
        const int most = (int)(kMemory * fs_);
        for (int i = 0; i < n; ++i)
        {
            float l = 0.0f, r = 0.0f;
            for (int k = 0; k < kPlayers; ++k)
            {
                Player& p = player_[k];
                for (int s = 0; s < 2; ++s)
                {
                    Voice& vc = p.voice[s];
                    if (!vc.on) continue;
                    const float e = grainEnv(vc.ph, edge_) * vc.fade;
                    l += mem_[0].tapCubic(vc.d) * e * vc.gl;
                    r += mem_[1].tapCubic(vc.d) * e * vc.gr;
                    vc.d = clampf(vc.d + set_.adv - vc.rate, 3.0f, top);
                    vc.ph += vc.dph;
                    vc.fade = clampf(vc.fade + vc.dfade, 0.0f, 1.0f);
                    if (vc.ph >= 1.0f || (vc.dfade < 0.0f && vc.fade <= 0.0f))
                    {
                        vc.on = false;
                        if (s == p.cur && k < set_.loops) spawn(k, vc, 0.0f);      // the loop wraps
                    }
                }
            }
            outL[i] = l * gain_;
            outR[i] = r * gain_;
            gain_ += gainStep;
            if (!frozen)
            {
                writeGain_ = std::min(1.0f, writeGain_ + writeStep);            // no hard edge where recording resumes
                mem_[0].write(inL[i] * writeGain_);
                mem_[1].write(inR[i] * writeGain_);
                if (filled_ < most) ++filled_;
            }
            else writeGain_ = 0.0f;
        }
        gain_ = gainEnd;
    }

private:
    static constexpr float kMemory = 6.0f;            // what Position spans
    static constexpr float kMemSeconds = 6.0f;        // allocation asked for (the ring rounds up)
    static constexpr int kPlayers = 16;
    static constexpr float kGuard = 4.0f;             // samples kept away from the write head

    struct Voice
    {
        bool on = false;
        float d = 0, rate = 1, ph = 0, dph = 0, gl = 1, gr = 1, fade = 1, dfade = 0;
        float old = 0, len = 0, pitch = 0;            // what it was drawn from, to notice a moved control
        int age = 0;
    };
    struct Player { Voice voice[2]; int cur = 0; };  // the second slot is the tail of a crossfade
    struct Settings { float adv, position, width, pitch, detune, randPitch, randDur, stereo, reverse, scatter; int loops; };

    static float frac(float x) { return x - (float)(int)x; }

    // the region the controls point at: `old` = delay of its older end, `len` = its length, inside what is recorded
    void region(float& old, float& len) const
    {
        const float avail = clampf((float)filled_, 0.25f * fs_, kMemory * fs_);
        len = std::min(set_.width, avail - kGuard);
        old = (1.0f - set_.position) * kMemory * fs_ + 0.5f * len;
        old = clampf(old, len + kGuard, avail);
    }

    // once a block: start players that are wanted, fade out the others, and crossfade a loop to a fresh one when the
    // pad or Pitch has moved away from it (a 6 s loop would otherwise answer 6 s late)
    void steer()
    {
        float old, len;
        region(old, len);
        const float out = 1.0f / (0.03f * fs_);
        for (int k = 0; k < kPlayers; ++k)
        {
            Player& p = player_[k];
            Voice& vc = p.voice[p.cur];
            if (k >= set_.loops) { if (vc.on && vc.dfade >= 0.0f) vc.dfade = -out; continue; }
            if (!vc.on)
            {
                const float ph = first_ ? (float)k / (float)set_.loops : frac(0.618034f * (float)k);
                spawn(k, vc, 0.001f + 0.95f * ph);
                vc.fade = 0.0f; vc.dfade = out;
                continue;
            }
            vc.age += kChunk;
            if (vc.dfade < 0.0f) { vc.dfade = out; }                              // wanted again while fading out
            const bool moved = std::fabs(old - vc.old) > std::max(0.15f * len, 0.02f * fs_)
                            || len > vc.len * 1.3f || len < vc.len * 0.77f || std::fabs(set_.pitch - vc.pitch) > 0.4f;
            Voice& next = p.voice[p.cur ^ 1];
            if (moved && !next.on && vc.age > (int)(0.08f * fs_) && (1.0f - vc.ph) > vc.dph * 0.1f * fs_)
            {
                vc.dfade = -out;
                p.cur ^= 1;
                spawn(k, next, edge_ + (1.0f - 2.0f * edge_) * 0.6f * frac(0.618034f * (float)k));
                next.fade = 0.0f; next.dfade = out;
            }
        }
    }

    // a new loop for player k, entered at phase ph
    void spawn(int k, Voice& vc, float ph)
    {
        float old, len;
        region(old, len);
        const int n = set_.loops;
        const float fan = 2.0f * (float)k / (float)(n - 1) - 1.0f;
        const float st = set_.pitch + fan * set_.detune + set_.randPitch * rng_.b();
        const float speed = semiToRatio(st);
        const float dir = rng_.f() < set_.reverse ? -1.0f : 1.0f;
        const float longest = (float)filled_ > 0.25f * fs_ ? std::min((float)filled_, kMemory * fs_) : 0.25f * fs_;
        const float full = std::min(len + set_.randDur * rng_.f(), longest - kGuard);
        float used = full * (1.0f - 0.5f * set_.scatter);
        float offset = (full - used) * rng_.f();
        // up to 110 ms between the players even without Scatter, so that live loops do not all hit the same beat
        const float skew = frac(0.618034f * (float)k) * std::min(0.11f * fs_, 0.25f * used);
        offset += skew; used -= skew;
        const float oldest = std::max(old, full + kGuard);

        const float top = (float)(mem_[0].size() - 16);
        const float rate = dir * speed;
        float dur = clampf(used / speed, 0.005f * fs_, kMemory * fs_);
        const float drift = set_.adv - rate;                                       // change of delay per sample
        if (std::fabs(drift) * dur > top - 8.0f) dur = (top - 8.0f) / std::fabs(drift);
        // entering at phase ph: the point of the region that phase stands for, seen from the write head as it is now
        float d = oldest - offset - used * (dir > 0.0f ? ph : 1.0f - ph);
        const float end = d + drift * dur * (1.0f - ph);
        if (std::min(d, end) < kGuard) d += kGuard - std::min(d, end);              // stay behind the write head
        else if (std::max(d, end) > top) d -= std::max(d, end) - top;

        vc.on = true;
        vc.ph = ph;
        vc.dph = 1.0f / dur;
        vc.rate = rate;
        vc.d = clampf(d, 3.0f, top);
        vc.fade = 1.0f; vc.dfade = 0.0f;
        vc.age = 0;
        vc.old = old; vc.len = len; vc.pitch = set_.pitch;
        side_ = -side_;                                                            // left and right in turn: balanced
        float gl, gr;
        panGains(set_.stereo * side_ * rng_.f(), gl, gr);
        vc.gl = gl * 1.41421356f; vc.gr = gr * 1.41421356f;
    }

    float fs_ = 44100.0f;
    Ring mem_[2];
    Player player_[kPlayers];
    Settings set_{};
    Rng rng_;
    int filled_ = 0;
    float writeGain_ = 0.0f, side_ = 1.0f, edge_ = 0.35f, gain_ = 0.5f;
    bool first_ = true;
};

}  // namespace frs

#endif  // FRS_ENGINE_H
