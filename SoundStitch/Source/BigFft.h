#pragma once
#include <juce_dsp/juce_dsp.h>
#include <complex>
#include <map>
#include <memory>
#include <vector>

// V13: one large transform for a whole sound. The Mac's own one gets very slow above some ten thousand points (it jumps all over the memory), so a large one is put together from many
// small ones: first down the columns, then along the rows. Forward as it is, backwards divided by the length, like juce::dsp::FFT
namespace ss
{
class BigFft
{
public:
    using C = std::complex<float>;
    explicit BigFft (int order_) : order (order_), size (1 << order_)
    {
        if (order <= 13) { whole = plan (order); return; }
        a = order / 2; b = order - a; down = plan (a); along = plan (b);
    }
    void perform (const C* in, C* out, bool inverse) const
    {
        if (whole != nullptr) { whole->perform (in, out, inverse); return; }
        const int R = 1 << a, W = 1 << b; constexpr int wide = 16; std::vector<C> t ((size_t) size), col ((size_t) (R * wide)), res ((size_t) R); const double turn = (inverse ? 1 : -1) * juce::MathConstants<double>::twoPi / size;
        for (int c0 = 0; c0 < W; c0 += wide)
        {
            for (int r = 0; r < R; ++r) { const C* s = in + (size_t) r * (size_t) W + c0; for (int q = 0; q < wide; ++q) col[(size_t) (q * R + r)] = s[q]; }
            for (int q = 0; q < wide; ++q)
            {
                down->perform (col.data() + q * R, res.data(), inverse); const std::complex<double> step = std::polar (1.0, turn * (c0 + q)); std::complex<double> w = 1; auto* back = col.data() + q * R;
                for (int k = 0; k < R; ++k) { if ((k & 127) == 0) w = std::polar (1.0, turn * (double) (c0 + q) * k); const float re = (float) w.real(), im = (float) w.imag(), x = res[(size_t) k].real(), y = res[(size_t) k].imag(); back[k] = { x * re - y * im, x * im + y * re }; w = { w.real() * step.real() - w.imag() * step.imag(), w.real() * step.imag() + w.imag() * step.real() }; }
            }
            for (int r = 0; r < R; ++r) { C* s = t.data() + (size_t) r * (size_t) W + c0; for (int q = 0; q < wide; ++q) s[q] = col[(size_t) (q * R + r)]; }
        }
        std::vector<C> rows ((size_t) (W * wide)); for (int r0 = 0; r0 < R; r0 += wide)
        {
            for (int q = 0; q < wide; ++q) along->perform (t.data() + (size_t) (r0 + q) * (size_t) W, rows.data() + q * W, inverse);
            for (int k = 0; k < W; ++k) { C* s = out + (size_t) k * (size_t) R + r0; for (int q = 0; q < wide; ++q) s[q] = rows[(size_t) (q * W + k)]; }
        }
    }
    const int order, size;
private:
    // (the tables of a size are made once)
    static std::shared_ptr<juce::dsp::FFT> plan (int o) { static juce::CriticalSection lock; static std::map<int, std::shared_ptr<juce::dsp::FFT>> all; const juce::ScopedLock sl (lock); auto& p = all[o]; if (p == nullptr) p = std::make_shared<juce::dsp::FFT> (o); return p; }
    std::shared_ptr<juce::dsp::FFT> whole, down, along; int a = 0, b = 0;
};
}
