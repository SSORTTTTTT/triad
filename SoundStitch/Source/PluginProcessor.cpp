#include "PluginProcessor.h"
#include "Presets.h"
#if ! SS_ENGINE_ONLY
 #include "PluginEditor.h"
#endif


SoundStitchProcessor::SoundStitchProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread ("Sound Stitch render")
{
    // V11: a new instance starts on the output stage chosen in the settings ("Output on load"), OFF unless changed
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "SoundStitch"; o.folderName = "Sound Stitch"; o.filenameSuffix = "settings";
        o.osxLibrarySubFolder = "Application Support"; o.storageFormat = juce::PropertiesFile::storeAsXML;
        juce::PropertiesFile pf (o);
        settings.level = juce::jlimit (0, 2, pf.getIntValue ("defaultLevel", 2));
    }
    settings.wholeSemis = wholeSemitones();
    startThread (juce::Thread::Priority::normal);
    tails.startThread (juce::Thread::Priority::high);
}

SoundStitchProcessor::~SoundStitchProcessor()
{
    if (mutateWork.valid()) mutateWork.wait();
    tails.signalThreadShouldExit(); tails.wake.signal(); tails.stopThread (8000);
    signalThreadShouldExit();
    wake.signal();
    stopThread (4000);
}

// V18 (30 Dec, 03:43): how sounds are tuned is a setting of the user's: whole semitones, unless changed. A new Sound Stitch starts with it, and no preset changes it. (A song keeps what it was saved with)
bool SoundStitchProcessor::wholeSemitones()
{
    juce::PropertiesFile::Options o; o.applicationName = "SoundStitch"; o.folderName = "Sound Stitch"; o.filenameSuffix = "settings"; o.osxLibrarySubFolder = "Application Support"; o.storageFormat = juce::PropertiesFile::storeAsXML;
    return juce::PropertiesFile (o).getBoolValue ("wholeSemis", true);
}

// ---- Model ------------------------------------------------------------------------------------------------------------
bool SoundStitchProcessor::loadSound (int index, const juce::File& file, juce::String& error)
{
    ss::Sound s;
    if (! ss::loadSound (file, s, error)) return false;
    rememberOwn (file); checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        sounds[(size_t) juce::jlimit (0, 1, index)] = std::move (s);
        ++soundVersion[(size_t) juce::jlimit (0, 1, index)];
    }
    settingsChanged();
    return true;
}
void SoundStitchProcessor::setSoundForTests (int index, const ss::Sound& s)
{
    {
        const juce::ScopedLock sl (modelLock);
        sounds[(size_t) juce::jlimit (0, 1, index)] = s;
        ++soundVersion[(size_t) juce::jlimit (0, 1, index)];
    }
    settingsChanged();
}
void SoundStitchProcessor::clearSound (int index)
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        sounds[(size_t) juce::jlimit (0, 1, index)] = ss::Sound();
        ++soundVersion[(size_t) juce::jlimit (0, 1, index)];
    }
    settingsChanged();
}
bool SoundStitchProcessor::matchLoudness()   // V20 (30 Dec, 14:00): the quieter one comes up to the louder one, never the other way round. As one sees it on the waveforms: by its level, not by what the ear makes of its lows
{
    std::array<double, 2> loud { -100.0, -100.0 }; for (int i = 0; i < 2; ++i)   // as it goes into the stitch or the blend: with its own effects, from where it starts, the first three seconds
    {
        const auto& snd = sounds[(size_t) i]; if (! snd.loaded()) return false; const int from = juce::jlimit (0, juce::jmax (0, snd.audio.getNumSamples() - 1), snd.analysis.onset), n = juce::jmin (snd.audio.getNumSamples() - from, (int) (3.0 * snd.sampleRate)); juce::AudioBuffer<float> b (juce::jmax (1, snd.audio.getNumChannels()), n); for (int c = 0; c < b.getNumChannels(); ++c) b.copyFrom (c, 0, snd.audio, c, from, n);
        (i == 0 ? settings.chainA : settings.chainB).process (b, snd.sampleRate); loud[(size_t) i] = ss::loudest (b, snd.sampleRate) + (i == 0 ? settings.volDbA : settings.volDbB);
    }
    if (loud[0] < -90.0 || loud[1] < -90.0) return false; const int which = loud[0] < loud[1] ? 0 : 1; const auto tenth = [] (double v) { return std::round (10.0f * (float) v) / 10.0f; }; float up = tenth (loud[(size_t) (1 - which)] - loud[(size_t) which]); if (up < 0.05f) return false;
    const float room = 12.0f - (which == 0 ? settings.volDbA : settings.volDbB), rest = juce::jmax (0.0f, up - room); up -= rest;   // (at the top of its slider the louder one meets it halfway: only when they are more than that apart)
    checkpoint (true); edit ([which, up, rest] (ss::Settings& s) { (which == 0 ? s.volDbA : s.volDbB) += up; auto& o = which == 0 ? s.volDbB : s.volDbA; o = juce::jmax (-24.0f, o - rest); }); return true;
}
void SoundStitchProcessor::swapSounds()
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        settings.swapped = settings.blendSwapped = ! settings.turned();   // (one order for Stitch, Blend and the Instrument page)
    }
    settingsChanged();
}
void SoundStitchProcessor::swapBlend()
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        settings.swapped = settings.blendSwapped = ! settings.turned();
    }
    settingsChanged();
}
void SoundStitchProcessor::settingsChanged()
{
    pushInstrument();
    ++version;
    wake.signal();
    sendChangeMessage();
}

// ---- Editing the waveforms --------------------------------------------------------------------------------------------------
void SoundStitchProcessor::applyWaveEdit (int index, const ss::Edit& e)
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        if (index == 2) combinedEdits[(size_t) juce::jlimit (0, 1, settings.mode)].push_back (e);
        else
        {
            auto& s = sounds[(size_t) juce::jlimit (0, 1, index)];
            if (! s.loaded()) return;
            ss::applyEdit (s.audio, s.sampleRate, e);
            s.analysis = ss::analyse (s.audio, s.sampleRate);   // auto-cut, hit and key follow the edited audio
            ++soundVersion[(size_t) juce::jlimit (0, 1, index)];
        }
    }
    settingsChanged();
}
bool SoundStitchProcessor::copyToClipboard (int index, double a, double b)
{
    const juce::AudioBuffer<float>* src = nullptr;
    double rate = 44100.0;
    auto r = getRenderedResult();
    if (index == 2) { if (r == nullptr) return false; src = &r->audio; rate = r->sampleRate; }
    else { const auto& s = sounds[(size_t) juce::jlimit (0, 1, index)]; src = &s.audio; rate = s.sampleRate; }
    const int n = src->getNumSamples();
    const int i0 = juce::jlimit (0, n, (int) std::round (a * rate)), i1 = juce::jlimit (i0, n, (int) std::round (b * rate));
    if (i1 <= i0) return false;
    auto c = std::make_shared<juce::AudioBuffer<float>> (2, i1 - i0);
    for (int ch = 0; ch < 2; ++ch) c->copyFrom (ch, 0, *src, juce::jmin (ch, src->getNumChannels() - 1), i0, i1 - i0);
    clipboard = c;
    clipboardRate = rate;
    return true;
}
ss::Edit SoundStitchProcessor::makePaste (double a, double b) const
{
    ss::Edit e;
    e.type = ss::Edit::insert;
    e.a = a; e.b = juce::jmax (a, b);
    e.clip = clipboard;
    e.clipRate = clipboardRate;
    return e;
}
void SoundStitchProcessor::clearCombinedEdits()
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        combinedEdits[(size_t) juce::jlimit (0, 1, settings.mode)].clear();
    }
    settingsChanged();
}

