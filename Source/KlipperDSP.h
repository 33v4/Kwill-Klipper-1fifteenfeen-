// Kwilm Klipper - DSP core.
// Pure C++17, no JUCE dependency, so it can be tested offline (see tests/dsp_test.cpp).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace kk
{

constexpr double kPi = 3.14159265358979323846;

enum Curve { CurveTanh = 0, CurveCubic = 1, CurveArctan = 2 };

inline float dbToLin (float db) noexcept { return std::pow (10.0f, db * 0.05f); }

//==============================================================================
// Soft part of the knee. u >= 0.  s(0) = 0, s'(0) = 1, s -> 1 (or reaches 1).
inline float softCurve (float u, int curve) noexcept
{
    switch (curve)
    {
        case CurveCubic:
            if (u >= 1.5f) return 1.0f;
            return u - (4.0f / 27.0f) * u * u * u;          // reaches 1.0 with zero slope at u = 1.5
        case CurveArctan:
            return (2.0f / (float) kPi) * std::atan (0.5f * (float) kPi * u);
        case CurveTanh:
        default:
            return std::tanh (u);
    }
}

//==============================================================================
// Static waveshaper. Odd-symmetric when Edge = 0. Output is always within +/- ceiling.
//   y = ceiling * knee( x * preGain )
// "Fade" is the knee width: 0 = hard flat top, 1 = fully rounded.
// "Edge" makes the positive half sharper and the negative half softer (even harmonics).
struct Shaper
{
    struct Knee
    {
        float start = 0.5f, width = 0.5f, invWidth = 2.0f;

        void set (float fade01) noexcept
        {
            width    = std::max (std::min (fade01, 1.0f), 1.0e-4f);
            start    = 1.0f - width;
            invWidth = 1.0f / width;
        }

        float eval (float a, int curve) const noexcept   // a >= 0
        {
            if (a <= start) return a;
            return start + width * softCurve ((a - start) * invWidth, curve);
        }
    };

    float preGain = 1.0f, ceiling = 1.0f;
    int   curve = CurveTanh;
    Knee  pos, neg;

    void set (float driveLin, float ceilingLin, float fade01, float edge01, int curveType) noexcept
    {
        ceiling = ceilingLin;
        preGain = driveLin / ceilingLin;
        curve   = curveType;
        fade01  = std::max (0.0f, std::min (1.0f, fade01));
        edge01  = std::max (0.0f, std::min (1.0f, edge01));
        pos.set (fade01 * (1.0f - edge01));
        neg.set (fade01 + (1.0f - fade01) * edge01);
    }

    float process (float x) const noexcept
    {
        const float v = x * preGain;
        return v >= 0.0f ?  ceiling * pos.eval ( v, curve)
                         : -ceiling * neg.eval (-v, curve);
    }
};

//==============================================================================
inline double besselI0 (double x) noexcept
{
    double sum = 1.0, term = 1.0;
    const double q = x * x * 0.25;
    for (int k = 1; k < 60; ++k)
    {
        term *= q / ((double) k * (double) k);
        sum += term;
        if (term < sum * 1.0e-16) break;
    }
    return sum;
}

// Kaiser-windowed sinc low-pass, odd tap count, unity DC gain.
// cutoff is in cycles/sample (0.25 = half of the Nyquist of the *input* of a 2x stage).
inline std::vector<float> designLowpass (int taps, double cutoff, double beta)
{
    std::vector<double> h ((size_t) taps);
    const int M = taps - 1;
    double sum = 0.0;
    for (int n = 0; n <= M; ++n)
    {
        const double m = (double) n - 0.5 * (double) M;
        const double s = std::abs (m) < 1.0e-12 ? 2.0 * cutoff
                                                : std::sin (2.0 * kPi * cutoff * m) / (kPi * m);
        const double r = 2.0 * (double) n / (double) M - 1.0;
        const double w = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / besselI0 (beta);
        h[(size_t) n] = s * w;
        sum += h[(size_t) n];
    }
    std::vector<float> out ((size_t) taps);
    for (int n = 0; n < taps; ++n) out[(size_t) n] = (float) (h[(size_t) n] / sum);
    return out;
}

//==============================================================================
struct Fir
{
    std::vector<float> h, buf;
    int n = 0, pos = 0;

    void init (const std::vector<float>& coeffs)
    {
        h = coeffs;
        n = (int) h.size();
        buf.assign ((size_t) n * 2, 0.0f);
        pos = 0;
    }

    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); pos = 0; }

    float push (float x) noexcept
    {
        pos = (pos == 0 ? n - 1 : pos - 1);
        buf[(size_t) pos] = x;
        buf[(size_t) (pos + n)] = x;
        const float* b = buf.data() + pos;
        float acc = 0.0f;
        for (int j = 0; j < n; ++j) acc += h[(size_t) j] * b[j];
        return acc;
    }
};

