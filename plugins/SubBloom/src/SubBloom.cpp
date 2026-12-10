#include "mpc_plugin.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

constexpr int kWaveCols  = 64;
constexpr int kWaveStart = 5;
constexpr int kOrigStart = 5 + kWaveCols;
constexpr int kSrcLblIdx = 5 + kWaveCols * 2;
constexpr int kSubLblIdx = kSrcLblIdx + 1;
constexpr int kOctPrevIdx = kSubLblIdx + 1;
constexpr int kOctNextIdx = kOctPrevIdx + 1;
constexpr int kNumParams = kOctNextIdx + 1;
constexpr double kPi     = 3.141592653589793;

struct Biquad {
    double b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    void set(int type, double f, double sr) noexcept
    {
        const double w = 2.0 * kPi * (std::min(f, sr * 0.45) / sr);
        const double cs = std::cos(w), al = std::sin(w) / (2.0 * 0.7071);
        const double n = 1.0 / (1.0 + al);
        if (type == 0) { b0 = (1.0 - cs) * 0.5 * n; b1 = (1.0 - cs) * n; b2 = b0; }
        else           { b0 = (1.0 + cs) * 0.5 * n; b1 = -(1.0 + cs) * n; b2 = b0; }
        a1 = -2.0 * cs * n; a2 = (1.0 - al) * n;
    }
    double operator()(double x) noexcept
    {
        const double y = (b0 * x + b1 * x1) + ((b2 * x2 - a1 * y1) - a2 * y2);
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        return y;
    }
};

struct Channel {
    Biquad hp, lpa, lpb, s1a, s1b, s2a, s2b;
    double env = 0, arm = 0, ff1 = 0, ff2 = 0;

    void setup(double f, double sr) noexcept
    {
        hp.set(1, f * 0.25, sr);
        lpa.set(0, f, sr); lpb.set(0, f, sr);
        s1a.set(0, f * 0.5, sr); s1b.set(0, f * 0.5, sr);
        s2a.set(0, f * 0.25, sr); s2b.set(0, f * 0.25, sr);
    }

    double sub(double x, double envAtt, double envRel, int octMode) noexcept
    {
        const double band = lpb(lpa(hp(x)));
        env += (std::fabs(band) - env) * (std::fabs(band) > env ? envAtt : envRel);
        const double th = std::max(0.0005, env * 0.3);
        if (band < -th) arm = 1.0;
        if (band > th && arm != 0.0)
        {
            arm = 0.0;
            ff1 = ff1 > 0.0 ? -1.0 : 1.0;
            if (ff1 > 0.0) ff2 = ff2 > 0.0 ? -1.0 : 1.0;
        }
        if (ff1 == 0.0) ff1 = 1.0;
        if (ff2 == 0.0) ff2 = 1.0;
        const double sq1 = s1b(s1a(ff1 * env * 1.5708));
        const double sq2 = s2b(s2a(ff2 * env * 1.5708));
        return octMode == 0 ? sq1 : (octMode == 1 ? sq2 : (sq1 + sq2) * 0.7071);
    }
};