// ---- Undo ------------------------------------------------------------------------------------------------------------------
SoundStitchProcessor::Snapshot SoundStitchProcessor::snapshot()
{
    const juce::ScopedLock sl (modelLock);
    Snapshot s;
    s.settings = settings.toTree();
    for (size_t i = 0; i < 2; ++i)
    {
        // a sound is copied only when it changed since the last snapshot; otherwise the snapshots share it
        if (cachedVersion[i] != soundVersion[i] || soundCache[i] == nullptr)
        {
            soundCache[i] = std::make_shared<const ss::Sound> (sounds[i]);
            cachedVersion[i] = soundVersion[i];
        }
        s.sounds[i] = soundCache[i];
    }
    s.edits = combinedEdits; s.preset = currentPreset; s.file = currentPresetFile; s.files = presetFiles;
    return s;
}
void SoundStitchProcessor::restore (const Snapshot& s)
{
    {
        const juce::ScopedLock sl (modelLock);
        settings.fromTree (s.settings);
        pushInstrument();
        for (size_t i = 0; i < 2; ++i)
        {
            if (s.sounds[i] != nullptr) sounds[i] = *s.sounds[i];
            ++soundVersion[i];
            soundCache[i] = s.sounds[i];
            cachedVersion[i] = soundVersion[i];
        }
        combinedEdits = s.edits;
    }
    currentPreset = s.preset; currentPresetFile = s.file; presetFiles = s.files;
    settingsChanged();
}
void SoundStitchProcessor::checkpoint (bool force)
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    toggledBack = false;
    if (! force && now - lastCheckpoint < 500.0 && ! undoStack.empty()) { lastCheckpoint = now; return; }   // one knob move = one step
    lastCheckpoint = now;
    undoStack.push_back (snapshot());
    if (undoStack.size() > 200) undoStack.erase (undoStack.begin());
    redoStack.clear();
}
void SoundStitchProcessor::undo()
{
    if (undoStack.empty()) return;
    redoStack.push_back (snapshot());
    auto s = std::move (undoStack.back());
    undoStack.pop_back();
    restore (s);
    lastCheckpoint = 0;
}
void SoundStitchProcessor::redo()
{
    if (redoStack.empty()) return;
    undoStack.push_back (snapshot());
    auto s = std::move (redoStack.back());
    redoStack.pop_back();
    restore (s);
    lastCheckpoint = 0;
}
void SoundStitchProcessor::undoToggle()
{
    if (toggledBack && canRedo()) { redo(); toggledBack = false; }
    else if (canUndo()) { undo(); toggledBack = true; }
}

// ---- Rendering -----------------------------------------------------------------------------------------------------------
namespace
{
void levelLike (juce::AudioBuffer<float>& b, const SoundStitchProcessor::RenderInputs& in)   // the level stage, as it was for the whole sound
{
    if (in.s.level == 0) { for (int ch = 0; ch < b.getNumChannels(); ++ch) { auto* d = b.getWritePointer (ch); for (int i = 0; i < b.getNumSamples(); ++i) d[i] = ss::softClip (d[i]); } }
    else if (in.s.level == 1) b.applyGain (in.levelGain);
}
}
juce::AudioBuffer<float> SoundStitchProcessor::renderPass (const RenderInputs& in, double sampleRate, const ss::RenderPass& pass, ss::RenderInfo* out)
{
    ss::RenderInfo info;
    juce::AudioBuffer<float> r;
    if (in.hq)
    {
        // render at twice the rate (cleaner distortion), then back down
        auto big = ss::render (in.a, in.b, in.s, sampleRate * 2.0, &info, pass);
        const int n = big.getNumSamples() / 2;
        r.setSize (2, juce::jmax (1, n));
        r.clear();
        for (int ch = 0; ch < 2 && big.getNumSamples() > 0; ++ch)
        {
            juce::WindowedSincInterpolator interp;
            std::vector<float> src ((size_t) big.getNumSamples() + 256, 0.0f);
            std::copy (big.getReadPointer (ch), big.getReadPointer (ch) + big.getNumSamples(), src.begin());
            interp.process (2.0, src.data(), r.getWritePointer (ch), n, (int) src.size(), 0);
        }
        info.stitchSample /= 2;
        if (info.mixB != nullptr)   // back to the output rate, like the audio
        {
            auto half = std::make_shared<std::vector<float>> ((size_t) juce::jmax (1, n));
            for (size_t i = 0; i < half->size(); ++i) (*half)[i] = (*info.mixB)[juce::jmin (info.mixB->size() - 1, i * 2)];
            info.mixB = half;
        }
        if (info.blendParts != nullptr)   // the parts too (display only: a pair average is enough)
        {
            auto& p = *info.blendParts;
            for (auto* v : { &p.a, &p.b, &p.ring })
            {
                std::vector<float> h ((size_t) juce::jmax (1, n), 0.0f);
                for (size_t i = 0; i < h.size(); ++i)
                {
                    const size_t j = juce::jmin (v->size() - 1, i * 2), k = juce::jmin (v->size() - 1, i * 2 + 1);
                    h[i] = v->empty() ? 0.0f : 0.5f * ((*v)[j] + (*v)[k]);
                }
                *v = std::move (h);
            }
            p.sr = sampleRate;
        }
    }
    else
        r = ss::render (in.a, in.b, in.s, sampleRate, &info, pass);
    // the edits made on the combined sound, on top of the stitch
    for (const auto& e : in.edits) ss::applyEdit (r, sampleRate, e);
    if (! in.edits.empty()) info.lengthS = r.getNumSamples() / sampleRate;
    if (out != nullptr) *out = info;
    return r;
}

std::shared_ptr<SoundStitchProcessor::Rendered> SoundStitchProcessor::doRender (double sampleRate)
{
    auto in = std::make_shared<RenderInputs>();
    ss::Settings& s = in->s;
    int v;
    {
        const juce::ScopedLock sl (modelLock);
        in->a = sounds[0]; in->b = sounds[1];
        s.fromTree (settings.toTree());
        in->edits = combinedEdits[(size_t) juce::jlimit (0, 1, settings.mode)];
        v = version.load();
    }
    in->hq = hq.load();
    for (auto* c : { &s.chainA, &s.chainB, &s.chainC }) c->followTempo (hostBpm.load());   // the times set as note values
    auto r = std::make_shared<Rendered>();
    r->version = v;
    r->sampleRate = sampleRate;
    r->audio = renderPass (*in, sampleRate, {}, &r->info);
    // V12: what of it rings on after a note: all of it less the same without the reverbs and delays
    const bool rings = s.playOut && (s.chainA.ringsOn() || s.chainB.ringsOn() || s.chainC.ringsOn());
    if (s.chainA.ringsOn() || s.chainB.ringsOn() || s.chainC.ringsOn())   // (the end of a tail that nobody can hear isn't kept: the view, the export and the voices are shorter)
    {
        const int n0 = r->audio.getNumSamples(); int n = n0; while (n > 1024 && r->audio.getMagnitude (juce::jmax (0, n - 512), juce::jmin (512, n)) < 5.0e-5f) n -= 512;
        if (n < n0) { r->audio.setSize (r->audio.getNumChannels(), n, true, false, false); const int f = juce::jmin (n / 2, (int) (0.02 * sampleRate)); r->audio.applyGainRamp (n - f, f, 1.0f, 0.0f); r->info.lengthS = n / sampleRate; }
    }
    juce::AudioBuffer<float> plain;
    if (rings) { ss::RenderPass pass; pass.noTails = true; pass.as = &r->info.measured; plain = renderPass (*in, sampleRate, pass, nullptr); }
    // the last stage: what plays, previews, drags and saves all come from here, so they are the same sound
    ss::applyLevel (r->audio, s.level, r->info);
    in->as = r->info.measured; in->length = r->audio.getNumSamples(); in->levelGain = juce::Decibels::decibelsToGain (r->info.levelDb);
    if (rings)
    {
        levelLike (plain, *in);
        r->ringing.makeCopyOf (r->audio);
        for (int ch = 0; ch < juce::jmin (r->ringing.getNumChannels(), plain.getNumChannels()); ++ch) r->ringing.addFrom (ch, 0, plain, ch, 0, juce::jmin (plain.getNumSamples(), r->ringing.getNumSamples()), -1.0f);
        r->made = in;
    }
    tailLength = rings ? juce::jmin (12.0, r->audio.getNumSamples() / sampleRate) : 0.0;
    // the blend's parts give the waveform while Mix or the ADSR turns: matched to the peak of what really came out
    if (r->info.blendParts != nullptr)
    {
        auto& p = *r->info.blendParts;
        if (! in->edits.empty() || (int) p.a.size() != r->audio.getNumSamples()) r->info.blendParts = nullptr;
        else
        {
            std::vector<float> mono, w;
            p.scale = 1.0f;
            ss::blendPreview (p, s, mono, w);
            float pk = 0.0f, real = 0.0f;
            for (auto q : mono) pk = juce::jmax (pk, std::abs (q));
            const int nc = r->audio.getNumChannels();
            for (int i = 0; i < r->audio.getNumSamples(); ++i)
            {
                float m = 0.0f;
                for (int ch = 0; ch < nc; ++ch) m += r->audio.getSample (ch, i);
                real = juce::jmax (real, std::abs (m / (float) juce::jmax (1, nc)));
            }
            p.scale = pk > 1.0e-9f ? real / pk : 1.0f;
        }
    }
    return r;
}

