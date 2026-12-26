// Porter - bass speaker cabinet for the MPC, by Ml Dean.
//
// Four synthesized cabinets (chains of biquads, designed by hand, no impulse
// responses), microphone position, distance, a tweeter path (polarity inverted,
// so it adds up with the cabinet), a DI mix, low / high cut and "Sustain".

//
// Blend mixes in the untouched input. That dry path goes through one all-pass
// filter (flat level) at each high-pass / low-pass corner of the cabinet and of
// the cut controls, so it stays in phase with the cabinet.

#include "mpc_plugin.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace {

enum ParamIndex { kLevel = 0, kCab, kMic, kDist, kLow, kHigh, kSustain, kTweeter, kDi, kBlend, kNumParams };

constexpr double kPi = 3.14159265358979323846;
constexpr int kMaxStages = 16, kCabs = 4;

enum Type { HP, PK, HS, LS, LP };
struct Stage { Type t; float f, g, q; };
struct Cab { float trim; int n; Stage s[11]; };          // trim in dB: as loud as without a cabinet

const Cab kCabTable[kCabs] = {
    {-1.10f, 7, {{HP,45,0,1.0f},{PK,90,3,1.2f},{PK,350,-1.5,1.0f},{PK,800,1,1.0f},{PK,1800,-2,1.5f},{LP,2800,0,0.8f},{LP,4500,0,0.6f}}},   // 1x15 vintage
    {-1.00f, 7, {{HP,55,0,1.1f},{PK,110,2,1.3f},{PK,300,-1.5,1.0f},{PK,900,1.5,0.9f},{PK,2500,2.5,1.5f},{LP,4500,0,0.9f},{LP,6000,0,0.6f}}},   // 4x10
    {-2.50f, 8, {{HP,58,0,1.2f},{PK,105,3,1.2f},{PK,250,1,1.0f},{PK,550,-2.5,1.2f},{PK,1400,2,1.2f},{PK,3000,1,2.0f},{LP,3800,0,0.9f},{LP,5000,0,0.6f}}},   // 8x10
    {-0.10f, 6, {{HP,35,0,1.1f},{PK,60,3.5,1.2f},{PK,250,-2,0.9f},{PK,700,-1,1.0f},{LP,2000,0,0.8f},{LP,3500,0,0.6f}}},   // 1x18
};

struct Coef { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };
struct State { double z1 = 0, z2 = 0; };

Coef rbj(Type t, double f, double g, double q, double fs)
{
    const double w = 2 * kPi * std::fmin(f, 0.45 * fs) / fs, c = std::cos(w), al = std::sin(w) / (2 * q);
    const double A = std::pow(10.0, g / 40), s = 2 * std::sqrt(A) * al;
    double b0, b1, b2, a0, a1, a2;
    if (t == HP)      { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; }
    else if (t == LP) { b0 = (1 - c) / 2; b1 = 1 - c;    b2 = b0; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; }
    else if (t == PK) { b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; }
    else if (t == HS)
    {
        b0 = A * ((A + 1) + (A - 1) * c + s); b1 = -2 * A * ((A - 1) + (A + 1) * c); b2 = A * ((A + 1) + (A - 1) * c - s);
        a0 = (A + 1) - (A - 1) * c + s; a1 = 2 * ((A - 1) - (A + 1) * c); a2 = (A + 1) - (A - 1) * c - s;
    }
    else
    {
        b0 = A * ((A + 1) - (A - 1) * c + s); b1 = 2 * A * ((A - 1) - (A + 1) * c); b2 = A * ((A + 1) - (A - 1) * c - s);
        a0 = (A + 1) + (A - 1) * c + s; a1 = -2 * ((A - 1) + (A + 1) * c); a2 = (A + 1) + (A - 1) * c - s;
    }
    Coef k; k.b0 = b0 / a0; k.b1 = b1 / a0; k.b2 = b2 / a0; k.a1 = a1 / a0; k.a2 = a2 / a0;
    return k;
}

// cheap log2 / 2^x (error well below 0.1 dB): no pow() per sample
inline float log2Fast(float x)
{
    uint32_t i; std::memcpy(&i, &x, 4);
    const int e = (int)((i >> 23) & 255) - 127;
    i = (i & 0x007fffffu) | 0x3f800000u;
    float m; std::memcpy(&m, &i, 4);
    return e + (((0.15824871f * m - 1.05187502f) * m + 3.04788415f) * m - 2.15362046f);
}
inline float pow2Fast(float x)
{
    const float fl = std::floor(x), r = x - fl;
    const uint32_t i = (uint32_t)((int)fl + 127) << 23;
    float s; std::memcpy(&s, &i, 4);
    return s * (1.0f + r * (0.69583356f + r * (0.22606716f + r * 0.07809928f)));
}

