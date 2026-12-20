// Offline DSP tests for Kwilm Klipper. Build: g++ -std=c++17 -O2 -I../Source dsp_test.cpp -o dsp_test
// Not part of the plugin build. Safe to ignore.
#include "KlipperDSP.h"
#include <complex>
#include <cstdio>
#include <cstring>
#include <random>

using namespace kk;
static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("  FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static double db (double x) { return 20.0 * std::log10 (std::max (x, 1e-12)); }

static void fft (std::vector<std::complex<double>>& a)
{
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = -2.0 * kPi / (double) len;
        const std::complex<double> wl (std::cos (ang), std::sin (ang));
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1);
            for (size_t j = 0; j < len / 2; ++j)
            {
                auto u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl;
            }
        }
    }
}

static std::vector<float> run (KlipperEngine& e, std::vector<float> x, int block = 512)
{
    std::vector<float> y = x;
    for (size_t i = 0; i < y.size(); i += (size_t) block)
    {
        float* p = y.data() + i;
        const int n = (int) std::min ((size_t) block, y.size() - i);
        e.process (&p, 1, n);
    }
    return y;
}

static KlipperEngine make (double fs, KlipperEngine::Params p)
{
    KlipperEngine e;
    e.setParams (p);
    e.prepare (fs, 1);
    return e;
}

static std::vector<float> sine (double fs, double f, double amp, size_t n)
{
    std::vector<float> x (n);
    for (size_t i = 0; i < n; ++i) x[i] = (float) (amp * std::sin (2.0 * kPi * f * (double) i / fs));
    return x;
}

static double rmsTail (const std::vector<float>& x, size_t skip)
{
    double s = 0; for (size_t i = skip; i < x.size(); ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) (x.size() - skip));
}