// ---- V12: the tails ------------------------------------------------------------------------------------------------------
std::shared_ptr<const juce::AudioBuffer<float>> SoundStitchProcessor::TailMaker::make (const std::shared_ptr<Rendered>& from, double at, double len)
{
    const int qa = juce::roundToInt (at * 1000.0), ql = juce::jmax (1, juce::roundToInt (len * 1000.0));
    {
        const juce::ScopedLock sl (lock);
        for (auto& k : kept) if (k.from == from && k.at == qa && k.len == ql) return k.tail;
    }
    ss::RenderPass pass; pass.stopAt = qa * 0.001; pass.stopLen = ql * 0.001; pass.as = &from->made->as;
    auto b = std::make_shared<juce::AudioBuffer<float>> (renderPass (*from->made, from->sampleRate, pass, nullptr));
    levelLike (*b, *from->made);
    int n = b->getNumSamples(); while (n > 64 && b->getMagnitude (juce::jmax (0, n - 512), juce::jmin (512, n)) < 2.0e-5f) n = juce::jmax (0, n - 512);   // (silence at the end: the voice is free again)
    b->setSize (b->getNumChannels(), juce::jmax (1, n), true, false, false);
    const juce::ScopedLock sl (lock);
    kept.erase (std::remove_if (kept.begin(), kept.end(), [&] (const Kept& k) { return k.from != from; }), kept.end());
    if (kept.size() > 40) kept.erase (kept.begin(), kept.begin() + 8);
    kept.push_back ({ from, qa, ql, b });
    return b;
}
void SoundStitchProcessor::TailMaker::run()
{
    while (! threadShouldExit())
    {
        wake.wait (100);
        for (auto& j : owner.jobs)
        {
            if (threadShouldExit()) return;
            if (j.state.load() == 1 && ! j.given.load()) { j.tail = make (j.from, j.at, j.len); j.state = 2; }
            if (j.state.load() != 0 && j.given.load()) { j.tail = nullptr; j.from = nullptr; j.given = false; j.state = 0; }
        }
    }
}

void SoundStitchProcessor::run()
{
    int done = -1;
    while (! threadShouldExit())
    {
        wake.wait (200);
        if (threadShouldExit()) break;
        if (tempoMoved.exchange (false))   // the project has another tempo: times set as note values follow it
        {
            const juce::ScopedLock sl (modelLock);
            if (settings.chainA.usesTempo() || settings.chainB.usesTempo() || settings.chainC.usesTempo()) ++version;
        }
        if (version.load() == done) continue;
        juce::Thread::sleep (25);   // let a burst of knob moves settle
        busy = true;
        const int v = version.load();
        auto r = doRender (hostRate.load());
        busy = false;
        if (version.load() != v) continue;   // changed again while rendering: go again
        {
            const juce::SpinLock::ScopedLockType sl (resultLock);
            if (result != nullptr) retired.push_back (result);
            result = r;
        }
        retired.erase (std::remove_if (retired.begin(), retired.end(), [] (const auto& p) { return p.use_count() == 1; }), retired.end());
        done = v;
        ++rendersDone;
        triggerAsyncUpdate();
    }
}

void SoundStitchProcessor::renderNow()
{
    auto r = doRender (hostRate.load());
    const juce::SpinLock::ScopedLockType sl (resultLock);
    if (result != nullptr) retired.push_back (result);
    result = r;
}

std::shared_ptr<const SoundStitchProcessor::Rendered> SoundStitchProcessor::getRenderedResult() const
{
    const juce::SpinLock::ScopedLockType sl (resultLock);
    return result;
}
const juce::AudioBuffer<float>& SoundStitchProcessor::getRendered() const
{
    static juce::AudioBuffer<float> empty;
    const juce::SpinLock::ScopedLockType sl (resultLock);
    return result != nullptr ? result->audio : empty;
}
juce::AudioBuffer<float> SoundStitchProcessor::renderForExport (double rate)
{
    const double sampleRate = hostRate.load();   // always what the plug-in plays (its effects at the project's rate); another rate is only converted at the end
    // the whole sound as a held note plays it: with the Attack, Decay and Sustain of the Instrument page (the same steps as in processBlock)
    auto audio = doRender (sampleRate)->audio; ss::Adsr e; { const juce::ScopedLock sl (modelLock); e = settings.amp; }
    const float aS = (float) juce::jmax (1.0, e.a * 0.001 * sampleRate), dS = (float) juce::jmax (1.0, e.d * 0.001 * sampleRate), sus = juce::jlimit (0.0f, 1.0f, e.s); const int n = audio.getNumSamples(), chans = audio.getNumChannels();
    if (aS <= 1.0f && sus >= 1.0f) return ss::atRate (audio, sampleRate, rate); float level = 0; int stage = 1, last = n;
    for (int i = 0; i < n; ++i)
    {
        if (stage == 1) { level += 1.0f / aS; if (level >= 1.0f) { level = 1.0f; stage = 2; } } else if (stage == 2) { level -= (1.0f - sus) / dS; if (level <= sus) { level = sus; stage = 3; if (sus <= 0.0f) last = juce::jmin (n, i + 1); } }
        for (int c = 0; c < chans; ++c) audio.getWritePointer (c)[i] *= level;
    }
    if (last < n) audio.setSize (chans, juce::jmax (1, last), true, false, false);   // (faded out before its end: no silence after it)
    return ss::atRate (audio, sampleRate, rate);
}

// ---- Playback ---------------------------------------------------------------------------------------------------------------
void SoundStitchProcessor::preview (bool start)
{
    if (start) { previewRequest = true; previewOn = true; }
    else { previewStop = true; previewOn = false; }
}

void SoundStitchProcessor::prepareToPlay (double sampleRate, int)
{
    if (! juce::approximatelyEqual (sampleRate, hostRate.load()))
    {
        hostRate = sampleRate;
        settingsChanged();
    }
}

bool SoundStitchProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void SoundStitchProcessor::pushInstrument()
{
    const auto& s = settings;
    inst.a = s.amp.a; inst.d = s.amp.d; inst.s = s.amp.s; inst.r = s.amp.r;
    inst.glideMs = s.glideMs; inst.slideMs = s.slideMs; inst.bendRange = s.bendRange; inst.mpeRange = s.mpeRange;
    inst.voiceMode = s.voiceMode; inst.glideMode = s.glideMode; inst.slide = s.slide808; inst.mpe = s.mpe; inst.playOut = s.playOut;
}
float SoundStitchProcessor::voicePitchForTests() const
{
    const VoiceState* best = nullptr;
    for (auto& v : voices) if (v.on() && v.stage != 5 && (best == nullptr || v.age > best->age)) best = &v;
    return best == nullptr ? -1000.0f : best->pitch + globalBend + best->mpeBend;
}
double SoundStitchProcessor::voicePosForTests() const
{
    const VoiceState* best = nullptr;
    for (auto& v : voices) if (v.on() && v.stage != 5 && (best == nullptr || v.age > best->age)) best = &v;
    return best == nullptr ? -1.0 : best->pos;
}

void SoundStitchProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const double sr = getSampleRate() > 0 ? getSampleRate() : hostRate.load();
    const int n = buffer.getNumSamples();
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto bpm = pos->getBpm()) if (*bpm > 1.0 && std::abs (*bpm - hostBpm.load()) > 0.005) { hostBpm = *bpm; tempoMoved = true; }
    const bool playOut = inst.playOut.load(), exporting = isNonRealtime();
    const int mode = inst.voiceMode.load();
    const bool slide = inst.slide.load(), mpe = inst.mpe.load(), gated = gate.load();
    const float aS = (float) juce::jmax (1.0, inst.a.load() * 0.001 * sr), dS = (float) juce::jmax (1.0, inst.d.load() * 0.001 * sr);
    const float sus = juce::jlimit (0.0f, 1.0f, inst.s.load()), rS = (float) juce::jmax (1.0, inst.r.load() * 0.001 * sr);

    auto latest = [this]() -> std::shared_ptr<Rendered>
    {
        const juce::SpinLock::ScopedTryLockType tl (resultLock);
        return tl.isLocked() ? result : playing;
    };
    auto giveBack = [this] (VoiceState& v) { if (v.job >= 0) { jobs[(size_t) v.job].given = true; tails.wake.signal(); v.job = -1; } };
    // V12, PLAY OUT: the note stops over so many samples, its reverbs and delays go on
    auto letRing = [&] (VoiceState& v, float samples)
    {
        if (! playOut || v.preview || v.ringing || v.buf == nullptr || ! v.buf->rings()) return false;
        v.ringing = true; v.ringLevel = v.level; v.over = 0.0f; v.stage = 4; v.relStep = v.level / juce::jmax (1.0f, samples);
        const double speed = std::pow (2.0, (v.pitch - 60.0f + globalBend + v.mpeBend) / 12.0), at = v.pos / v.buf->sampleRate, len = samples / sr * speed;
        for (size_t i = 0; i < jobs.size(); ++i)
        {
            auto& j = jobs[i]; if (j.state.load() != 0) continue;
            j.from = v.buf; j.at = at; j.len = len; j.given = false; v.job = (int) i;
            if (exporting) { j.tail = tails.make (j.from, at, len); j.state = 2; } else { j.state = 1; tails.wake.signal(); }
            break;
        }
        return true;
    };
    auto fadeOut = [&] (VoiceState& v, float seconds)
    {
        if (! v.on()) return;
        if (v.ringing && v.stage != 5) { v.dryAtCut = v.ringLevel > 0.0f ? v.level / v.ringLevel : 0.0f; v.level = v.ringLevel; }
        v.stage = 5;
        v.relStep = v.level / (float) juce::jmax (1.0, seconds * sr);
    };
    auto release = [&] (VoiceState& v)
    {
        if (! v.on() || v.stage >= 4) return;
        if (letRing (v, rS)) return;
        v.stage = 4;
        v.relStep = v.level / rS;
    };
    auto setGlide = [&] (VoiceState& v, float target, float ms)
    {
        v.target = target;
        if (ms <= 0.0f) { v.pitch = target; v.glideStep = 0.0f; return; }
        v.glideStep = std::abs (target - v.pitch) / (float) juce::jmax (1.0, ms * 0.001 * sr);
    };
    // the voice a new note uses: a free one, else the oldest
    auto freeVoice = [&]() -> VoiceState&
    {
        for (auto& v : voices) if (! v.on()) return v;
        VoiceState* oldest = nullptr;
        for (auto& v : voices) if (v.stage >= 4 && (oldest == nullptr || v.age < oldest->age)) oldest = &v;   // (first the ones already let go)
        if (oldest != nullptr) return *oldest;
        oldest = &voices[0];
        for (auto& v : voices) if (v.age < oldest->age) oldest = &v;
        return *oldest;
    };
    auto newestSounding = [&]() -> VoiceState*
    {
        VoiceState* best = nullptr;
        for (auto& v : voices) if (v.on() && v.stage < 4 && ! v.preview && (best == nullptr || v.age > best->age)) best = &v;
        return best;
    };
    auto startVoice = [&] (int note, float velocity, int channel, bool preview, bool overlaps = false) -> VoiceState*
    {
        auto r = latest();
        if (r == nullptr || r->audio.getNumSamples() == 0) return nullptr;
        auto& v = freeVoice();
        if (v.on())   // stealing: a copy fades out in another slot if there is one
        {
            for (auto& f : voices) if (! f.on()) { f = v; v.job = -1; fadeOut (f, 0.004); break; }
            giveBack (v);
        }
        v = VoiceState();
        v.buf = r; playing = r;
        v.note = note; v.channel = channel; v.vel = velocity; v.preview = preview;
        v.pitch = v.target = (float) note;
        // glide: from the last note played (always, or only where the notes overlap)
        const float gms = inst.glideMs.load();
        if (! preview && gms > 0.0f && (inst.glideMode.load() == 0 || overlaps) && lastPitch >= 0.0f) { v.pitch = lastPitch; setGlide (v, (float) note, gms); }
        v.stage = 1; v.level = 0.0f;
        ++notesPlayed;
        v.age = ++voiceClock;
        return &v;
    };
    auto pushHeld = [&] (int note) { for (int i = 0; i < heldCount; ++i) if (held[(size_t) i] == note) return; if (heldCount < (int) held.size()) held[(size_t) heldCount++] = note; };
    auto popHeld = [&] (int note) { for (int i = 0; i < heldCount; ++i) if (held[(size_t) i] == note) { for (int j = i; j < heldCount - 1; ++j) held[(size_t) j] = held[(size_t) j + 1]; --heldCount; return; } };

    auto noteOn = [&] (int note, float velocity, int channel)
    {
        const bool overlapping = heldCount > 0;
        auto* cur = newestSounding();
        pushHeld (note);
        heldNote = note;
        const bool legatoNow = overlapping && cur != nullptr && (mode == 2 || slide);
        if (legatoNow)
        {
            // LEGATO / 808 slide: the sound keeps going, only its pitch moves to the new note
            cur->note = note; cur->channel = channel;
            const float ms = slide ? (inst.glideMs.load() > 0.0f ? inst.glideMs.load() : inst.slideMs.load()) : inst.glideMs.load();
            setGlide (*cur, (float) note, ms);
            cur->age = ++voiceClock;
        }
        else
        {
            if (mode != 0) for (auto& v : voices) if (v.on() && ! v.preview && v.stage != 5 && ! v.ringing && ! letRing (v, 0.004f * (float) sr)) fadeOut (v, 0.004);   // MONO: one note at a time (what rings may ring on)
            startVoice (note, velocity, channel, false, overlapping);
        }
        lastPitch = (float) note;
    };
    auto noteOff = [&] (int note, int channel)
    {
        popHeld (note);
        if (mode != 0)
        {
            auto* cur = newestSounding();
            if (cur == nullptr || cur->note != note) return;
            if (heldCount > 0)
            {
                // a key is still held: back to it (gliding, in LEGATO / with slides)
                const int back = held[(size_t) heldCount - 1];
                if (mode == 2 || slide) { setGlide (*cur, (float) back, slide ? (inst.glideMs.load() > 0.0f ? inst.glideMs.load() : inst.slideMs.load()) : inst.glideMs.load()); cur->note = back; }
                else { if (! letRing (*cur, 0.004f * (float) sr)) fadeOut (*cur, 0.004); startVoice (back, cur->vel, channel, false, true); }
                lastPitch = (float) back;
                return;
            }
            if (gated) release (*cur);
            return;
        }
        if (! gated) return;
        for (auto& v : voices) if (v.on() && ! v.preview && v.note == note && (! mpe || v.channel == channel)) release (v);
    };

    if (previewRequest.exchange (false))
    {
        for (auto& v : voices) if (v.on()) fadeOut (v, 0.004);
        startVoice (60, 0.9f, 1, true);
    }
    if (previewStop.exchange (false)) for (auto& v : voices) if (v.preview) fadeOut (v, 0.02);

    auto renderVoices = [&] (int from, int to)
    {
        const float gb = globalBend;
        for (auto& v : voices)
        {
            if (! v.on() || v.buf == nullptr) continue;
            const auto& a = v.buf->audio;
            const int len = a.getNumSamples();
            const juce::AudioBuffer<float>* real = nullptr;   // the tail as it really is, once it's made
            if (v.job >= 0 && jobs[(size_t) v.job].state.load() == 2) real = jobs[(size_t) v.job].tail.get();
            const double rate = v.buf->sampleRate / sr;
            const float gain = v.vel * (1.0f + 0.4f * v.pressure);
            for (int i = from; i < to; ++i)
            {
                if (v.pos > len - 1 || (v.ringing && v.over >= 1.0f && real != nullptr && v.pos > real->getNumSamples() - 1))
                {
                    if (v.preview && loop.load() && previewOn.load()) v.pos = 0;
                    else { v.stage = 0; break; }
                }
                // the envelope
                switch (v.stage)
                {
                    case 1: v.level += 1.0f / aS; if (v.level >= 1.0f) { v.level = 1.0f; v.stage = 2; } break;
                    case 2: v.level -= (1.0f - sus) / dS; if (v.level <= sus) { v.level = sus; v.stage = 3; } break;
                    case 3: v.level = sus; break;
                    default: v.level -= v.relStep; if (v.level <= 0.0f) { v.level = 0.0f; if (! v.ringing || v.stage == 5) v.stage = 0; } break;
                }
                if (v.stage == 0) break;
                if (v.preview && v.stage < 4) v.level = 1.0f;   // (Preview: the sound as it is)
                // the pitch: gliding to its note, plus the bends
                if (v.glideStep > 0.0f)
                {
                    if (std::abs (v.target - v.pitch) <= v.glideStep) { v.pitch = v.target; v.glideStep = 0.0f; }
                    else v.pitch += v.target > v.pitch ? v.glideStep : -v.glideStep;
                }
                const double speed = std::pow (2.0, (v.pitch - 60.0f + gb + v.mpeBend) / 12.0) * rate;
                const int i0 = (int) v.pos;
                const float frac = (float) (v.pos - i0);
                const float g = gain * v.level;
                if (v.ringing)
                {
                    if (real != nullptr && v.over < 1.0f) v.over = juce::jmin (1.0f, v.over + 1.0f / (0.012f * (float) sr));
                    const float fade = v.stage == 5 ? v.level : v.ringLevel, now = v.stage == 5 ? v.level * v.dryAtCut : v.level;   // (cut while it rings: all of it fades)
                    auto at = [&] (const juce::AudioBuffer<float>& b, int ch) { const int m = b.getNumSamples(), src = juce::jmin (ch, b.getNumChannels() - 1); if (i0 >= m) return 0.0f; const float s0 = b.getSample (src, i0), s1 = b.getSample (src, juce::jmin (m - 1, i0 + 1)); return s0 + (s1 - s0) * frac; };
                    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                    {
                        float o = 0.0f;
                        if (v.over < 1.0f) o += (1.0f - v.over) * (at (a, ch) * now + at (v.buf->ringing, ch) * (fade - now));
                        if (v.over > 0.0f && real != nullptr) o += v.over * at (*real, ch) * fade;
                        buffer.addSample (ch, i, o * gain);
                    }
                    v.pos += speed;
                    continue;
                }
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                {
                    const int src = juce::jmin (ch, a.getNumChannels() - 1);
                    const float s0 = a.getSample (src, i0), s1 = a.getSample (src, juce::jmin (len - 1, i0 + 1));
                    buffer.addSample (ch, i, (s0 + (s1 - s0) * frac) * g);
                }
                v.pos += speed;
            }
            if (! v.on()) giveBack (v);
        }
    };

    int cursor = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int at = juce::jlimit (0, n, meta.samplePosition);
        renderVoices (cursor, at);
        cursor = at;
        const int ch = msg.getChannel();
        if (msg.isNoteOn()) noteOn (msg.getNoteNumber(), msg.getFloatVelocity(), ch);
        else if (msg.isNoteOff()) noteOff (msg.getNoteNumber(), ch);
        else if (msg.isPitchWheel())
        {
            const float b = (float) (msg.getPitchWheelValue() - 8192) / 8192.0f;
            if (mpe && ch != 1) { for (auto& v : voices) if (v.on() && v.channel == ch) v.mpeBend = b * inst.mpeRange.load(); }   // MPE: that note only
            else globalBend = b * inst.bendRange.load();
        }
        else if (msg.isChannelPressure() && mpe && ch != 1)
        { for (auto& v : voices) if (v.on() && v.channel == ch) v.pressure = (float) msg.getChannelPressureValue() / 127.0f; }
        else if (msg.isAftertouch())
        { for (auto& v : voices) if (v.on() && v.note == msg.getNoteNumber()) v.pressure = (float) msg.getAfterTouchValue() / 127.0f; }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) { heldCount = 0; for (auto& v : voices) fadeOut (v, 0.005); }
    }
    renderVoices (cursor, n);
    loudness = juce::jmax (buffer.getMagnitude (0, n), loudness.load() * (float) std::exp (-12.0 * n / sr));
    tones.process (buffer, n, sr);
    const VoiceState* shown = nullptr;
    for (auto& v : voices) if (v.on() && v.stage != 5 && (shown == nullptr || v.age > shown->age)) shown = &v;
    playPos = shown != nullptr && shown->buf != nullptr ? shown->pos / shown->buf->sampleRate : -1.0;
    bool previewing = false;
    for (auto& v : voices) if (v.on() && v.preview) previewing = true;
    if (! previewing && previewOn.load() && ! loop.load()) previewOn = false;
}

