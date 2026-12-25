#pragma once
#include <memory>
// The parts of the live effects whose memory lives beside Sound Stitch's own Filters.cpp and Verb.cpp (each of those is
// compiled inside the file that needs it).
namespace triad::live
{
// Every type of the Filter but its first four.
class FilterBank
{
public:
    FilterBank(); ~FilterBank();
    void prepare (double sampleRate);
    void set (int type, float cutoff, float res, float drive, float shape, int samples);   // glides there over this many
    void process (float* left, float* right, int samples);                                 // wet only
    static inline bool holdDown = true;                                                    // (the tests: off, to compare the filters alone)
private:
    struct Memory; std::unique_ptr<Memory> m;
};
struct VerbSettings { int type = 0; float size = 0, seconds = 1, preMs = 0, diffusion = 0, movement = 0, lowCut = 90, highCut = 9000, feedback = 0, rate = 0.4f; bool freeze = false; };
class VerbTank
{
public:
    VerbTank(); ~VerbTank();
    void prepare (double sampleRate, const VerbSettings&);
    void set (const VerbSettings&);
    void process (const float* inLeft, const float* inRight, float* wetLeft, float* wetRight, int samples);
private:
    struct Memory; std::unique_ptr<Memory> m;
};
}