float db(float d) { return std::pow(10.0f, d / 20.0f); }

} // namespace

class Porter : public mpc::Plugin
{
public:
    Porter() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("level", "Level", -18, 18, 0, "dB", 1));
        addParam(mpc::choiceParam("cab", "Cab", {"1x15", "4x10", "8x10", "1x18"}, 2));
        addParam(mpc::floatParam("mic", "Mic Edge", 0, 10, 7, "", 1));
        addParam(mpc::floatParam("dist", "Distance", 0, 10, 1.5f, "", 1));
        addParam(mpc::logParam("lowcut", "Low Cut", 20, 150, 35, "Hz", 0));
        addParam(mpc::logParam("highcut", "High Cut", 2000, 12000, 7000, "Hz", 0));
        addParam(mpc::floatParam("sustain", "Sustain", 0, 10, 3, "", 1));
        addParam(mpc::floatParam("tweeter", "Tweeter", 0, 10, 1.5f, "", 1));
        addParam(mpc::floatParam("dimix", "DI Mix", 0, 10, 0.7f, "", 1));
        addParam(mpc::floatParam("blend", "Blend", 0, 100, 100, "%", 0));

        // built-in programs
        addProgram("8x10",         {0, 2, 7, 1.5f, 35, 7000, 3, 1.5f, 0.7f});
        addProgram("1x15 Vintage", {0, 0, 7, 9,    35, 5000, 3, 5,    3});
        addProgram("4x10",         {0, 1, 9, 3,    35, 9000, 0.5f, 7, 0});
        addProgram("1x18",         {0, 3, 3, 3,    35, 7000, 3, 3,    0});
    }

    void prepare(double sampleRate, int) override
    {
        fs_ = sampleRate;
        rel_ = (float)std::exp(-1.0 / (0.12 * fs_));
        reset();
    }

    void reset() override
    {
        clearFilters();
        env_ = 0; cab_ = -1; mic_ = dist_ = low_ = high_ = -1;
        blend_ = -1;
        gain_ = -1; tw_ = di_ = -1;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        mpc::ScopedDenormalsOff noDenormals;
        if (ctx.numOutputs < 1) return;
        update();

        const float target = db(get(kLevel));
        const float twT = get(kTweeter) * -0.07f;               // 10: -0.7 (inverted)
        const float diT = get(kDi) * 0.1f;
        const float trim = db(kCabTable[cab_].trim);
        if (gain_ < 0) { gain_ = target; tw_ = twT; di_ = diT; }
        const float step = (target - gain_) / ctx.numFrames;
        const float twStep = (twT - tw_) / ctx.numFrames, diStep = (diT - di_) / ctx.numFrames;
        const float blendT = get(kBlend) / 100.0f;
        if (blend_ < 0) blend_ = blendT;
        const float blendStep = (blendT - blend_) / ctx.numFrames;
        const bool mix = blend_ < 1.0f || blendT < 1.0f;       // at 100 % the output is left untouched
        const float k = get(kSustain) * 0.065f;                 // 10: about 3:1
        const float ref = db(-6.7f), floor = db(-52.0f);

        const float* inL = (ctx.inputs && ctx.numInputs > 0) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.inputs && ctx.numInputs > 1) ? ctx.inputs[1] : inL;
        float* oL = ctx.outputs[0];
        float* oR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;

        for (int i = 0; i < ctx.numFrames; ++i)
        {
            float a = inL ? inL[i] : 0.0f, b = inR ? inR[i] : 0.0f;
            if (!(a > -16.0f && a < 16.0f)) a = 0;              // also catches NaN
            if (!(b > -16.0f && b < 16.0f)) b = 0;

            const float peak = std::fmax(std::fabs(a), std::fabs(b));
            env_ = peak > env_ ? peak : rel_ * env_ + (1 - rel_) * peak;
            float g = pow2Fast(k * log2Fast(ref / std::fmax(env_, floor)));
            if (env_ < floor) g *= env_ / floor;                // no boost of silence and hiss
            g = std::fmin(g, 8.0f);

            gain_ += step;
            tw_ += twStep; di_ += diStep;
            float yl = (float)run(a * g, 0, trim) * gain_, yr = (float)run(b * g, 1, trim) * gain_;
            // the dry path always runs, so turning Blend does not click
            const float dl = (float)align(a, 0), dr = (float)align(b, 1);
            blend_ += blendStep;
            if (mix) { yl = dl + blend_ * (yl - dl); yr = dr + blend_ * (yr - dr); }
            oL[i] = oR ? yl : 0.5f * (yl + yr);
            if (oR) oR[i] = yr;
        }
    }