// ---- State ------------------------------------------------------------------------------------------------------------------
juce::ValueTree SoundStitchProcessor::stateTree (bool withSounds, bool byName) const
{
    juce::ValueTree t ("SOUNDSTITCH");
    t.setProperty ("version", SS_VERSION, nullptr);
    t.appendChild (settings.toTree(), nullptr);
    if (withSounds)
    {
        for (int m = 0; m < 2; ++m)
        {
            juce::ValueTree ed (m == 0 ? "EDITS" : "EDITS_BLEND");
            for (const auto& e : combinedEdits[(size_t) m]) ed.appendChild (e.toTree(), nullptr);
            t.appendChild (ed, nullptr);
        }
        auto a = sounds[0].toTree (byName); a.setProperty ("slot", 0, nullptr); t.appendChild (a, nullptr);
        auto b = sounds[1].toTree (byName); b.setProperty ("slot", 1, nullptr); t.appendChild (b, nullptr);
        t.setProperty ("loop", loop.load(), nullptr);
        t.setProperty ("gate", gate.load(), nullptr);
        t.setProperty ("hq", hq.load(), nullptr);
        t.setProperty ("exportName", exportName, nullptr);
        t.setProperty ("exportBits", exportBits, nullptr);
        t.setProperty ("exportRate", exportRate, nullptr);
        t.setProperty ("preset", currentPreset, nullptr);
    }
    return t;
}
// A song from V17 or before: there the two were matched in volume after their effects. Now it is before them, and what that changes goes into the two volumes: it sounds the same, and an effect on one leaves the other alone
void SoundStitchProcessor::bringOver()
{
    RenderInputs in;
    {
        const juce::ScopedLock sl (modelLock); if (settings.matchDry) return;
        if (settings.mode == 1 || ! settings.autoMatch || (settings.chainA.effects.empty() && settings.chainB.effects.empty()) || ! sounds[0].loaded() || ! sounds[1].loaded()) { settings.matchDry = true; return; }
        in.a = sounds[0]; in.b = sounds[1]; in.s.fromTree (settings.toTree());
    }
    for (auto* c : { &in.s.chainA, &in.s.chainB, &in.s.chainC }) c->followTempo (hostBpm.load()); in.s.chainC.effects.clear();
    ss::RenderInfo was, now; const double sr = hostRate.load(); renderPass (in, sr, {}, &was); in.s.matchDry = true; renderPass (in, sr, {}, &now);
    const float hit = was.hitGainDb - now.hitGainDb, body = was.bodyGainDb - now.bodyGainDb; const juce::ScopedLock sl (modelLock); const float a = settings.volDbA + (settings.swapped ? body : hit), b = settings.volDbB + (settings.swapped ? hit : body);
    if (! std::isfinite (a) || ! std::isfinite (b) || juce::jmax (a, b) > 12.0f || juce::jmin (a, b) < -24.0f) return;   // (further than the faders go: it stays as it was)
    settings.volDbA = a; settings.volDbB = b; settings.matchDry = true;
}
void SoundStitchProcessor::applyStateTree (const juce::ValueTree& t, bool withSounds)
{
    if (! t.hasType ("SOUNDSTITCH")) return;
    if (! withSounds) checkpoint (true);   // loading a preset can be undone
    {
        const juce::ScopedLock sl (modelLock);
        settings.fromTree (t.getChildWithName ("SETTINGS"));
        settings.swapped = settings.blendSwapped = settings.turned();   // (songs from before had two orders: the one that is heard stays)
        pushInstrument();
        if (withSounds)
        {
            for (int m = 0; m < 2; ++m)
            {
                combinedEdits[(size_t) m].clear();
                for (const auto& e : t.getChildWithName (m == 0 ? "EDITS" : "EDITS_BLEND")) combinedEdits[(size_t) m].push_back (ss::Edit::fromTree (e));
            }
            ++soundVersion[0]; ++soundVersion[1];
            for (const auto& c : t)
                if (c.hasType ("SOUND"))
                    sounds[(size_t) juce::jlimit (0, 1, (int) c.getProperty ("slot", 0))].fromTree (c);
            loop = (bool) t.getProperty ("loop", false);
            gate = (bool) t.getProperty ("gate", true);
            hq = (bool) t.getProperty ("hq", false);
            exportName = t.getProperty ("exportName", exportName).toString();
            exportBits = t.getProperty ("exportBits", 24);   // (songs from before kept these)
            exportRate = t.getProperty ("exportRate", 44100.0);
            currentPreset = t.getProperty ("preset").toString();
        }
    }
    if (withSounds) bringOver();
    settingsChanged();
}
void SoundStitchProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = stateTree (true).createXml()) copyXmlToBinary (*xml, dest);
}
void SoundStitchProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size)) applyStateTree (juce::ValueTree::fromXml (*xml), true);
}

