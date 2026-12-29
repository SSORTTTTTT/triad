#include "FxEditor.h"
#include "Filters.h"
#include "Tones.h"
#include "FxKit.h"

namespace ss::ui
{
// ---- FxAnim -----------------------------------------------------------------------------------------------------------------
struct FxAnim::Hand final : juce::Thread
{
    struct Job { juce::String type; juce::Colour colour; fxart::Live live; int w = 0, h = 0; float sharp = 1; juce::Point<float> offset; juce::Rectangle<float> area; };
    struct Done { juce::Image image; juce::String type; int mode = -1; float sharp = 0; juce::Point<float> offset; };
    Hand() : juce::Thread ("Sound Stitch: the picture") { startThread (juce::Thread::Priority::normal); }
    ~Hand() override { signalThreadShouldExit(); notify(); stopThread (6000); }
    void give (Job j) { { const juce::ScopedLock hold (lock); want = std::move (j); there = true; } notify(); }
    bool take (Done& to) { const juce::ScopedLock hold (lock); if (! fresh) return false; fresh = false; to = ready; return true; }
    void run() override
    {
        live::painter = true; live::crew = live::cores();
        while (! threadShouldExit())
        {
            Job j; { const juce::ScopedLock hold (lock); if (there) { j = std::move (want); there = false; } } if (j.w < 2) { wait (-1); continue; }
            const double t0 = juce::Time::getMillisecondCounterHiRes(); juce::Image im; for (auto& q : kept) if (q.isValid() && q.getReferenceCount() == 1 && q.getWidth() == j.w && q.getHeight() == j.h) { im = std::exchange (q, {}); im.clear (im.getBounds()); break; }
            if (! im.isValid()) im = juce::Image (juce::Image::ARGB, j.w, j.h, true, juce::SoftwareImageType());
            { juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (j.sharp).translated (j.offset.x, j.offset.y)); g.setColour (display()); g.fillRoundedRectangle (j.area, 14.0f); fxart::drawLive (g, j.area, j.type, j.colour, j.live); }
            const double ms = juce::Time::getMillisecondCounterHiRes() - t0; took = took <= 0.0 ? ms : took * 0.9 + ms * 0.1; ++made; { const juce::ScopedLock hold (lock); ready = { im, j.type, j.live.mode, j.sharp, j.offset }; fresh = true; } auto& place = kept[(size_t) (made.load() % (int) kept.size())]; place = im;
            if (ms > 9.0) wait ((int) (ms * 0.35));   // (a heavy one leaves the computer some room)
        }
    }
    juce::CriticalSection lock; Job want; Done ready; bool there = false, fresh = false; std::array<juce::Image, 4> kept; std::atomic<int> made { 0 }; std::atomic<double> took { 0.0 };
};
int FxAnim::paintedForTests() const { return hand != nullptr ? hand->made.load() : 0; }
double FxAnim::tookForTests() const { return hand != nullptr ? hand->took.load() : 0.0; }
FxAnim::FxAnim() { setOpaque (false); }
FxAnim::~FxAnim() { stopTimer(); screen = nullptr; hand = nullptr; }
fxart::State FxAnim::stateFor (const Effect& e)
{
    fxart::State s;
    const auto& t = e.type;
    auto n = [&] (int i) { return i < (int) e.params.size() ? (double) e.params[(size_t) i].normalised() : 0.0; };
    s.amount = n (e.mainKnob);
    s.mode = e.mode;
    if (t == "Filter")   // measured: a few milliseconds for the longer ones
    {
        const float shape = e.p (FilterEffect::shape), wet = e.p (FilterEffect::wet);
        const bool hill = filters::isDiffuser (e.mode);
        s.amount = 1.0;
        s.response = hill ? filters::diffuserHill (e.p (0), e.p (1), shape, wet, 301) : filters::response (e.mode, e.p (0), e.p (1), shape, wet, 301);
        if (hill) s.from = juce::jlimit (0.0, 1.0, std::log (e.p (0) / 20.0) / std::log (1000.0));
    }
    else if (t == "Compressor") s.amount = juce::jlimit (0.0, 1.0, (1.0 - n (0)) * (0.35 + 0.65 * std::pow (n (1), 0.45)) * 1.35);   // the lower the threshold and the harder the ratio, the tighter
    else if (t == "Multiband") for (int i = 0; i < 3; ++i) s.band[i] = n (i);
    else if (t == "Clipper") s.amount = juce::jlimit (0.0, 1.0, n (2) + (1.0 - n (0)) * 0.9);
    else if (t == "Reverb") s.amount = std::pow (n (2), 0.75);                              // the mix: a sprinkle up to pouring
    else if (t == "Convolve" || t == "Delay") s.amount = juce::jlimit (0.0, 1.0, 0.25 * n (e.mainKnob == 2 ? 0 : 1) + std::pow (n (2), 0.7) * 0.9);
    else if (t == "Hyper / Dimension") s.amount = juce::jlimit (0.0, 1.0, n (0) * 0.7 + n (1) * 0.5);
    else if (t == "Utility") s.amount = n (0);
    if (! e.on) s.amount *= 0.25;
    if (auto* w = dynamic_cast<const WaveshaperEffect*> (&e)) { s.curve = w->shownCurve(); s.curveMine = w->mode == WaveshaperEffect::drawn; }
    return s;
}
void FxAnim::show (const Effect* e, juce::Colour c)
{
    colour = c;
    const auto was = type;
    type = e != nullptr && e->type != "Utility" && e->type != "Multiband" && (fxart::hasAnimation (e->type) || fxart::isLive (*e)) ? e->type : juce::String();   // (V12: Utility is only knobs, Multiband has its own bands)
    setVisible (type.isNotEmpty());
    if (type.isEmpty()) { stopTimer(); screen = nullptr; hand = nullptr; return; }
    const bool wasLive = isLive; isLive = fxart::isLive (*e);
    if (isLive)
    {
        liveTo = fxart::liveValues (*e); speed = fxart::liveSpeed (*e); every = fxart::liveEvery (*e); live.mode = e->mode; live.way = type == "Distortion" ? fxart::distortionWay (e->mode) : 0; moves = fxart::movedByHits (*e); live.alpha = e->on ? 1.0 : 0.3;
        if (type == "Filter" && ! filters::isDiffuser (e->mode)) state = stateFor (*e); else { state.response.clear(); live.resp.clear(); }   // the filter's line
        if (live.resp.size() != state.response.size()) live.resp = state.response;
        if (was != type || ! wasLive || live.v.size() != liveTo.size()) { live.v = liveTo; for (auto& a : live.age) a = 9.0; if (every > 0.0) live.age[0] = every; if (notesPlayed) heard = notesPlayed(); }
    }
    else state = stateFor (*e);
    if (was != type || shownAmount < 0.0) { shownAmount = state.amount; phase = was == type ? phase : 0.0; paintMs = 0.0; }
    if (! isTimerRunning()) { last = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30); }
    if (isLive && screen == nullptr) screen = std::make_unique<juce::VBlankAttachment> (this, [this] { if (byHand()) { lastShown = juce::Time::getMillisecondCounterHiRes(); tick(); } }); else if (! isLive) { screen = nullptr; hand = nullptr; shown = {}; }
    setMouseCursor (type == "Waveshaper" ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
    repaint();
}
void FxAnim::advance (double dt)
{
    if (isLive)
    {
        live.T += dt * speed; const double k = 1.0 - std::exp (-dt * 11.0);
        for (size_t i = 0; i < live.v.size() && i < liveTo.size(); ++i) live.v[i] += (liveTo[i] - live.v[i]) * (fxart::liveGlides (type, i) ? k : 1.0);
        for (size_t i = 0; i < live.resp.size() && i < state.response.size(); ++i) live.resp[i] += (state.response[i] - live.resp[i]) * (float) (1.0 - std::exp (-dt * 16.0));   // the filter's line glides to where it goes, also from one type to another
        for (auto& a : live.age) a += dt;
        const int now = notesPlayed ? notesPlayed() : 0; const double loud = loudness ? (double) loudness() : 0.0; const bool hits = moves;
        if (hits) for (int i = 0; i < 4; ++i) live.rush += 1.1 * (type == "Distortion" ? fxart::hitForce (live.v) : 1.0) * (std::exp (-juce::jmax (0.0, live.age[i] - dt) / 0.22) - std::exp (-live.age[i] / 0.22));
        if (every > 0.0 && (now != heard || (live.age[0] > every && ! (hits && loud > 0.003)))) { for (int i = 3; i > 0; --i) live.age[i] = live.age[i - 1]; live.age[0] = 0.0; ++live.hits; pretend = now == heard; }   // a note, or when nothing plays one now and then
        heard = now;
        if (hits)   // how loud it is: against the loudest of the last few seconds, so a quiet sound moves the picture as much as a loud one
        {
            loudTop = juce::jmax (loud, loudTop * std::exp (-dt / 5.0), 0.02); shownLoud = juce::jmax (loud / loudTop, shownLoud * std::exp (-dt * 6.6));
            const double a = live.age[0]; live.level = juce::jlimit (0.0, 1.0, juce::jmax (loud > 0.003 || shownLoud > 0.02 ? shownLoud : 0.0, pretend ? (1.0 - std::exp (-a / 0.012)) * std::exp (-a / 0.55) : 0.0));
            if (type == "Compressor" || type == "Clipper") for (live.pastAt += dt * 60.0; live.pastAt >= 1.0; live.pastAt -= 1.0) { if (live.past.size() < 130) live.past.assign (130, 0.0f); live.past.erase (live.past.begin()); live.past.push_back ((float) live.level); }
        }
        if (type == "Filter" && ! live.resp.empty())   // V15 (733): what comes out, lows at the left, highs at the right. Nothing plays: now and then a soft note, as the line lets it through
        {
            live.tones.resize ((size_t) Tones::count, 0.0); double most = 0; const double a = live.age[0]; const bool still = quietFor > 1.2 && pretend; for (int i = 0; i < Tones::count; ++i)
            {
                const double u = std::log10 (Tones::hertz (i) / 20.0) / 3.0, q = i / 7.0; double to = tone ? Tones::height (i, tone (i)) : 0.0; if (still) to = juce::jmax (to, 0.50 * (1.0 - 0.35 * q) * juce::jlimit (0.0, 1.0, (double) live.resp[(size_t) (u * (double) (live.resp.size() - 1))]) * (1.0 - std::exp (-a / (0.045 - 0.035 * q))) * std::exp (-a / (0.52 - 0.36 * q)));
                auto& v = live.tones[(size_t) i]; v += (to - v) * (1.0 - std::exp (-dt / (to > v ? 0.022 : 0.060))); most = juce::jmax (most, v);
            }
            live.rush += dt * 2.2 * most; const double shown = juce::jmax (juce::jlimit (0.0, 1.0, (juce::Decibels::gainToDecibels (loud, -100.0) + 40.0) / 37.0), still ? 0.45 * (1.0 - std::exp (-a / 0.010)) * std::exp (-a / 0.34) : 0.0);
            for (live.pastAt += dt * 60.0; live.pastAt >= 1.0; live.pastAt -= 1.0) { if (live.past.size() < 80) live.past.assign (80, 0.0f); live.past.erase (live.past.begin()); live.past.push_back ((float) shown); }
        }
        // V15: the louder, the brighter, every picture. Nothing plays: as bright as the notes it pretends
        quietFor = loud > 0.003 ? 0.0 : quietFor + dt; const bool resting = quietFor > 1.2; const double a = live.age[0], shown = resting && every > 0.0 && pretend ? 0.45 * (1.0 - std::exp (-a / 0.012)) * std::exp (-a / 0.5) : 0.0;
        light.step (juce::jmax (loud, shown), dt, resting); live.light = type == "Filter" && ! live.resp.empty() ? 1.0 : light.light (fxart::power (type, live.v));
        return;
    }
    phase += dt / fxart::loopSeconds (type);
    const double k = 1.0 - std::exp (-dt * 9.0);
    shownAmount += (state.amount - shownAmount) * k;
    if (shownResponse.size() != state.response.size()) shownResponse = state.response;   // the filter's line glides to where it goes, also from one type to another
    else for (size_t i = 0; i < shownResponse.size(); ++i) shownResponse[i] += (state.response[i] - shownResponse[i]) * (float) (1.0 - std::exp (-dt * 16.0));
}
void FxAnim::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes(); if (byHand()) { if (std::abs (getTimerInterval() - 16) > 2) startTimer (16); if (now - lastShown > 120.0) tick(); return; }   // (the screen tells when; where it doesn't, the timer does)
    const double dt = juce::jlimit (0.0, 0.25, (now - last) * 0.001);
    last = now;
    if (! isShowing() || steppedForTests) return;
    advance (dt);
    // smooth where drawing is cheap, lighter where it isn't
    const int hz = paintMs < 5.0 ? 60 : (paintMs < 16.0 ? 30 : 20);
    if (std::abs (getTimerInterval() - 1000 / hz) > 2) startTimerHz (hz);
    repaint();
}
void FxAnim::tick()
{
    const double now = juce::Time::getMillisecondCounterHiRes(); if (now - last < 12.0) return;   // (a screen with 120 pictures a second: every other one)
    const double dt = juce::jlimit (0.0, 0.25, (now - last) * 0.001); last = now; if (! isShowing()) return; advance (dt); if (sharp <= 0.0f || getWidth() < 4) { repaint(); return; }
    if (hand == nullptr) hand = std::make_unique<Hand>(); if (Hand::Done q; hand->take (q)) { shown.image = q.image; shown.type = q.type; shown.mode = q.mode; shown.sharp = q.sharp; shown.offset = q.offset; repaint(); }
    Hand::Job j; j.type = type; j.colour = colour.brighter (0.12f); j.live = live; j.sharp = sharp; j.offset = offset; j.area = getLocalBounds().toFloat(); j.w = (int) std::ceil (j.area.getWidth() * sharp + offset.x); j.h = (int) std::ceil (j.area.getHeight() * sharp + offset.y); hand->give (std::move (j));
}
void FxAnim::paint (juce::Graphics& g)
{
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    const auto r = getLocalBounds().toFloat();
    if (byHand() && isShowing())
    {
        // as sharp as the screen, and its points exactly on the screen's (so nothing is worked out twice)
        const float k = (float) g.getInternalContext().getPhysicalPixelScaleFactor(); if (auto* top = getTopLevelComponent()) { const auto p = top->getLocalPoint (this, juce::Point<float>()) * (k * r.getWidth() / juce::jmax (1.0f, top->getLocalArea (this, r).getWidth())); sharp = k; offset = { p.x - std::floor (p.x), p.y - std::floor (p.y) }; }
        if (shown.image.isValid() && shown.type == type && shown.mode == live.mode && std::abs (shown.sharp - k) < 0.001f && shown.offset.getDistanceFrom (offset) < 0.01f && std::abs ((float) shown.image.getWidth() - (r.getWidth() * k + offset.x)) < 1.01f) { g.setOpacity (1.0f); g.drawImageTransformed (shown.image, juce::AffineTransform::translation (-offset.x, -offset.y).scaled (1.0f / k)); return; }
    }
    g.setColour (display()); g.fillRoundedRectangle (r, 14.0f);
    if (isLive) { fxart::drawLive (g, r, type, colour.brighter (0.12f), live); const double took = juce::Time::getMillisecondCounterHiRes() - t0; paintMs = paintMs <= 0.0 ? took : paintMs * 0.9 + took * 0.1; return; }
    auto s = state;
    s.amount = phaseForTests >= 0.0 ? state.amount : shownAmount;
    if (phaseForTests < 0.0 && shownResponse.size() == state.response.size()) s.response = shownResponse;
    fxart::drawAnimation (g, r, type, colour.brighter (0.12f), phaseForTests >= 0.0 ? phaseForTests : phase, s);
    if (type == "Waveshaper" && isMouseOver())
    {
        g.setColour (paper().withAlpha (0.55f)); g.setFont (body (11.0f));
        g.drawText ("Draw the curve", r.reduced (14.0f, 9.0f), juce::Justification::bottomRight, false);
    }
    const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
    paintMs = paintMs <= 0.0 ? ms : paintMs * 0.9 + ms * 0.1;
}
juce::Point<float> FxAnim::toField (juce::Point<float> p) const
{
    const auto f = fxart::waveshaperField (getLocalBounds().toFloat());
    return { juce::jlimit (0.0f, 1.0f, (p.x - f.getX()) / f.getWidth()), juce::jlimit (0.0f, 1.0f, (f.getBottom() - p.y) / f.getHeight()) };
}
void FxAnim::mouseMove (const juce::MouseEvent&) { if (type == "Waveshaper") repaint(); }
void FxAnim::mouseDown (const juce::MouseEvent& e)
{
    if (type != "Waveshaper" || ! fxart::waveshaperField (getLocalBounds().toFloat()).expanded (14.0f).contains (e.position)) { lastDraw = { -1.0f, 0.0f }; return; }
    lastDraw = toField (e.position);
    if (onDraw) onDraw (lastDraw.x, lastDraw.y, lastDraw.x, lastDraw.y);
}
void FxAnim::mouseDrag (const juce::MouseEvent& e)
{
    if (type != "Waveshaper" || lastDraw.x < 0.0f) return;
    const auto p = toField (e.position);
    if (onDraw) onDraw (lastDraw.x, lastDraw.y, p.x, p.y);
    lastDraw = p;
}