//==============================================================================
// Cascaded 2x linear-phase FIR oversampler (up to 8x). Integer-sample latency.
class Oversampler
{
public:
    static constexpr int kMaxOrder = 3;
    static constexpr int kTaps[kMaxOrder] = { 81, 25, 17 };

    // Allocates and designs all stages. Call from prepareToPlay (not from the audio thread).
    void prepare()
    {
        for (int k = 0; k < kMaxOrder; ++k)
        {
            const auto c = designLowpass (kTaps[k], 0.25, 8.0);
            up_[(size_t) k].init (c);
            dn_[(size_t) k].init (c);
        }
        order_ = 0;
    }

    // Real-time safe: no allocation. Clears the filter memory.
    void setOrder (int order)
    {
        order_ = std::max (0, std::min (kMaxOrder, order));
        reset();
    }

    void reset()
    {
        for (int k = 0; k < kMaxOrder; ++k) { up_[(size_t) k].clear(); dn_[(size_t) k].clear(); }
    }

    int getOrder() const noexcept { return order_; }

    // Whole-sample latency at the base sample rate.
    static int latencyForOrder (int order) noexcept
    {
        int lat = 0;
        for (int k = 0; k < order; ++k) lat += (kTaps[k] - 1) / (1 << (k + 1));
        return lat;
    }

    float process (float x, const Shaper& s) noexcept { return run (0, x, s); }

private:
    float run (int stage, float x, const Shaper& s) noexcept
    {
        if (stage >= order_) return s.process (x);

        Fir& up = up_[(size_t) stage];
        Fir& dn = dn_[(size_t) stage];

        const float y0 = up.push (2.0f * x);
        const float y1 = up.push (0.0f);
        const float r0 = run (stage + 1, y0, s);
        const float r1 = run (stage + 1, y1, s);
        const float out = dn.push (r0);   // keep the sample aligned with the original sample grid
        dn.push (r1);
        return out;
    }

    int order_ = 0;
    std::array<Fir, kMaxOrder> up_, dn_;
};

//==============================================================================
struct Smoother
{
    float cur = 0.0f, target = 0.0f, coeff = 0.01f;

    void prepare (double sampleRate, double seconds) { coeff = 1.0f - (float) std::exp (-1.0 / (seconds * sampleRate)); }
    void snap (float v) { cur = target = v; }
    void setTarget (float v) { target = v; }
    float next() noexcept { cur += coeff * (target - cur); return cur; }
};

//==============================================================================
class KlipperEngine
{
public:
    static constexpr int kMaxChannels = 2;

    struct Params
    {
        float heightDb  = 8.0f;    // 0 .. 30 dB   (input drive)
        float flatTopDb = -0.5f;   // -24 .. 0 dB  (ceiling / threshold)
        float fade      = 0.55f;   // 0 .. 1       (knee softness)
        float edge      = 0.15f;   // 0 .. 1       (asymmetry)
        float mix       = 1.0f;    // 0 .. 1
        int   curve     = CurveTanh;
        int   osIndex   = 2;       // 0 = off, 1 = 2x, 2 = 4x, 3 = 8x
    };

    void prepare (double sampleRate, int numChannels)
    {
        sampleRate_ = sampleRate;
        numChannels_ = std::max (1, std::min (kMaxChannels, numChannels));
        for (auto* s : { &height_, &flatTop_, &fade_, &edge_, &mix_ }) s->prepare (sampleRate, 0.015);
        dcR_ = 1.0 - 2.0 * kPi * 3.0 / sampleRate;       // ~3 Hz DC blocker
        for (auto& o : os_) o.prepare();
        applyParams (params_, true);
        setOrder (params_.osIndex);
    }