juce::File& SoundStitchProcessor::presetFolderForTests() { static juce::File f; return f; }
juce::File SoundStitchProcessor::presetFolder()
{
    if (presetFolderForTests() != juce::File()) return presetFolderForTests();
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Sound Stitch/Presets");
}
juce::File SoundStitchProcessor::exportFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Sound Stitch/Exports");
}
bool SoundStitchProcessor::savePreset (const juce::String& name, const juce::File& in, bool withFiles)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    const auto dir = in == juce::File() ? presetFolder() : in; dir.createDirectory(); const auto file = dir.getChildFile (clean + ".sspreset");
    juce::ValueTree t ("SOUNDSTITCH"), only ("SETTINGS"); t.setProperty ("version", SS_VERSION, nullptr); t.setProperty ("effectsOnly", 1, nullptr);
    only.appendChild (settings.chainA.toTree ("CHAIN_A"), nullptr); only.appendChild (settings.chainB.toTree ("CHAIN_B"), nullptr); only.appendChild (settings.chainC.toTree ("CHAIN_C"), nullptr); t.appendChild (only, nullptr);
    if (withFiles) { t = stateTree (true, true); t.setProperty ("withFiles", 1, nullptr); for (auto* n : { "loop", "gate", "hq", "exportName", "exportBits", "exportRate", "preset" }) t.removeProperty (n, nullptr); for (auto c : t) if (c.hasType ("SOUND")) c.removeProperty ("path", nullptr); }   // (what belongs to this window and not to the sound stays out)
    auto xml = t.createXml();
    if (xml == nullptr || ! xml->writeTo (file)) return false;
    currentPreset = clean; currentPresetFile = file; presetFiles = withFiles;
    sendChangeMessage();
    return true;
}
bool SoundStitchProcessor::loadPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    const auto t = juce::ValueTree::fromXml (*xml); if (! t.hasType ("SOUNDSTITCH")) return false;
    if (t.hasProperty ("withFiles"))   // V18: with its sounds: everything is as it was when it was saved, and Undo brings back what was there before
    {
        checkpoint (true); const bool whole = wholeSemitones(); std::array<ss::Sound, 2> in; for (const auto& c : t) if (c.hasType ("SOUND")) in[(size_t) juce::jlimit (0, 1, (int) c.getProperty ("slot", 0))].fromTree (c);
        {
            const juce::ScopedLock sl (modelLock); settings.fromTree (t.getChildWithName ("SETTINGS")); settings.swapped = settings.blendSwapped = settings.turned(); pushInstrument();
            for (int m = 0; m < 2; ++m) { combinedEdits[(size_t) m].clear(); for (const auto& e : t.getChildWithName (m == 0 ? "EDITS" : "EDITS_BLEND")) combinedEdits[(size_t) m].push_back (ss::Edit::fromTree (e)); }
            for (size_t i = 0; i < 2; ++i) { sounds[i] = std::move (in[i]); ++soundVersion[i]; } for (auto* c : { &settings.chainA, &settings.chainB, &settings.chainC }) c->followTempo (getBpm()); settings.wholeSemis = whole;
        }
        currentPreset = f.getFileNameWithoutExtension(); currentPresetFile = f; presetFiles = true; settingsChanged(); return true;
    }
    ss::Settings from; from.fromTree (t.getChildWithName ("SETTINGS")); checkpoint (true);   // (a preset from before V13 holds more: only its effects are taken)
    { const juce::ScopedLock sl (modelLock); settings.chainA = from.chainA; settings.chainB = from.chainB; settings.chainC = from.chainC; }
    currentPreset = f.getFileNameWithoutExtension(); currentPresetFile = f; presetFiles = false; settingsChanged();
    return true;
}
bool SoundStitchProcessor::loadFactory (int i)
{
    if (! juce::isPositiveAndBelow (i, (int) ss::presets::all().size())) return false; checkpoint (true);
    { const juce::ScopedLock sl (modelLock); ss::presets::load (i, settings); settings.chainA.followTempo (getBpm()); settings.chainB.followTempo (getBpm()); settings.chainC.followTempo (getBpm()); }
    currentPreset = ss::presets::all()[(size_t) i].name; currentPresetFile = juce::File(); presetFiles = false; settingsChanged(); return true;
}
void SoundStitchProcessor::initPreset()
{
    checkpoint (true); { const juce::ScopedLock sl (modelLock); for (auto* c : { &settings.chainA, &settings.chainB, &settings.chainC }) c->effects.clear(); } currentPreset = {}; currentPresetFile = juce::File(); presetFiles = false; settingsChanged();
}
// ---- V19: MUTATE ----
juce::int64 SoundStitchProcessor::stamp (const Snapshot& s) const   // the effects and the two sounds: what a mutation changes. (Another key, another page, a cut that moves: it is still the same preset)
{
    juce::String t; for (auto* n : { "CHAIN_A", "CHAIN_B", "CHAIN_C" }) { auto c = s.settings.getChildWithName (n).createCopy(); std::function<void (juce::ValueTree)> bare = [&] (juce::ValueTree x) { x.removeProperty ("selected", nullptr); for (auto y : x) bare (y); }; bare (c); t << c.toXmlString(); }
    for (const auto& q : s.sounds) if (q != nullptr && q->loaded()) { double sum = 0; for (int i = 0; i < q->audio.getNumSamples(); i += 61) sum += q->audio.getSample (0, i) * (1 + i % 977); t << q->name << q->audio.getNumSamples() << "/" << sum; } return t.hashCode64();
}
#if JUCE_MAC
static const char* const ownListPlace = "Application Support/Sound Stitch/My sounds.txt";
#else
static const char* const ownListPlace = "Sound Stitch/My sounds.txt";
#endif
juce::File& SoundStitchProcessor::ownListForTests() { static juce::File f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile (ownListPlace); return f; }
void SoundStitchProcessor::rememberOwn (const juce::File& f) const
{
    const auto list = ownListForTests(); auto a = juce::StringArray::fromLines (list.loadFileAsString()); a.removeEmptyStrings(); const auto p = f.getFullPathName(); if (! a.isEmpty() && a[0] == p) return; a.removeString (p); a.insert (0, p); if (a.size() > 400) a.removeRange (400, a.size() - 400); list.getParentDirectory().createDirectory(); list.replaceWithText (a.joinIntoString ("\n"));
}
ss::Sound SoundStitchProcessor::anotherSound (ss::soundset::Kind kind, bool own, juce::Random& r, const juce::String& notThis, const juce::StringArray& heard)
{
    using namespace ss::soundset; const auto known = [&] (const juce::String& n) { return n == notThis || heard.contains (n); };
    if (own && r.nextInt (3) > 0)   // the user's own: what was loaded here before, and what lies beside it
    {
        juce::StringArray all_; std::set<juce::String> dirs; for (const auto& l : juce::StringArray::fromLines (ownListForTests().loadFileAsString())) { const auto t = l.trim(); if (t.isEmpty()) continue; all_.addIfNotAlreadyThere (t); const auto d = juce::File (t).getParentDirectory(); if (dirs.size() < 8 && dirs.insert (d.getFullPathName()).second) { int n = 0; for (const auto& e : juce::RangedDirectoryIterator (d, false, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg")) { if (++n > 1500) break; all_.add (e.getFile().getFullPathName()); } } } all_.removeDuplicates (false);
        for (int i = all_.size(); --i > 0;) all_.getReference (i).swapWith (all_.getReference (r.nextInt (i + 1))); int tries = 0;
        for (int sure = 1; sure >= 0; --sure) for (const auto& p : all_) { if (tries >= 10) break; const juce::File f (p); bool says = false; const auto k = kindOfName (f.getFileName(), says); if (says != (sure == 1) || (says && k != kind) || known (f.getFileName()) || ! f.existsAsFile() || f.getSize() > 12000000) continue; ++tries; ss::Sound s; juce::String e; if (ss::loadSound (f, s, e) && kindOf (s) == kind) return s; }
    }
    std::vector<int> fresh, any; for (int i = 0; i < (int) all().size(); ++i) if (all()[(size_t) i].kind == kind && all()[(size_t) i].name != notThis) { any.push_back (i); if (! known (all()[(size_t) i].name)) fresh.push_back (i); } const auto& v = fresh.empty() ? any : fresh; return v.empty() ? ss::Sound() : make (v[(size_t) r.nextInt ((int) v.size())]);
}
juce::String SoundStitchProcessor::mutationDay (juce::Time t) { return t.formatted ("%m-%d-%y") + " Mutations"; }
juce::String SoundStitchProcessor::mutateOriginal()
{
    if (! from.has_value()) return {}; const int v = version.load(); if (fromNow.first != v) { const auto s = stamp (snapshot()); fromNow = { v, s != from->stamp && from->made.count (s) > 0 ? from->name : juce::String() }; } return fromNow.second;
}
SoundStitchProcessor::Mutated SoundStitchProcessor::mutate (const ss::mutation::Choice& c, juce::int64 seed) { auto j = beginMutation (c, seed); makeMutation (*j); return endMutation (*j); }
// The same without holding up the window: made on a thread of its own, put in when it is ready. A click while one is being made counts after it
void SoundStitchProcessor::mutateLater (const ss::mutation::Choice& c, std::function<void (const Mutated&)> done)
{
    if (mutating) { waiting = std::make_unique<std::pair<ss::mutation::Choice, std::function<void (const Mutated&)>>> (c, std::move (done)); return; } mutating = true; std::shared_ptr<Mutation> j = beginMutation (c, 0); juce::WeakReference<SoundStitchProcessor> me (this); if (mutateWork.valid()) mutateWork.wait();
    mutateWork = std::async (std::launch::async, [j, me, done]
    {
        makeMutation (*j); juce::MessageManager::callAsync ([j, me, done]
        {
            if (me == nullptr) return; me->mutating = false; Mutated r; const bool still = me->stamp (me->snapshot()) == j->here; if (still) { r = me->endMutation (*j); if (done) done (r); }   // (something else was opened or changed meanwhile: then that counts)
            if (me != nullptr && me->waiting != nullptr) { const auto next = std::move (me->waiting); me->mutateLater (next->first, next->second); }
        });
    });
}
std::unique_ptr<SoundStitchProcessor::Mutation> SoundStitchProcessor::beginMutation (const ss::mutation::Choice& c, juce::int64 seed)
{
    const auto now = snapshot(); auto j = std::make_unique<Mutation>(); j->c = c; j->here = stamp (now); j->s.fromTree (now.settings); auto& s = j->s;
    if (! from.has_value() || (j->here != from->stamp && from->made.count (j->here) == 0)) { From f; f.chains = { s.chainA, s.chainB, s.chainC }; f.sounds = now.sounds; f.name = currentPreset.isNotEmpty() ? currentPreset : juce::String ("Init"); f.file = currentPresetFile; f.files = presetFiles; f.stamp = j->here; if (from.has_value()) f.heard = from->heard; from = std::move (f); }
    j->chains = from->chains; j->sounds = from->sounds; j->heard = from->heard; j->now = j->next = now.sounds; j->bpm = getBpm(); j->seed = seed != 0 ? (juce::int64) ((juce::uint64) seed * 6364136223846793005ull + 1442695040888963407ull) : juce::Random::getSystemRandom().nextInt64(); return j;
}
void SoundStitchProcessor::makeMutation (Mutation& j)
{
    const auto& c = j.c; auto& s = j.s; auto& out = j.out; juce::Random r (j.seed); r.nextInt(); for (int i = 0; i < 2; ++i)
    {
        if (! c.brings (i)) continue; const auto& was = j.sounds[(size_t) i]; const bool full = was != nullptr && was->loaded(); j.next[(size_t) i] = was; if (full && was->set.isEmpty() && ! c.own) { out.own[(size_t) i] = true; continue; }   // (one's own files are never replaced unless the switch is on)
        const auto kind = full ? ss::soundset::kindOf (*was) : (i == 0) != s.swapped ? ss::soundset::kick : ss::soundset::low; auto next = anotherSound (kind, c.own, r, j.now[(size_t) i] != nullptr ? j.now[(size_t) i]->name : juce::String(), j.heard); if (! next.loaded()) continue;   // (a one-shot: there are none in the set yet)
        if (full && ! s.keyAuto && ! s.percussive && was->analysis.pitchHz > 0 && next.analysis.pitchHz > 0) { double st = 12.0 * std::log2 (was->analysis.pitchHz / next.analysis.pitchHz); st -= 12.0 * std::round (st / 12.0); if (std::abs (st) > 0.02) { next.audio = ss::resampleBuffer (next.audio, next.sampleRate * std::pow (2.0, st / 12.0), next.sampleRate); next.analysis = ss::analyse (next.audio, next.sampleRate); next.inC = false; } }   // ("As loaded": nothing is tuned there, so it comes at the note of the one before)
        if (full && s.keyAuto && ! s.percussive && s.octave == 0 && was->analysis.pitchHz > 0 && next.analysis.pitchHz > 0)   // tuned to the octave nearest to its own note: the new one comes to the same as the one before (the 808 of a song does not jump up or down)
        {
            const auto lands = [&] (const ss::Sound& x) { return ss::keyTarget (69.0 + 12.0 * std::log2 (x.analysis.pitchHz / 440.0), s, x.inC); }; if (const double by = lands (*was) - (69.0 + 12.0 * std::log2 (next.analysis.pitchHz / 440.0)); std::abs (lands (*was) - lands (next)) > 6.0 && std::abs (by) < 25.0) {   // (right onto its note, not only an octave: half way between two it would fall to the other side again)
                next.audio = ss::resampleBuffer (next.audio, next.sampleRate * std::pow (2.0, by / 12.0), next.sampleRate); next.analysis = ss::analyse (next.audio, next.sampleRate); next.inC = false; }
        }
        j.heard.add (next.name); while (j.heard.size() > 24) j.heard.remove (0); j.next[(size_t) i] = std::make_shared<const ss::Sound> (std::move (next)); out.brought[(size_t) i] = true;
    }
    const bool some = c.knobs || c.modes; if (! some) return;
    // What goes into the effects, to hear what a version does: the first half second of each sound
    const double sr = 44100.0; const int len = 22050; using Buffer = juce::AudioBuffer<float>; const auto start = [&] (const std::shared_ptr<const ss::Sound>& x, int i) { const auto q = x != nullptr && x->loaded() ? *x : ss::soundset::make (i == 0 ? 0 : 20); const auto a = ss::resampleBuffer (q.audio, q.sampleRate, sr); const int at = juce::jlimit (0, juce::jmax (0, a.getNumSamples() - 1), (int) (q.analysis.onset * sr / q.sampleRate)), n = juce::jmin (len, a.getNumSamples() - at); Buffer b (2, len); b.clear(); for (int ch = 0; ch < 2; ++ch) b.copyFrom (ch, 0, a, juce::jmin (ch, a.getNumChannels() - 1), at, n); return b; };
    const std::array<Buffer, 2> probe { start (j.next[0], 0), start (j.next[1], 1) }; const auto mixed = [&] (const std::array<Buffer, 2>& in, const ss::Chain& a, const ss::Chain& b) { Buffer m (2, len); m.clear(); for (int i = 0; i < 2; ++i) { auto x = in[(size_t) i]; (i == 0 ? a : b).process (x, sr); for (int ch = 0; ch < 2; ++ch) m.addFrom (ch, 0, x, ch, 0, len, 0.6f); } return m; }; const auto both = mixed (probe, j.chains[0], j.chains[1]); const auto loud = [&] (Buffer b, const ss::Chain& c2) { c2.process (b, sr); return ss::loudness (b, sr); }; const double was = loud (out.brought[0] || out.brought[1] ? mixed ({ start (j.sounds[0], 0), start (j.sounds[1], 1) }, j.chains[0], j.chains[1]) : both, j.chains[2]);
    const std::array<ss::Chain, 3> locked { s.chainA, s.chainB, s.chainC }; std::array<ss::Chain, 3> best; double nearest = 1.0e9; const double began = juce::Time::getMillisecondCounterHiRes(); for (int go = 0; go < 4; ++go)   // all of it together must not jump in volume either: then another one, going less far
    {
        std::array<ss::Chain, 3> list { locked }; std::array<ss::mutation::Result, 3> what; const std::array<juce::int64, 3> seeds { r.nextInt64(), r.nextInt64(), r.nextInt64() }; auto how = c; how.amount *= go < 2 ? 1.0f : 0.5f; const auto one = [&] (int i) { if (! c.on[(size_t) i]) return; list[(size_t) i] = j.chains[(size_t) i]; list[(size_t) i].followTempo (j.bpm); juce::Random q (seeds[(size_t) i]); what[(size_t) i] = ss::mutation::mutate (list[(size_t) i], i, how, q, j.bpm, i < 2 ? probe[(size_t) i] : both, sr); };
        { auto a = std::async (std::launch::async, [&] { one (0); }), b = std::async (std::launch::async, [&] { one (1); }); one (2); a.get(); b.get(); } const double off = std::abs (loud (mixed (probe, list[0], list[1]), list[2]) - was); if (go > 0 && off >= nearest) { if (juce::Time::getMillisecondCounterHiRes() - began > 900.0) break; continue; }
        nearest = off; best = list; out.touched.clear(); for (const auto& w : what) out.touched.insert (out.touched.end(), w.touched.begin(), w.touched.end()); if (off < 3.5 || was < -60.0 || juce::Time::getMillisecondCounterHiRes() - began > 900.0) break;
    }
    s.chainA = best[0]; s.chainB = best[1]; s.chainC = best[2];
}
SoundStitchProcessor::Mutated SoundStitchProcessor::endMutation (Mutation& j)
{
    auto& out = j.out; const auto& c = j.c; const auto now = snapshot(); out.original = from->name; out.any = ! out.touched.empty() || out.brought[0] || out.brought[1]; if (! out.any) return out; from->heard = j.heard; checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock); if (c.knobs || c.modes) { if (c.on[0]) settings.chainA = j.s.chainA; if (c.on[1]) settings.chainB = j.s.chainB; if (c.on[2]) settings.chainC = j.s.chainC; }
        for (size_t i = 0; i < 2; ++i) if (j.next[i] != nullptr && j.next[i] != now.sounds[i]) { sounds[i] = *j.next[i]; ++soundVersion[i]; }
    }
    const auto base = from->name.contains (" [Mutated ") ? from->name.upToLastOccurrenceOf (" [Mutated ", false, false) : from->name; int number = 0; for (const auto& e : juce::RangedDirectoryIterator (mutationFolder(), true, "*.sspreset")) { const auto n = e.getFile().getFileNameWithoutExtension(); if (n.startsWith (juce::File::createLegalFileName (base) + " [Mutated ")) number = juce::jmax (number, n.fromLastOccurrenceOf (" [Mutated ", false, false).getIntValue()); }
    const auto day = mutationDay (juce::Time::getCurrentTime()); const bool files = from->files || out.brought[0] || out.brought[1] || j.next[0] != from->sounds[0] || j.next[1] != from->sounds[1]; out.name = base + " [Mutated " + juce::String (number + 1) + "]"; out.where = day; out.saved = savePreset (out.name, mutationFolder().getChildFile (day), files); if (! out.saved) { currentPreset = out.name; currentPresetFile = juce::File(); presetFiles = files; }
    from->made.insert (stamp (snapshot())); settingsChanged(); return out;
}
bool SoundStitchProcessor::mutateBack()
{
    if (mutateOriginal().isEmpty()) return false; checkpoint (true); { const juce::ScopedLock sl (modelLock); settings.chainA = from->chains[0]; settings.chainB = from->chains[1]; settings.chainC = from->chains[2]; for (auto* c : { &settings.chainA, &settings.chainB, &settings.chainC }) c->followTempo (getBpm()); for (size_t i = 0; i < 2; ++i) if (from->sounds[i] != nullptr) { sounds[i] = *from->sounds[i]; ++soundVersion[i]; } }
    currentPreset = from->name == "Init" && from->file == juce::File() && ss::presets::find ("Init") < 0 ? juce::String() : from->name; currentPresetFile = from->file; presetFiles = from->files; settingsChanged(); return true;
}
void SoundStitchProcessor::resetAll()
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        settings = ss::Settings(); settings.wholeSemis = wholeSemitones();
    }
    currentPreset = {}; currentPresetFile = juce::File(); presetFiles = false;
    settingsChanged();
}

#if ! SS_ENGINE_ONLY
juce::AudioProcessorEditor* SoundStitchProcessor::createEditor() { return new SoundStitchEditor (*this); }
#else
juce::AudioProcessorEditor* SoundStitchProcessor::createEditor() { return nullptr; }
#endif

#if ! SS_TESTS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SoundStitchProcessor(); }
#endif