private:
    static Coef allpass(double f, double fs)
    {
        const double k = std::tan(kPi * std::fmin(f, 0.45 * fs) / fs);
        Coef a; a.b0 = (k - 1) / (k + 1); a.b1 = 1; a.a1 = a.b0;
        return a;
    }

    inline double align(double x, int ch)
    {
        State* z = alignZ_[ch];
        for (int s = 0; s < nAlign_; ++s)
        {
            const Coef& c = alignCoef_[s];
            const double y = c.b0 * x + z[s].z1;
            z[s].z1 = c.b1 * x - c.a1 * y;
            x = y;
        }
        return x;
    }

    void clearFilters() { for (auto& ch : alignZ_) for (State& s : ch) s = State(); for (int ch = 0; ch < 2; ++ch) { for (int s = 0; s < kMaxStages; ++s) z_[ch][s] = State(); for (int s = 0; s < kSide; ++s) side_[ch][s] = State(); } }

    // coefficients are recomputed only when a control has moved
    void update()
    {
        const int cab = mpc::clamp((int)(get(kCab) + 0.5f), 0, kCabs - 1);
        const float mic = get(kMic), dist = get(kDist), low = get(kLow), high = get(kHigh);
        if (cab == cab_ && mic == mic_ && dist == dist_ && low == low_ && high == high_) return;
        if (cab != cab_) clearFilters();
        cab_ = cab; mic_ = mic; dist_ = dist; low_ = low; high_ = high;
        const Cab& c = kCabTable[cab];
        int n = 0;
        for (; n < c.n; ++n) coef_[n] = rbj(c.s[n].t, c.s[n].f, c.s[n].g, c.s[n].q, fs_);
        coef_[n++] = rbj(HS, 2000, (3 - mic) * 1.1, 0.7, fs_);
        coef_[n++] = rbj(LS, 150, (3 - dist) * 0.8, 0.7, fs_);
        n_ = n;
        nAlign_ = 0;
        for (int s = 0; s < c.n; ++s)
            if (c.s[s].t == HP || c.s[s].t == LP) alignCoef_[nAlign_++] = allpass(c.s[s].f, fs_);
        alignCoef_[nAlign_++] = allpass(low, fs_);
        alignCoef_[nAlign_++] = allpass(high, fs_);
        sideCoef_[0] = rbj(HP, 3500, 0, 0.707, fs_);            // tweeter
        sideCoef_[1] = rbj(LP, 9000, 0, 0.707, fs_);
        sideCoef_[2] = rbj(LP, 2500, 0, 0.707, fs_);            // DI
        sideCoef_[3] = rbj(HP, low, 0, 0.707, fs_);             // on the sum
        sideCoef_[4] = rbj(LP, high, 0, 0.707, fs_);
    }

    static inline double biquad(const Coef& c, State& z, double x)
    {
        const double y = c.b0 * x + z.z1;
        z.z1 = c.b1 * x - c.a1 * y + z.z2;
        z.z2 = c.b2 * x - c.a2 * y;
        return y;
    }

    inline double run(double x, int ch, float trim)
    {
        State* f = side_[ch];
        double y = x;
        for (int s = 0; s < n_; ++s) y = biquad(coef_[s], z_[ch][s], y);
        const double t = biquad(sideCoef_[1], f[1], biquad(sideCoef_[0], f[0], x));
        const double d = biquad(sideCoef_[2], f[2], x);
        y = (1 - di_) * trim * (y + tw_ * t) + di_ * d;
        return biquad(sideCoef_[4], f[4], biquad(sideCoef_[3], f[3], y));
    }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "Porter";
        info.vendor       = "Ml Dean";
        info.uniqueId     = MPC_FOURCC('M', 'a', '5', '1');
        info.version      = 1100;
        info.isInstrument = false;
        info.numInputs    = 2;
        info.numOutputs   = 2;
        info.tailSamples  = 4410;
        return info;
    }

    double fs_ = 44100.0;
    static constexpr int kAlign = 6;
    Coef alignCoef_[kAlign];
    State alignZ_[2][kAlign];
    int nAlign_ = 0;
    float blend_ = -1;
    static constexpr int kSide = 5;
    Coef coef_[kMaxStages], sideCoef_[kSide];
    State side_[2][kSide];
    float tw_ = -1, di_ = -1;
    State z_[2][kMaxStages];
    int n_ = 0, cab_ = -1;
    float env_ = 0, rel_ = 0, gain_ = -1, mic_ = -1, dist_ = -1, low_ = -1, high_ = -1;
};

MPC_PLUGIN_ENTRY(Porter)
