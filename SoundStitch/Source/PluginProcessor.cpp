#include "PluginProcessor.h"
#if ! SS_ENGINE_ONLY
 #include "PluginEditor.h"
#endif


SoundStitchProcessor::SoundStitchProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread ("Sound Stitch render")
{
    startThread (juce::Thread::Priority::normal);
}

SoundStitchProcessor::~SoundStitchProcessor()
{
    signalThreadShouldExit();
    wake.signal();
    stopThread (4000);
}

// ---- Model ------------------------------------------------------------------------------------------------------------
bool SoundStitchProcessor::loadSound (int index, const juce::File& file, juce::String& error)
{
    ss::Sound s;
    if (! ss::loadSound (file, s, error)) return false;
    checkpoint (true);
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
void SoundStitchProcessor::swapSounds()
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        settings.swapped = ! settings.swapped;
    }
    settingsChanged();
}
void SoundStitchProcessor::swapBlend()
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        settings.blendSwapped = ! settings.blendSwapped;
    }
    settingsChanged();
}
void SoundStitchProcessor::settingsChanged()
{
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
    s.edits = combinedEdits;
    return s;
}
void SoundStitchProcessor::restore (const Snapshot& s)
{
    {
        const juce::ScopedLock sl (modelLock);
        settings.fromTree (s.settings);
        for (size_t i = 0; i < 2; ++i)
        {
            if (s.sounds[i] != nullptr) sounds[i] = *s.sounds[i];
            ++soundVersion[i];
            soundCache[i] = s.sounds[i];
            cachedVersion[i] = soundVersion[i];
        }
        combinedEdits = s.edits;
    }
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
std::shared_ptr<SoundStitchProcessor::Rendered> SoundStitchProcessor::doRender (double sampleRate)
{
    ss::Sound a, b;
    ss::Settings s;
    std::vector<ss::Edit> edits;
    int v;
    {
        const juce::ScopedLock sl (modelLock);
        a = sounds[0]; b = sounds[1];
        s.fromTree (settings.toTree());
        edits = combinedEdits[(size_t) juce::jlimit (0, 1, settings.mode)];
        v = version.load();
    }
    auto r = std::make_shared<Rendered>();
    r->version = v;
    r->sampleRate = sampleRate;
    if (hq.load())
    {
        // render at twice the rate (cleaner distortion), then back down
        ss::RenderInfo info;
        auto big = ss::render (a, b, s, sampleRate * 2.0, &info);
        const int n = big.getNumSamples() / 2;
        r->audio.setSize (2, juce::jmax (1, n));
        r->audio.clear();
        for (int ch = 0; ch < 2 && big.getNumSamples() > 0; ++ch)
        {
            juce::WindowedSincInterpolator interp;
            std::vector<float> src ((size_t) big.getNumSamples() + 256, 0.0f);
            std::copy (big.getReadPointer (ch), big.getReadPointer (ch) + big.getNumSamples(), src.begin());
            interp.process (2.0, src.data(), r->audio.getWritePointer (ch), n, (int) src.size(), 0);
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
        r->info = info;
    }
    else
        r->audio = ss::render (a, b, s, sampleRate, &r->info);
    // the edits made on the combined sound, on top of the stitch
    for (const auto& e : edits) ss::applyEdit (r->audio, sampleRate, e);
    if (! edits.empty()) r->info.lengthS = r->audio.getNumSamples() / sampleRate;
    // the last stage: what plays, previews, drags and saves all come from here, so they are the same sound
    ss::applyLevel (r->audio, s.level, r->info);
    // the blend's parts give the waveform while Mix or the ADSR turns: matched to the peak of what really came out
    if (r->info.blendParts != nullptr)
    {
        auto& p = *r->info.blendParts;
        if (! edits.empty() || (int) p.a.size() != r->audio.getNumSamples()) r->info.blendParts = nullptr;
        else
        {
            std::vector<float> mono, w;
            p.scale = 1.0f;
            ss::blendPreview (p, s, mono, w);
            float pk = 0.0f, real = 0.0f;
            for (auto v : mono) pk = juce::jmax (pk, std::abs (v));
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

void SoundStitchProcessor::run()
{
    int done = -1;
    while (! threadShouldExit())
    {
        wake.wait (200);
        if (threadShouldExit()) break;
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
juce::AudioBuffer<float> SoundStitchProcessor::renderForExport (double sampleRate)
{
    return doRender (sampleRate)->audio;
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

void SoundStitchProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const double sr = getSampleRate() > 0 ? getSampleRate() : hostRate.load();
    const int n = buffer.getNumSamples();

    auto latest = [this]() -> std::shared_ptr<Rendered>
    {
        const juce::SpinLock::ScopedTryLockType tl (resultLock);
        return tl.isLocked() ? result : playing;
    };
    auto startNote = [&] (int note, float velocity)
    {
        auto r = latest();
        if (r == nullptr || r->audio.getNumSamples() == 0) return;
        // the sounding voice fades out over 4 ms
        if (voices[0].on)
        {
            voices[1] = voices[0];
            voices[1].target = 0.0f;
            voices[1].step = -1.0f / (float) (0.004 * sr);
        }
        auto& v = voices[0];
        v.buf = r;
        playing = r;
        v.pos = 0;
        v.speed = std::pow (2.0, (note - 60) / 12.0) * r->sampleRate / sr;
        v.gain = velocity;
        v.env = 1.0f;
        v.step = 0.0f;
        v.on = true;
        heldNote = note;
    };
    auto releaseVoice = [&] (float seconds)
    {
        if (voices[0].on) voices[0].step = -1.0f / (float) juce::jmax (1.0, seconds * sr);
    };

    if (previewRequest.exchange (false)) startNote (60, 0.9f);
    if (previewStop.exchange (false)) releaseVoice (0.02);

    auto renderVoices = [&] (int from, int to)
    {
        for (auto& v : voices)
        {
            if (! v.on || v.buf == nullptr) continue;
            const auto& a = v.buf->audio;
            const int len = a.getNumSamples();
            for (int i = from; i < to; ++i)
            {
                if (v.pos > len - 1)
                {
                    if (&v == &voices[0] && loop.load() && previewOn.load()) v.pos = 0;
                    else { v.on = false; break; }
                }
                const int i0 = (int) v.pos;
                const float frac = (float) (v.pos - i0);
                v.env += v.step;
                if (v.env <= 0.0f) { v.on = false; break; }
                const float g = v.gain * juce::jmin (1.0f, v.env);
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                {
                    const int src = juce::jmin (ch, a.getNumChannels() - 1);
                    const float s0 = a.getSample (src, i0), s1 = a.getSample (src, juce::jmin (len - 1, i0 + 1));
                    buffer.addSample (ch, i, (s0 + (s1 - s0) * frac) * g);
                }
                v.pos += v.speed;
            }
        }
    };

    int cursor = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int at = juce::jlimit (0, n, meta.samplePosition);
        renderVoices (cursor, at);
        cursor = at;
        if (msg.isNoteOn()) startNote (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff() && msg.getNoteNumber() == heldNote && gate.load()) releaseVoice (0.03);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) releaseVoice (0.005);
    }
    renderVoices (cursor, n);
    playPos = voices[0].on && voices[0].buf != nullptr ? voices[0].pos / voices[0].buf->sampleRate : -1.0;
    if (! voices[0].on && previewOn.load() && ! loop.load()) previewOn = false;
}

// ---- State ------------------------------------------------------------------------------------------------------------------
juce::ValueTree SoundStitchProcessor::stateTree (bool withSounds) const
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
        auto a = sounds[0].toTree(); a.setProperty ("slot", 0, nullptr); t.appendChild (a, nullptr);
        auto b = sounds[1].toTree(); b.setProperty ("slot", 1, nullptr); t.appendChild (b, nullptr);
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
void SoundStitchProcessor::applyStateTree (const juce::ValueTree& t, bool withSounds)
{
    if (! t.hasType ("SOUNDSTITCH")) return;
    if (! withSounds) checkpoint (true);   // loading a preset can be undone
    {
        const juce::ScopedLock sl (modelLock);
        settings.fromTree (t.getChildWithName ("SETTINGS"));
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
            exportBits = t.getProperty ("exportBits", 24);
            exportRate = t.getProperty ("exportRate", 44100.0);
            currentPreset = t.getProperty ("preset").toString();
        }
    }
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

juce::File SoundStitchProcessor::presetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Sound Stitch/Presets");
}
juce::File SoundStitchProcessor::exportFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Sound Stitch/Exports");
}
bool SoundStitchProcessor::savePreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    presetFolder().createDirectory();
    auto xml = stateTree (false).createXml();
    if (xml == nullptr || ! xml->writeTo (presetFolder().getChildFile (clean + ".sspreset"))) return false;
    currentPreset = clean;
    sendChangeMessage();
    return true;
}
bool SoundStitchProcessor::loadPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    applyStateTree (juce::ValueTree::fromXml (*xml), false);
    currentPreset = f.getFileNameWithoutExtension();
    return true;
}
void SoundStitchProcessor::initPreset()
{
    checkpoint (true);
    {
        const juce::ScopedLock sl (modelLock);
        settings = ss::Settings();
    }
    currentPreset = {};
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