void calcWaves(float subPct, int octMode, float origPct, float outDb,
               std::array<float, kWaveCols>& subOut, std::array<float, kWaveCols>& origOut)
{
    const float g = std::pow(10.0f, outDb / 20.0f) * 0.8f;
    const float subLvl  = subPct / 100.0f;
    const float origLvl = origPct / 100.0f;
    for (int i = 0; i < kWaveCols; ++i)
    {
        const float t = (4.0f * static_cast<float>(i)) / static_cast<float>(kWaveCols - 1);
        const float s1 = std::sin(3.14159265f * t);
        const float s2 = std::sin(3.14159265f * t * 0.5f);
        const float w = (octMode == 0) ? s1 : ((octMode == 1) ? s2 : (s1 + s2) * 0.7071f);
        subOut[i]  = mpc::clamp(w * subLvl * g, -1.0f, 1.0f);
        origOut[i] = mpc::clamp(std::sin(6.2831853f * t) * origLvl * g, -1.0f, 1.0f);
    }
}

} // namespace
class SubBloom : public mpc::Plugin
{
public:
    SubBloom() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("source",   "Source",     50.0f, 300.0f,  90.0f, "Hz", 0));
        addParam(mpc::floatParam("sub",      "Sub Level",   0.0f, 100.0f,  35.0f, "%",  0));
        addParam(mpc::choiceParam("octave",  "Sub Octave", { "-1 Oct", "-2 Oct", "BOTH" }, 0));
        addParam(mpc::floatParam("original", "Original",    0.0f, 100.0f, 100.0f, "%",  0));
        addParam(mpc::floatParam("output",   "Output",    -12.0f,  12.0f,  -1.0f, "dB", 1));

        for (int i = 0; i < kWaveCols; ++i)
        {
            std::string id = "wave_" + std::to_string(i + 1);
            std::string nm = "Wave " + std::to_string(i + 1);
            addParam(mpc::floatParam(id.c_str(), nm.c_str(), -1.0f, 1.0f, 0.0f, "", 2));
        }
        for (int i = 0; i < kWaveCols; ++i)
        {
            std::string id = "orig_" + std::to_string(i + 1);
            std::string nm = "Orig " + std::to_string(i + 1);
            addParam(mpc::floatParam(id.c_str(), nm.c_str(), -1.0f, 1.0f, 0.0f, "", 2));
        }
        addParam(mpc::floatParam("src_lbl", "Source Label", 50.0f, 300.0f,  90.0f, "Hz", 0));
        addParam(mpc::floatParam("sub_lbl", "Sub Label",    50.0f, 300.0f,  90.0f, "Hz", 0));
        addParam(mpc::boolParam("oct_prev", "Octave Prev", false));
        addParam(mpc::boolParam("oct_next", "Octave Next", false));

        auto makePreset = [](float src, float sub, float oct, float orig, float out) {
            std::vector<float> p(kNumParams, 0.0f);
            const int i0 = 0, i1 = 1, i2 = 2, i3 = 3, i4 = 4;
            p[i0] = src; p[i1] = sub; p[i2] = oct; p[i3] = orig; p[i4] = out;
            std::array<float, kWaveCols> w{}, ow{};
            calcWaves(sub, static_cast<int>(std::lround(oct)), orig, out, w, ow);
            for (int i = 0; i < kWaveCols; ++i)
            {
                p[kWaveStart + i] = w[i];
                p[kOrigStart + i] = ow[i];
            }
            p[kSrcLblIdx] = src;
            p[kSubLblIdx] = src;
            return p;
        };

        addProgram("Default (Boom Bap Kick)", makePreset( 90.0f, 35.0f, 0.0f, 100.0f, -1.0f));
        addProgram("Boom Bap Bass",           makePreset(140.0f, 45.0f, 0.0f,  90.0f, -1.5f));
        addProgram("90s Dusty Break Kick",    makePreset( 85.0f, 42.0f, 0.0f,  95.0f, -1.5f));
        addProgram("MPC3000 Sub Punch",       makePreset( 95.0f, 48.0f, 0.0f, 100.0f, -2.0f));
        addProgram("J Dilla Warm Thump",      makePreset(105.0f, 38.0f, 0.0f,  85.0f, -1.0f));
        addProgram("Lo-Fi Tape Sub",          makePreset(115.0f, 40.0f, 0.0f,  80.0f, -1.0f));
        addProgram("Lo-Fi SP404 Low End",    makePreset(125.0f, 50.0f, 0.0f,  75.0f, -1.5f));
        addProgram("Vinyl Sample Weight",     makePreset(110.0f, 32.0f, 0.0f,  95.0f, -1.0f));
        addProgram("Upright Jazz Bass",       makePreset(155.0f, 40.0f, 0.0f,  90.0f, -1.0f));
        addProgram("Dub Reggae Sub",          makePreset(130.0f, 65.0f, 0.0f,  75.0f, -2.0f));
        addProgram("East Coast Knock",        makePreset( 80.0f, 45.0f, 0.0f, 100.0f, -1.5f));
        addProgram("Filtered Bassline",       makePreset(165.0f, 52.0f, 2.0f,  80.0f, -2.0f));
        addProgram("Lo-Fi Sub Murk",          makePreset(135.0f, 58.0f, 1.0f,  70.0f, -1.5f));
        addProgram("808 Boom Weight",         makePreset( 70.0f, 36.0f, 0.0f, 100.0f, -1.0f));
        addProgram("Deep 808 Double",         makePreset(120.0f, 45.0f, 2.0f,  85.0f, -2.0f));
        addProgram("DI Bass Fattener",        makePreset(180.0f, 45.0f, 0.0f,  90.0f, -1.0f));
        addProgram("Small Speaker Lift",      makePreset(120.0f, 30.0f, 0.0f, 100.0f, -1.0f));
        addProgram("Cinematic Rumble",        makePreset(120.0f, 70.0f, 1.0f,  70.0f, -2.0f));
        addProgram("Organ Pedal Tone",        makePreset(160.0f, 50.0f, 2.0f,  85.0f, -2.0f));
        addProgram("Sub Only Layer",          makePreset(100.0f, 80.0f, 0.0f,   0.0f,  0.0f));

        syncParams(true);
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        (void)maxBlockSize;
        sr_ = (sampleRate > 1000.0) ? sampleRate : 44100.0;
        reset();
        syncParams(true);
    }

    void reset() override
    {
        chL_ = Channel();
        chR_ = Channel();
        envAtt_ = 1.0 - std::exp(-1.0 / (0.005 * sr_));
        envRel_ = 1.0 - std::exp(-1.0 / (0.060 * sr_));
        lastSrc_ = -999.0f;
        manualMove_ = false;
        waveDirty_ = false;
    }

    void parameterChanged(int index, float plainValue) override
    {
        if (index == kOctPrevIdx && plainValue > 0.5f)
        {
            int cur = static_cast<int>(std::lround(get(2)));
            int nxt = (cur + 2) % 3;
            set(2, static_cast<float>(nxt));
            set(kOctPrevIdx, 0.0f);
            manualMove_ = true;
            syncParams(false);
            return;
        }
        if (index == kOctNextIdx && plainValue > 0.5f)
        {
            int cur = static_cast<int>(std::lround(get(2)));
            int nxt = (cur + 1) % 3;
            set(2, static_cast<float>(nxt));
            set(kOctNextIdx, 0.0f);
            manualMove_ = true;
            syncParams(false);
            return;
        }
        if (index >= 0 && index <= 4)
        {
            manualMove_ = true;
            syncParams(false);
        }
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int nFrames = ctx.numFrames;
        if (nFrames <= 0) return;

        syncParams(false);
        if (waveDirty_ && manualMove_)
        {
            waveDirty_ = false;
            manualMove_ = false;
            pushWaveToHost(true);
        }

        const int c0 = 0, c1 = 1;
        const float* inL  = (ctx.inputs != nullptr && ctx.numInputs > 0) ? ctx.inputs[c0] : nullptr;
        const float* inR  = (ctx.inputs != nullptr && ctx.numInputs > 1) ? ctx.inputs[c1] : inL;
        float* outL = (ctx.outputs != nullptr && ctx.numOutputs > 0) ? ctx.outputs[c0] : nullptr;
        float* outR = (ctx.outputs != nullptr && ctx.numOutputs > 1) ? ctx.outputs[c1] : nullptr;

        for (int i = 0; i < nFrames; ++i)
        {
            const double xl = inL ? static_cast<double>(inL[i]) : 0.0;
            const double xr = inR ? static_cast<double>(inR[i]) : xl;
            const double sl = chL_.sub(xl, envAtt_, envRel_, octMode_) * subLevel_;
            const double sr = chR_.sub(xr, envAtt_, envRel_, octMode_) * subLevel_;
            if (outL) outL[i] = static_cast<float>((xl * origLevel_ + sl) * outGain_);
            if (outR) outR[i] = static_cast<float>((xr * origLevel_ + sr) * outGain_);
        }
    }

    bool formatValue(int index, float plainValue, std::string& out) override
    {
        char buf[48];
        if (index == 0) { std::snprintf(buf, sizeof(buf), "%.0f Hz", plainValue); out = buf; return true; }
        if (index == 1 || index == 3) { std::snprintf(buf, sizeof(buf), "%.0f %%", plainValue); out = buf; return true; }
        if (index == 4) { std::snprintf(buf, sizeof(buf), "%+.1f dB", plainValue); out = buf; return true; }
        if (index == kSrcLblIdx)
        {
            std::snprintf(buf, sizeof(buf), "SOURCE %d Hz", static_cast<int>(std::lround(get(0))));
            out = buf; return true;
        }
        if (index == kSubLblIdx)
        {
            const double s = static_cast<double>(get(0));
            const int m = static_cast<int>(std::lround(get(2)));
            if (m == 0)      std::snprintf(buf, sizeof(buf), "SUB %.1f Hz", s * 0.5);
            else if (m == 1) std::snprintf(buf, sizeof(buf), "SUB %.1f Hz", s * 0.25);
            else             std::snprintf(buf, sizeof(buf), "SUB %.1f + %.1f Hz", s * 0.5, s * 0.25);
            out = buf; return true;
        }
        return false;
    }