    void reset() { resetState(); }

    void setParams (const Params& p)
    {
        if (p.osIndex != params_.osIndex) setOrder (p.osIndex);
        applyParams (p, false);
    }

    int getLatencySamples() const noexcept { return latency_; }

    // Per-block meters (valid after process()).
    float getBlockInPeak() const noexcept     { return blkIn_; }
    float getBlockOutPeak() const noexcept    { return blkOut_; }
    float getBlockShavedDb() const noexcept   { return blkShaved_; }

    void process (float* const* io, int numChannels, int numSamples) noexcept
    {
        const int nch = std::min (numChannels, numChannels_);
        float inPk = 0.0f, outPk = 0.0f, drivenPk = 0.0f, wetPk = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            const float hDb   = height_.next();
            const float ftDb  = flatTop_.next();
            const float drive = dbToLin (hDb);
            shaper_.set (drive, dbToLin (ftDb), fade_.next(), edge_.next(), params_.curve);
            const float mix = mix_.next();

            for (int ch = 0; ch < nch; ++ch)
            {
                float x = io[ch][i];
                if (! (std::fabs (x) < 1.0e6f)) x = 0.0f;              // NaN / inf / absurd values

                // dry path, delayed to line up with the oversampler latency
                auto& dl = dry_[(size_t) ch];
                dl.buf[(size_t) (dl.w & kDryMask)] = x;
                const float dry = dl.buf[(size_t) ((dl.w - latency_) & kDryMask)];
                ++dl.w;

                float wet = os_[(size_t) ch].process (x, shaper_);

                // DC blocker (only matters when Edge adds a DC offset)
                const double y = (double) wet - dcX_[(size_t) ch] + dcR_ * dcY_[(size_t) ch];
                dcX_[(size_t) ch] = (double) wet;
                dcY_[(size_t) ch] = y;
                wet = (float) y;

                const float out = dry + mix * (wet - dry);
                io[ch][i] = out;

                inPk     = std::max (inPk, std::fabs (x));
                outPk    = std::max (outPk, std::fabs (out));
                drivenPk = std::max (drivenPk, std::fabs (x) * drive);
                wetPk    = std::max (wetPk, std::fabs (wet));
            }
        }

        blkIn_  = inPk;
        blkOut_ = outPk;
        blkShaved_ = (drivenPk > 1.0e-6f && wetPk > 1.0e-6f)
                         ? std::max (0.0f, 20.0f * std::log10 (drivenPk / wetPk)) : 0.0f;
    }

    const Shaper& getShaper() const noexcept { return shaper_; }

private:
    static constexpr int kDryMask = 127;

    struct DryLine { std::array<float, kDryMask + 1> buf {}; int w = 0; };

    void applyParams (const Params& p, bool snap)
    {
        params_ = p;
        const float vals[5] = { p.heightDb, p.flatTopDb, p.fade, p.edge, p.mix };
        Smoother* sm[5] = { &height_, &flatTop_, &fade_, &edge_, &mix_ };
        for (int i = 0; i < 5; ++i) { sm[i]->setTarget (vals[i]); if (snap) sm[i]->snap (vals[i]); }
    }

    void setOrder (int osIndex)
    {
        params_.osIndex = std::max (0, std::min (3, osIndex));
        for (auto& o : os_) o.setOrder (params_.osIndex);
        latency_ = Oversampler::latencyForOrder (params_.osIndex);
        resetState();
    }

    void resetState()
    {
        for (auto& o : os_) o.reset();
        for (auto& d : dry_) { d.buf.fill (0.0f); d.w = 0; }
        dcX_.fill (0.0); dcY_.fill (0.0);
    }

    double sampleRate_ = 44100.0;
    int numChannels_ = 2, latency_ = 0;
    Params params_;
    Smoother height_, flatTop_, fade_, edge_, mix_;
    Shaper shaper_;
    std::array<Oversampler, kMaxChannels> os_;
    std::array<DryLine, kMaxChannels> dry_;
    std::array<double, kMaxChannels> dcX_ {}, dcY_ {};
    double dcR_ = 0.9996;
    float blkIn_ = 0, blkOut_ = 0, blkShaved_ = 0;
};

} // namespace kk
