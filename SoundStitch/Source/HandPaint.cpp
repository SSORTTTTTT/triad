#include "HandPaint.h"
#include "FxKit.h"
namespace ss::ui
{
struct HandPaint::Hand final : juce::Thread
{
    struct Job { Draw draw; juce::String tag; int w = 0, h = 0; float sharp = 1; juce::Point<float> offset; juce::Rectangle<float> area; };
    Hand() : juce::Thread ("Sound Stitch: a picture") { startThread (juce::Thread::Priority::normal); }
    ~Hand() override { signalThreadShouldExit(); notify(); stopThread (6000); }
    void give (Job j) { { const juce::ScopedLock hold (lock); want = std::move (j); there = true; open = true; } notify(); }
    bool take (Picture& to) { const juce::ScopedLock hold (lock); if (! fresh) return false; fresh = false; to = ready; return true; }
    void run() override
    {
        live::painter = true; live::crew = live::cores();   // (its pictures are plain ones, and it may take helpers)
        while (! threadShouldExit())
        {
            Job j; { const juce::ScopedLock hold (lock); if (there) { j = std::move (want); want = {}; there = false; } } if (j.w < 2 || ! j.draw) { wait (-1); continue; }
            const double t0 = juce::Time::getMillisecondCounterHiRes(); juce::Image im; for (auto& q : kept) if (q.isValid() && q.getReferenceCount() == 1 && q.getWidth() == j.w && q.getHeight() == j.h) { im = std::exchange (q, {}); im.clear (im.getBounds()); break; }
            if (! im.isValid()) im = juce::Image (juce::Image::ARGB, j.w, j.h, true, juce::SoftwareImageType());
            { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (j.sharp).translated (j.offset.x, j.offset.y)); j.draw (g, j.area); }
            const double ms = juce::Time::getMillisecondCounterHiRes() - t0; took = took <= 0.0 ? ms : took * 0.9 + ms * 0.1; ++made; { const juce::ScopedLock hold (lock); ready = { im, j.tag, j.sharp, j.offset }; fresh = true; open = there; } kept[(size_t) (made.load() % (int) kept.size())] = im;
            if (ms > 9.0) wait ((int) (ms * 0.35));   // (a heavy one leaves the computer some room)
        }
    }
    juce::CriticalSection lock; Job want; Picture ready; bool there = false, fresh = false, open = false; std::array<juce::Image, 4> kept; std::atomic<int> made { 0 }; std::atomic<double> took { 0.0 };
};
HandPaint::HandPaint() = default;
HandPaint::~HandPaint() = default;
int HandPaint::made() const { return hand != nullptr ? hand->made.load() : 0; }
double HandPaint::took() const { return hand != nullptr ? hand->took.load() : 0.0; }
void HandPaint::stop() { hand = nullptr; now = {}; }
bool HandPaint::arrived() { return hand != nullptr && hand->take (now); }
bool HandPaint::waiting() const { if (hand == nullptr) return false; const juce::ScopedLock hold (hand->lock); return hand->open || hand->fresh; }
bool HandPaint::show (juce::Graphics& g, juce::Component& c, const juce::String& tag)
{
    if (! c.isShowing()) return false; const auto r = c.getLocalBounds().toFloat(); const float k = (float) g.getInternalContext().getPhysicalPixelScaleFactor();
    if (auto* top = c.getTopLevelComponent()) { const auto p = top->getLocalPoint (&c, juce::Point<float>()) * (k * r.getWidth() / juce::jmax (1.0f, top->getLocalArea (&c, r).getWidth())); sharp = k; offset = { p.x - std::floor (p.x), p.y - std::floor (p.y) }; }
    if (! now.image.isValid() || now.tag != tag || std::abs (now.sharp - k) > 0.001f || now.offset.getDistanceFrom (offset) > 0.01f || now.image.getWidth() != (int) std::ceil (r.getWidth() * k + offset.x) || now.image.getHeight() != (int) std::ceil (r.getHeight() * k + offset.y)) return false;
    g.setOpacity (1.0f); g.drawImageTransformed (now.image, juce::AffineTransform::translation (-offset.x, -offset.y).scaled (1.0f / k)); return true;
}
void HandPaint::ask (juce::Component& c, const juce::String& tag, Draw d)
{
    if (sharp <= 0.0f || c.getWidth() < 4 || c.getHeight() < 4) return; if (hand == nullptr) hand = std::make_unique<Hand>();
    Hand::Job j; j.draw = std::move (d); j.tag = tag; j.sharp = sharp; j.offset = offset; j.area = c.getLocalBounds().toFloat(); j.w = (int) std::ceil (j.area.getWidth() * sharp + offset.x); j.h = (int) std::ceil (j.area.getHeight() * sharp + offset.y); hand->give (std::move (j));
}
}