private:
    bool syncParams(bool force)
    {
        const float src  = get(0);
        const float sub  = get(1);
        const int   oct  = static_cast<int>(std::lround(get(2)));
        const float orig = get(3);
        const float out  = get(4);

        const bool filterChanged = force || std::abs(src - lastSrc_) > 1e-4f;
        const bool waveChanged   = force || std::abs(sub - lastSub_) > 1e-4f || oct != lastOct_
                                || std::abs(orig - lastOrig_) > 1e-4f || std::abs(out - lastOut_) > 1e-4f;

        if (filterChanged)
        {
            lastSrc_ = src;
            chL_.setup(static_cast<double>(src), sr_);
            chR_.setup(static_cast<double>(src), sr_);
            if (!force && manualMove_)
            {
                const float nSrc = param(kSrcLblIdx).toNormalised(src);
                setNormalised(kSrcLblIdx, nSrc);
                setNormalised(kSubLblIdx, nSrc);
                if (host_ && effect_) host_(effect_, audioMasterUpdateDisplay, 0, 0, nullptr, 0.0f);
            }
        }

        subLevel_  = static_cast<double>(sub) / 100.0;
        origLevel_ = static_cast<double>(orig) / 100.0;
        outGain_   = std::pow(10.0, static_cast<double>(out) / 20.0);
        octMode_   = oct;

        if (waveChanged)
        {
            lastSub_ = sub; lastOct_ = oct; lastOrig_ = orig; lastOut_ = out;
            calcWaves(sub, oct, orig, out, waveTarget_, origTarget_);
            waveDirty_ = true;
            if (force) { waveDirty_ = false; pushWaveToHost(true); }
        }
        return waveChanged;
    }

    void pushWaveToHost(bool force)
    {
        bool changed = false;
        for (int c = 0; c < kWaveCols; ++c)
        {
            if (force || std::abs(waveShown_[c] - waveTarget_[c]) > 1e-3f)
            {
                waveShown_[c] = waveTarget_[c];
                setNormalised(kWaveStart + c, param(kWaveStart + c).toNormalised(waveShown_[c]));
                changed = true;
            }
            if (force || std::abs(origShown_[c] - origTarget_[c]) > 1e-3f)
            {
                origShown_[c] = origTarget_[c];
                setNormalised(kOrigStart + c, param(kOrigStart + c).toNormalised(origShown_[c]));
                changed = true;
            }
        }
        if (changed || force)
        {
            const float nSrc = param(kSrcLblIdx).toNormalised(get(0));
            setNormalised(kSrcLblIdx, nSrc);
            setNormalised(kSubLblIdx, nSrc);
            if (host_ && effect_)
                host_(effect_, audioMasterUpdateDisplay, 0, 0, nullptr, 0.0f);
        }
    }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = "SubBloom"; info.vendor = "DLK"; info.uniqueId = MPC_FOURCC('D', 'l', 'o', 'S');
        info.version = 1000; info.isInstrument = false; info.numInputs = 2; info.numOutputs = 2;
        return info;
    }

    double sr_ = 44100.0, envAtt_ = 0.0, envRel_ = 0.0, subLevel_ = 0.5, origLevel_ = 0.8, outGain_ = 1.0;
    int octMode_ = 0, lastOct_ = -1;
    bool manualMove_ = false, waveDirty_ = false;
    float lastSrc_ = -999.0f, lastSub_ = -999.0f, lastOrig_ = -999.0f, lastOut_ = -999.0f;
    Channel chL_, chR_;
    std::array<float, kWaveCols> waveTarget_{}, waveShown_{}, origTarget_{}, origShown_{};
};

MPC_PLUGIN_ENTRY(SubBloom)