// ---- FxWave -----------------------------------------------------------------------------------------------------------------
FxWave::FxWave() : juce::Thread ("effect waveform") { setInterceptsMouseClicks (false, false); }
FxWave::~FxWave() { signalThreadShouldExit(); notify(); stopThread (4000); }
double FxWave::secondsFor (const juce::String& t)
{
    return t == "Reverb" || t == "Convolve" ? 1.1 : t == "Delay" ? 1.4 : t == "Bode" ? 0.6 : t == "Compressor" || t == "Multiband" || t == "Utility" || t.startsWith ("Splitter") ? 0.5 : t == "EQ" ? 0.2 : 0.13;
}
FxWave::Shape FxWave::shapeOf (const juce::AudioBuffer<float>& b, double sr, double seconds)
{
    constexpr int cols = 900;
    Shape s; s.lo.assign (cols, 0.0f); s.hi.assign (cols, 0.0f);
    const auto N = (juce::int64) (seconds * sr);
    // both sides together, unless they cancel each other out (one of them flipped): then the left one
    const int seen = (int) juce::jmin (N, (juce::int64) b.getNumSamples()); double both = 0.0, left = 0.0;
    if (b.getNumChannels() > 1) for (int k = 0; k < seen; k += 3) { const double l = b.getSample (0, k), r = b.getSample (1, k); both += (l + r) * (l + r) * 0.25; left += l * l; }
    const int chans = b.getNumChannels() > 1 && both < left * 0.12 ? 1 : b.getNumChannels();
    for (int i = 0; i < cols; ++i)
    {
        const int a = (int) (N * i / cols), z = juce::jmax (a + 1, (int) (N * (i + 1) / cols));
        if (a >= b.getNumSamples() || b.getNumChannels() == 0) break;
        float lo = 1.0e9f, hi = -1.0e9f;
        for (int k = a; k < juce::jmin (z, b.getNumSamples()); ++k)
        {
            float v = 0.0f;
            for (int ch = 0; ch < chans; ++ch) v += b.getSample (ch, k);
            v /= (float) chans;
            lo = juce::jmin (lo, v); hi = juce::jmax (hi, v);
        }
        s.lo[(size_t) i] = lo; s.hi[(size_t) i] = hi;
    }
    return s;
}
void FxWave::show (std::shared_ptr<const juce::AudioBuffer<float>> in, double sr, const Chain* chain, int index, juce::Colour c)
{
    colour = c;
    if (in == nullptr || in->getNumSamples() == 0 || chain == nullptr || index < 0 || index >= (int) chain->effects.size())
    {
        signature = {}; before = after = target = {}; ++serial; shownSerial = serial; repaint(); return;
    }
    auto job = std::make_unique<Job>();
    job->in = in; job->sr = sr;
    juce::String sig = juce::String::toHexString ((juce::pointer_sized_int) in.get()) + "|";
    for (int i = 0; i <= index; ++i) { job->chain.effects.push_back (chain->effects[(size_t) i]->clone()); sig << chain->effects[(size_t) i]->toTree().toXmlString (juce::XmlElement::TextFormat().singleLine()); }
    if (sig == signature) { repaint(); return; }   // nothing that matters has changed
    signature = sig;
    job->serial = ++serial;
    { const juce::ScopedLock sl (lock); next = std::move (job); }
    if (! isThreadRunning()) startThread (juce::Thread::Priority::low);
    notify();
    startTimerHz (60);
}
void FxWave::run()
{
    while (! threadShouldExit())
    {
        std::unique_ptr<Job> job;
        { const juce::ScopedLock sl (lock); job = std::move (next); }
        if (job == nullptr) { wait (-1); continue; }
        const auto& last = *job->chain.effects.back();
        const double secs = secondsFor (last.type);
        // enough of the sound for the view (and for the effects that look at the whole of it)
        const int n = (int) (juce::jmax (0.9, secs * 1.1) * job->sr);
        juce::AudioBuffer<float> b (job->in->getNumChannels(), n);
        b.clear();
        for (int ch = 0; ch < b.getNumChannels(); ++ch) b.copyFrom (ch, 0, *job->in, ch, 0, juce::jmin (n, job->in->getNumSamples()));
        for (size_t i = 0; i + 1 < job->chain.effects.size(); ++i) if (job->chain.effects[i]->on) job->chain.effects[i]->process (b, job->sr);
        auto r = std::make_shared<Result>();
        r->serial = job->serial;
        r->before = shapeOf (b, job->sr, secs);
        { const juce::ScopedLock sl (lock); if (next != nullptr) continue; }   // something newer is waiting
        if (last.on) job->chain.effects.back()->process (b, job->sr);
        r->after = shapeOf (b, job->sr, secs);
        const juce::ScopedLock sl (lock);
        ready = std::move (r);
    }
}
void FxWave::timerCallback()
{
    std::shared_ptr<Result> r;
    { const juce::ScopedLock sl (lock); r = std::move (ready); }
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (r != nullptr)
    {
        before = r->before; target = r->after; shownSerial = r->serial;
        startAfter = after; glideFrom = now;
        if (startAfter.lo.size() != target.lo.size()) { after = target; startAfter = target; }
    }
    if (startAfter.lo.size() == target.lo.size() && ! target.lo.empty())   // the lit wave glides to its new shape
    {
        const float u = (float) juce::jlimit (0.0, 1.0, (now - glideFrom) / 90.0);
        after.lo.resize (target.lo.size()); after.hi.resize (target.hi.size());
        for (size_t i = 0; i < target.lo.size(); ++i)
        {
            after.lo[i] = startAfter.lo[i] + (target.lo[i] - startAfter.lo[i]) * u;
            after.hi[i] = startAfter.hi[i] + (target.hi[i] - startAfter.hi[i]) * u;
        }
        repaint();
        if (u >= 1.0f && shownSerial == serial) stopTimer();
    }
    else if (shownSerial == serial) { stopTimer(); repaint(); }
}
void FxWave::waitForTests()
{
    for (int i = 0; i < 1000 && shownSerial != serial; ++i) { juce::Thread::sleep (5); timerCallback(); }
    juce::Thread::sleep (100); timerCallback();
}
void FxWave::drawShape (juce::Graphics& g, juce::Rectangle<float> r, const Shape& s, float scale, juce::Colour c, bool lit) const
{
    const int n = (int) s.lo.size();
    if (n == 0) return;
    const float step = r.getWidth() / (float) n;
    auto X = [&] (int i) { return r.getX() + ((float) i + 0.5f) * step; };
    auto Y = [&] (float v) { return r.getCentreY() - juce::jlimit (-1.0f, 1.0f, v * scale) * r.getHeight() * 0.47f; };
    juce::Path fill, top, bottom;
    fill.startNewSubPath (r.getX(), r.getCentreY());
    for (int i = 0; i < n; ++i) fill.lineTo (X (i), Y (juce::jmax (0.0f, s.hi[(size_t) i])));
    fill.lineTo (r.getRight(), r.getCentreY());
    for (int i = n; --i >= 0;) fill.lineTo (X (i), Y (juce::jmin (0.0f, s.lo[(size_t) i])));
    fill.closeSubPath();
    g.setColour (c.withMultipliedAlpha (lit ? 0.30f : 0.16f)); g.fillPath (fill);
    // one line where the wave is wider than a pixel column, its two edges where it isn't
    juce::Path line; bool open = false;
    for (int i = 0; i < n; ++i)
    {
        const float a = Y (s.hi[(size_t) i]), z = Y (s.lo[(size_t) i]), m = (a + z) * 0.5f;
        if (! open) { line.startNewSubPath (X (i), m); open = true; } else line.lineTo (X (i), m);
        if (std::abs (z - a) > step * 3.0f) { line.lineTo (X (i), a); line.lineTo (X (i), z); line.lineTo (X (i), m); }
    }
    const auto j = juce::PathStrokeType::curved; const auto e = juce::PathStrokeType::rounded;
    if (lit) { g.setColour (c.withMultipliedAlpha (0.16f)); g.strokePath (line, juce::PathStrokeType (4.0f, j, e)); }
    g.setColour (c.withMultipliedAlpha (lit ? 0.95f : 0.30f)); g.strokePath (line, juce::PathStrokeType (lit ? 1.3f : 1.0f, j, e));
}
void FxWave::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (display()); g.fillRoundedRectangle (r, 14.0f);
    const auto wr = r.reduced (14.0f, 16.0f);
    g.setColour (gridInk().withAlpha (0.10f)); g.fillRect (wr.withHeight (1.0f).withY (wr.getCentreY()));
    float pk = 1.0e-4f;
    for (auto* s : { &before, &target }) for (size_t i = 0; i < s->lo.size(); ++i) pk = juce::jmax (pk, std::abs (s->lo[i]), std::abs (s->hi[i]));
    if (before.lo.empty())
    {
        g.setColour (paper().withAlpha (0.35f)); g.setFont (body (12.0f));
        g.drawText ("Load a sound to see what this does to it", r, juce::Justification::centred);
        return;
    }
    juce::Graphics::ScopedSaveState keep (g);
    g.reduceClipRegion (wr.toNearestInt().expanded (0, 2));
    drawShape (g, wr, before, 1.0f / pk, juce::Colours::white, false);
    drawShape (g, wr, after, 1.0f / pk, colour.brighter (0.2f), true);
}
}