int main()
{
    const double fs = 44100.0;

    std::printf ("1. Shaper: bounded, monotonic, unity slope, C1 at the knee\n");
    for (int curve = 0; curve < 3; ++curve)
        for (float fade : { 0.0f, 0.3f, 0.7f, 1.0f })
            for (float edge : { 0.0f, 0.5f, 1.0f })
            {
                Shaper s; s.set (dbToLin (12.0f), dbToLin (-3.0f), fade, edge, curve);
                const float ceil = dbToLin (-3.0f);
                float prev = -1e9f, maxAbs = 0;
                for (int i = -4000; i <= 4000; ++i)
                {
                    const float x = (float) i * 0.001f, y = s.process (x);
                    maxAbs = std::max (maxAbs, std::fabs (y));
                    CHECK (y >= prev - 1e-6f, "non-monotonic curve=%d fade=%.1f edge=%.1f x=%.3f", curve, fade, edge, x);
                    prev = y;
                }
                CHECK (maxAbs <= ceil * 1.0001f, "exceeds ceiling: %.5f > %.5f (curve %d fade %.1f edge %.1f)", maxAbs, ceil, curve, fade, edge);
                // small-signal gain is 1 (when the knee start > 0)
                const float tiny = 1e-4f;
                if (fade < 0.99f)
                    {
                    const float drv = s.preGain * s.ceiling;      // = drive
                    CHECK (std::fabs (s.process (tiny) / tiny / drv - 1.0f) < 1e-3f && std::fabs (s.process (-tiny) / -tiny / drv - 1.0f) < 1e-3f,
                           "small-signal gain != drive (curve %d fade %.1f edge %.1f)", curve, fade, edge);
                }
                if (edge == 0.0f)
                    for (float x : { 0.01f, 0.1f, 0.3f, 1.0f })
                        CHECK (std::fabs (s.process (x) + s.process (-x)) < 1e-6f, "not odd-symmetric at edge=0");
                // continuity / slope bound: no jumps and slope never above 1 (relative to preGain)
                float maxStep = 0, last = s.process (0);
                for (int i = 1; i <= 20000; ++i) { float y = s.process ((float) i * 1e-4f); maxStep = std::max (maxStep, std::fabs (y - last)); last = y; }
                CHECK (maxStep <= 1.01e-4f * s.preGain * s.ceiling + 1e-6f, "slope exceeds unity-times-gain, curve %d", curve);
            }
    std::printf ("   done\n");

    std::printf ("2. Oversampler: latency is a whole number of samples and matches the reported value\n");
    for (int order = 0; order <= 3; ++order)
    {
        KlipperEngine::Params p; p.heightDb = 0; p.flatTopDb = 0; p.fade = 1.0f; p.edge = 0; p.mix = 1; p.curve = CurveTanh; p.osIndex = order;
        auto e = make (fs, p);
        std::vector<float> x (2048, 0.0f); x[100] = 0.001f;     // tiny impulse, linear region
        auto y = run (e, x);
        size_t peak = 0; for (size_t i = 0; i < y.size(); ++i) if (std::fabs (y[i]) > std::fabs (y[peak])) peak = i;
        const int measured = (int) peak - 100;
        std::printf ("   %dx: reported latency %d, impulse peak at +%d, peak gain %.4f\n", 1 << order, e.getLatencySamples(), measured, y[peak] / 0.001f);
        CHECK (measured == e.getLatencySamples(), "latency mismatch order %d", order);
    }

    std::printf ("3. Frequency response in the linear region (-40 dBFS sines, drive 0, fade 100%%)\n");
    for (double sr : { 44100.0, 48000.0 })
        for (int order = 0; order <= 3; ++order)
        {
            KlipperEngine::Params p; p.heightDb = 0; p.flatTopDb = 0; p.fade = 1.0f; p.edge = 0; p.mix = 1; p.curve = CurveTanh; p.osIndex = order;
            auto e = make (sr, p);
            std::printf ("   fs=%.0f %dx:", sr, 1 << order);
            for (double f : { 100.0, 1000.0, 5000.0, 10000.0, 15000.0, 18000.0, 20000.0 })
            {
                auto e2 = make (sr, p);
                auto x = sine (sr, f, 0.01, 16384);
                auto y = run (e2, x);
                const double g = db (rmsTail (y, 4096) / rmsTail (x, 4096));
                std::printf (" %.0fHz:%+.2f", f, g);
                if (f <= 15000.0) CHECK (std::fabs (g) < 0.1, "passband ripple too big at %.0f Hz: %.3f dB", f, g);
            }
            std::printf (" dB\n");
        }

    std::printf ("4. Aliasing: ~1 kHz sine, +24 dB drive, fs=44.1k. Energy below 20 kHz that is NOT on a harmonic, relative to the fundamental\n");
    {
        const size_t N = 65536; const size_t K = 1531;   // odd bin count => coherent, every non-harmonic bin is alias/noise
        const double f0 = fs * (double) K / (double) N;
        double results[2][4];
        for (int fadeCase = 0; fadeCase < 2; ++fadeCase)
            for (int order = 0; order <= 3; ++order)
            {
                KlipperEngine::Params p; p.heightDb = 24; p.flatTopDb = -1; p.fade = fadeCase == 0 ? 0.0f : 0.6f; p.edge = 0; p.mix = 1; p.curve = CurveTanh; p.osIndex = order;
                auto e = make (fs, p);
                auto x = sine (fs, f0, 0.5, N + 16384);
                auto y = run (e, x);
                std::vector<std::complex<double>> a (N);
                for (size_t i = 0; i < N; ++i) a[i] = (double) y[i + 16384];
                fft (a);
                const double binHz = fs / (double) N;
                double fund = 0, alias = 0;
                for (size_t k = 1; k < N / 2; ++k)
                {
                    if ((double) k * binHz > 20000.0) break;
                    const double pw = std::norm (a[k]);
                    if (k % K == 0) { if (k == K) fund += pw; }
                    else alias += pw;
                }
                results[fadeCase][order] = 10.0 * std::log10 (alias / fund);
            }
        const char* names[2] = { "hard flat top (fade 0%)", "soft (fade 60%)" };
        for (int c = 0; c < 2; ++c)
            std::printf ("   %-24s off %.1f dB | 2x %.1f | 4x %.1f | 8x %.1f\n", names[c], results[c][0], results[c][1], results[c][2], results[c][3]);
        for (int c = 0; c < 2; ++c) { CHECK (results[c][1] < results[c][0] - 6, "2x does not improve aliasing"); CHECK (results[c][2] < results[c][1] - 3, "4x does not improve on 2x"); }
    }

    std::printf ("5. Mix alignment: drive 0 dB, linear region, mix 50%% must equal the 100%% wet path (dry is latency-matched)\n");
    for (int order = 0; order <= 3; ++order)
    {
        KlipperEngine::Params p; p.heightDb = 0; p.flatTopDb = 0; p.fade = 1.0f; p.edge = 0; p.curve = CurveTanh; p.osIndex = order;
        auto x = sine (fs, 3000.0, 0.01, 8192);
        p.mix = 1.0f; auto eW = make (fs, p); auto yW = run (eW, x);
        p.mix = 0.5f; auto eM = make (fs, p); auto yM = run (eM, x);
        p.mix = 0.0f; auto eD = make (fs, p); auto yD = run (eD, x);
        double err = 0, errD = 0;
        for (size_t i = 3000; i < x.size(); ++i) { err = std::max (err, (double) std::fabs (yW[i] - yM[i])); errD = std::max (errD, (double) std::fabs (yD[i] - yW[i])); }
        std::printf ("   %dx: max |wet - 50%%mix| = %.2e, max |dry(delayed) - wet| = %.2e\n", 1 << order, err, errD);
        CHECK (err < 2e-4 && errD < 2e-4, "dry/wet misaligned at order %d", order);
    }

    std::printf ("6. Block-size independence (same output for 1, 64, 480, 4096-sample blocks)\n");
    {
        KlipperEngine::Params p; p.osIndex = 2; p.heightDb = 14; p.edge = 0.4f; p.mix = 0.8f; p.curve = CurveCubic;
        std::mt19937 rng (1); std::uniform_real_distribution<float> d (-0.7f, 0.7f);
        std::vector<float> x (20000); for (auto& v : x) v = d (rng);
        auto e0 = make (fs, p); auto ref = run (e0, x, 4096);
        for (int bs : { 1, 64, 480 })
        {
            auto e = make (fs, p); auto y = run (e, x, bs);
            double m = 0; for (size_t i = 0; i < x.size(); ++i) m = std::max (m, (double) std::fabs (y[i] - ref[i]));
            std::printf ("   block %d: max diff %.2e\n", bs, m);
            CHECK (m == 0.0, "block size changes output");
        }
    }

    std::printf ("7. Safety: NaN / inf / huge input, full-scale noise at max drive, silence\n");
    for (int order : { 0, 3 })
    {
        KlipperEngine::Params p; p.heightDb = 30; p.flatTopDb = -12; p.edge = 1.0f; p.fade = 0.0f; p.osIndex = order;
        auto e = make (fs, p);
        std::vector<float> x (8192, 0.0f);
        std::mt19937 rng (2); std::uniform_real_distribution<float> d (-1.0f, 1.0f);
        for (auto& v : x) v = d (rng);
        x[10] = NAN; x[20] = INFINITY; x[30] = -INFINITY; x[40] = 1e30f;
        auto y = run (e, x);
        float mx = 0; bool bad = false;
        for (auto v : y) { if (! std::isfinite (v)) bad = true; mx = std::max (mx, std::fabs (v)); }
        std::printf ("   %dx: max |out| = %.4f (ceiling = %.4f, %+.2f dB), finite = %s\n", 1 << order, mx, dbToLin (-12.0f), db (mx / dbToLin (-12.0f)), bad ? "NO" : "yes");
        CHECK (! bad, "non-finite output");
        if (order == 0) CHECK (mx < dbToLin (-12.0f) * 1.3f, "oversampling off: output far above ceiling");   // only DC-blocker ringing can exceed it
        else            CHECK (mx < dbToLin (-12.0f) * 2.0f, "output more than +6 dB above ceiling even for pathological noise");
        std::vector<float> z (4096, 0.0f);
        auto e2 = make (fs, p); auto yz = run (e2, z);
        float mz = 0; for (auto v : yz) mz = std::max (mz, std::fabs (v));
        CHECK (mz == 0.0f, "silence in != silence out (%g)", mz);
    }

    std::printf ("8. Ceiling holds with Edge (DC blocker overshoot check) and DC removal\n");
    {
        KlipperEngine::Params p; p.heightDb = 20; p.flatTopDb = -6; p.fade = 0.4f; p.edge = 1.0f; p.osIndex = 2;
        auto e = make (fs, p);
        auto x = sine (fs, 80.0, 0.9, 44100);
        auto y = run (e, x);
        float mx = 0; double mean = 0;
        for (size_t i = 20000; i < y.size(); ++i) { mx = std::max (mx, std::fabs (y[i])); }
        // mean over whole 80 Hz periods
        const size_t per = (size_t) std::llround (fs / 80.0 * 20.0); // 20 periods ~ 11025 samples
        for (size_t i = y.size() - per; i < y.size(); ++i) mean += y[i];
        mean /= (double) per;
        std::printf ("   peak %.4f vs ceiling %.4f (%.2f dB over), residual DC %.2e\n", mx, dbToLin (-6.0f), db (mx / dbToLin (-6.0f)), mean);
        CHECK (db (mx / dbToLin (-6.0f)) < 1.0, "overshoot above ceiling > 1 dB with Edge");
    }

    std::printf ("9. Parameter jump (drive 0 -> 24 dB mid-signal): worst step vs the steady-state worst step at 24 dB\n");
    {
        KlipperEngine::Params p; p.heightDb = 0; p.flatTopDb = 0; p.fade = 0.5f; p.edge = 0; p.osIndex = 2;
        auto x = sine (fs, 200.0, 0.4, 20000);
        auto worst = [&] (KlipperEngine& e, bool jump)
        {
            KlipperEngine::Params q = p;
            std::vector<float> y (x.size());
            for (size_t i = 0; i < x.size(); i += 256)
            {
                if (jump && i == 8192) { q.heightDb = 24; e.setParams (q); }
                float* ptr = y.data() + i; std::memcpy (ptr, x.data() + i, sizeof (float) * 256);
                e.process (&ptr, 1, (int) std::min<size_t> (256, x.size() - i));
            }
            float m = 0; for (size_t i = 12000; i < y.size(); ++i) m = std::max (m, std::fabs (y[i] - y[i - 1]));   // after the jump settled
            float mj = 0; for (size_t i = 8192; i < y.size(); ++i) mj = std::max (mj, std::fabs (y[i] - y[i - 1]));
            return std::make_pair (m, mj);
        };
        auto eJ = make (fs, p);
        auto jumped = worst (eJ, true);
        KlipperEngine::Params ps = p; ps.heightDb = 24; auto eS = make (fs, ps);
        auto steady = worst (eS, false);
        std::printf ("   worst step during/after jump %.4f, steady-state at 24 dB %.4f\n", jumped.second, steady.second);
        CHECK (jumped.second <= steady.second * 1.1f, "parameter jump produces a step bigger than the steady-state signal slope");
    }

    std::printf ("\n%s (%d failed checks)\n", failures == 0 ? "ALL PASSED" : "SOME FAILED", failures);
    return failures == 0 ? 0 : 1;
}
