#include "Settings.h"
#include "PresetTree.h"

TriadSettings::TriadSettings() { reload(); }

juce::PropertiesFile::Options TriadSettings::options() const
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Triad";
    o.filenameSuffix = ".settings";
    o.folderName = "Triad";
    o.osxLibrarySubFolder = "Application Support";
    o.storageFormat = juce::PropertiesFile::storeAsXML;
    o.millisecondsBeforeSaving = 0;
    return o;
}
void TriadSettings::reload() const
{
    // Another Triad (in this or another DAW) may have changed the file: pick up its changes.
    const auto path = options().getDefaultFile();
    const auto modified = path.getLastModificationTime();
    if (file != nullptr && modified == loadedModification) return;
    file = std::make_unique<juce::PropertiesFile> (options());
    loadedModification = modified;
}

TriadSettings::Sort TriadSettings::getSort() const
{
    reload();
    const auto s = file->getValue ("sortBy", "favourites");
    return s == "az" ? Sort::alphabetical : s == "company" ? Sort::company : s == "type" ? Sort::type : Sort::favourites;
}
void TriadSettings::setSort (Sort s)
{
    reload();
    file->setValue ("sortBy", s == Sort::alphabetical ? "az" : s == Sort::company ? "company" : s == Sort::type ? "type" : "favourites");
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
bool TriadSettings::flag (const char* name, bool made) const { reload(); return file->getBoolValue (name, made); }
void TriadSettings::setFlag (const char* name, bool on) { reload(); file->setValue (name, on); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime(); }
float TriadSettings::number (const char* name, float made) const { reload(); return juce::jlimit (0.0f, 1.0f, (float) file->getDoubleValue (name, made)); }
void TriadSettings::setNumber (const char* name, float v) { reload(); file->setValue (name, (double) juce::jlimit (0.0f, 1.0f, v)); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime(); }
juce::String TriadSettings::getColours (const juce::String& whose) const { reload(); return file->getValue ("lookColours" + whose); }
void TriadSettings::setColours (const juce::String& t, const juce::String& whose) { reload(); if (t.isEmpty()) file->removeValue ("lookColours" + whose); else file->setValue ("lookColours" + whose, t); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime(); }
juce::File TriadSettings::settingsFolder() { const TriadSettings s; return s.options().getDefaultFile().getParentDirectory(); }
juce::int64 TriadSettings::getUpdatesLookedAt() const { reload(); return file->getValue ("updatesLookedAt").getLargeIntValue(); }
juce::String TriadSettings::getUpdateNews() const { reload(); return file->getValue ("updateNews"); }
void TriadSettings::setUpdateNews (const juce::String& json, juce::int64 when) { reload(); file->setValue ("updateNews", json); file->setValue ("updatesLookedAt", juce::String (when)); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime(); }
juce::Time TriadSettings::lastChange() const { return options().getDefaultFile().getLastModificationTime(); }
const juce::StringArray& TriadSettings::ours()
{
    static const juce::StringArray names { "sortBy", "autoCheck", "scale", "tallSound", "soundFall", "hints", "selectionFrame", "bandCorners", "fastPictures", "checkKeeps", "lookColours", "lookColoursTime", "lookColoursSplit", "gridStrength", "soundStrength", "timePitchLabels", "looksForUpdates", "theme", "themeCustom",
                                           "startupPreset", "ghostMovement", "favouritesByType", "lfoFullSpectrum", "lfoBackdropSong", "lfoBackdropAudio", "timeBackdrop", "timeStartLength", "timeStartGrid", "timeStartTriplet", "lfoStartLength", "lfoStartGrid", "lfoStartTriplet", "clickSound", "mutation", "mutationLight" };
    return names;
}
juce::String TriadSettings::text (const char* name) const { reload(); return file->getValue (name); }
void TriadSettings::setText (const char* name, const juce::String& t) { reload(); file->setValue (name, t); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime(); }
int TriadSettings::getClickSound() const { reload(); return juce::jlimit (0, 5, file->getIntValue ("clickSound", 4)); }
void TriadSettings::setClickSound (int i) { reload(); file->setValue ("clickSound", juce::jlimit (0, 5, i)); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime(); }
juce::String TriadSettings::allSettings() const
{
    reload(); juce::XmlElement all ("Settings"); for (const auto& n : ours()) if (file->containsKey (n)) { auto* x = all.createNewChildElement ("Setting"); x->setAttribute ("name", n); x->setAttribute ("value", file->getValue (n)); } return all.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}
void TriadSettings::setAllSettings (const juce::String& text)
{
    const auto all = juce::XmlDocument::parse (text); if (all == nullptr || ! all->hasTagName ("Settings")) return; reload(); for (const auto& n : ours()) file->removeValue (n);
    for (auto* x : all->getChildIterator()) if (const auto n = x->getStringAttribute ("name"); ours().contains (n)) file->setValue (n, x->getStringAttribute ("value")); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime();
}
juce::String TriadSettings::getSavedSettings() const { reload(); return file->getValue ("savedSettings"); }
void TriadSettings::saveSettings() { const auto now = allSettings(); file->setValue ("savedSettings", now); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime(); }
void TriadSettings::forgetEverything() { setAllSettings ("<Settings/>"); }
bool TriadSettings::getAutoCheck() const
{
    reload();
    return file->getBoolValue ("autoCheck", true);
}
void TriadSettings::setAutoCheck (bool on)
{
    reload();
    file->setValue ("autoCheck", on);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
double TriadSettings::getScale() const
{
    reload();
    return juce::jlimit (0.75, 1.5, file->getDoubleValue ("scale", 1.0));
}
void TriadSettings::setScale (double scale)
{
    reload();
    file->setValue ("scale", juce::jlimit (0.75, 1.5, scale));
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
juce::StringArray TriadSettings::getFolders() const
{
    reload();
    juce::StringArray list;
    list.addLines (file->getValue ("folders"));
    list.removeEmptyStrings();
    return list;
}
juce::StringArray TriadSettings::getSkipped() const { reload(); juce::StringArray l; l.addLines (file->getValue ("skippedPlugins")); l.trim(); l.removeEmptyStrings(); return l; }
void TriadSettings::setSkipped (const juce::StringArray& names) { reload(); file->setValue ("skippedPlugins", names.joinIntoString ("\n")); file->saveIfNeeded(); }
void TriadSettings::setFolders (const juce::StringArray& folders)
{
    reload();
    file->setValue ("folders", folders.joinIntoString ("\n"));
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
void TriadSettings::getGenerator (float& angular, float& soft, float& chaos) const
{
    reload();
    juce::StringArray parts;
    parts.addTokens (file->getValue ("generator", "1,0,0.35"), ",", "");
    auto part = [&parts] (int i, float fallback)
    {
        return parts.size() > i && parts[i].trim().containsOnly ("0123456789.") && parts[i].isNotEmpty()
                   ? juce::jlimit (0.0f, 1.0f, parts[i].getFloatValue()) : fallback;
    };
    angular = part (0, 1.0f);
    soft = part (1, 0.0f);
    chaos = part (2, 0.35f);
}
void TriadSettings::setGenerator (float angular, float soft, float chaos)
{
    reload();
    auto text = [] (float v) { return juce::String (juce::jlimit (0.0f, 1.0f, v), 2); };
    file->setValue ("generator", text (angular) + "," + text (soft) + "," + text (chaos));
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
int TriadSettings::getPaletteCategory() const
{
    reload();
    return file->getIntValue ("lfoPalette", 0);
}
int TriadSettings::getDiceSource (const juce::String& key, int fallback) const
{
    reload();
    return file->getIntValue ("diceSource." + key, fallback);
}
void TriadSettings::setDiceSource (const juce::String& key, int source)
{
    reload();
    file->setValue ("diceSource." + key, source);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
int TriadSettings::getTimePaletteCategory (int fallback) const
{
    reload();
    return file->getIntValue ("timePalette", fallback);
}
void TriadSettings::setTimePaletteCategory (int category)
{
    reload();
    file->setValue ("timePalette", category);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
int TriadSettings::getVolumePaletteCategory() const
{
    reload();
    return file->getIntValue ("volumePalette", 0);
}
void TriadSettings::setVolumePaletteCategory (int category)
{
    reload();
    file->setValue ("volumePalette", category);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
void TriadSettings::setPaletteCategory (int category)
{
    reload();
    file->setValue ("lfoPalette", category);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
TriadSettings::PitchLabels TriadSettings::getPitchLabels() const
{
    reload();
    return (PitchLabels) juce::jlimit (0, 2, file->getIntValue ("timePitchLabels", (int) PitchLabels::dragging));
}
void TriadSettings::setPitchLabels (PitchLabels mode)
{
    reload();
    file->setValue ("timePitchLabels", (int) mode);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
TriadSettings::Backdrop TriadSettings::getLfoBackdrop (bool audioTrigger) const
{
    reload();
    return (Backdrop) juce::jlimit (0, 2, file->getIntValue (audioTrigger ? "lfoBackdropAudio" : "lfoBackdropSong",
                                                             (int) (audioTrigger ? Backdrop::waveform : Backdrop::spectrum)));
}
void TriadSettings::setLfoBackdrop (bool audioTrigger, Backdrop mode)
{
    reload();
    file->setValue (audioTrigger ? "lfoBackdropAudio" : "lfoBackdropSong", (int) mode);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
TriadSettings::Backdrop TriadSettings::getTimeBackdrop() const
{
    reload();
    return (Backdrop) juce::jlimit (0, 2, file->getIntValue ("timeBackdrop", (int) Backdrop::waveform));
}
void TriadSettings::setTimeBackdrop (Backdrop mode)
{
    reload();
    file->setValue ("timeBackdrop", (int) mode);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
float TriadSettings::getGridStrength() const { reload(); return juce::jlimit (0.0f, 1.0f, (float) file->getDoubleValue ("gridStrength", 0.5)); }
void TriadSettings::setGridStrength (float v)
{
    reload();
    file->setValue ("gridStrength", (double) juce::jlimit (0.0f, 1.0f, v));
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
float TriadSettings::getSoundStrength() const { reload(); return juce::jlimit (0.0f, 1.0f, (float) file->getDoubleValue ("soundStrength", 0.5)); }
void TriadSettings::setSoundStrength (float v)
{
    reload();
    file->setValue ("soundStrength", (double) juce::jlimit (0.0f, 1.0f, v));
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
TriadSettings::TimeStart TriadSettings::getTimeStart() const { return startOf ("timeStart", {}); }
void TriadSettings::setTimeStart (TimeStart s) { setStart ("timeStart", s); }
TriadSettings::TimeStart TriadSettings::getLfoStart() const { return startOf ("lfoStart", { 11, 16, false }); }
void TriadSettings::setLfoStart (TimeStart s) { setStart ("lfoStart", s); }
TriadSettings::TimeStart TriadSettings::startOf (const juce::String& name, TimeStart made) const
{
    reload();
    const int grid = file->getIntValue (name + "Grid", made.grid);
    return { file->getIntValue (name + "Length", made.length), grid == 4 || grid == 8 || grid == 32 || grid == 64 ? grid : 16, file->getBoolValue (name + "Triplet", made.triplet) };
}
void TriadSettings::setStart (const juce::String& name, TimeStart s)
{
    reload();
    file->setValue (name + "Length", s.length);
    file->setValue (name + "Grid", s.grid);
    file->setValue (name + "Triplet", s.triplet);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
juce::String TriadSettings::favouriteKey (const juce::String& format, const juce::String& name)
{
    return (format == "AudioUnit" ? juce::String ("AU") : format) + "|" + name.trim().toLowerCase();
}
juce::StringArray TriadSettings::getFavourites() const
{
    reload();
    juce::StringArray list;
    list.addLines (file->getValue ("favourites"));
    list.removeEmptyStrings();
    return list;
}
bool TriadSettings::isFavourite (const juce::String& key) const { return getFavourites().contains (key); }
void TriadSettings::setFavourite (const juce::String& key, bool on)
{
    auto list = getFavourites();
    if (on) list.addIfNotAlreadyThere (key);
    else list.removeString (key);
    file->setValue ("favourites", list.joinIntoString ("\n"));
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
juce::StringArray TriadSettings::getFavouritePresets() const { reload(); juce::StringArray list; list.addLines (file->getValue ("favouritePresets")); list.removeEmptyStrings(); return list; }
void TriadSettings::setFavouritePreset (const juce::String& key, bool on)
{
    auto list = getFavouritePresets(); if (on) list.addIfNotAlreadyThere (key); else list.removeString (key);
    file->setValue ("favouritePresets", list.joinIntoString ("\n")); file->saveIfNeeded(); loadedModification = options().getDefaultFile().getLastModificationTime();
}
bool TriadSettings::getFavouritesByType() const
{
    reload();
    return file->getBoolValue ("favouritesByType", true);
}
bool TriadSettings::getLfoFullSpectrum() const
{
    reload();
    return file->getBoolValue ("lfoFullSpectrum", false);
}
void TriadSettings::setLfoFullSpectrum (bool on)
{
    reload();
    file->setValue ("lfoFullSpectrum", on);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
bool TriadSettings::getGhostMovement() const
{
    reload();
    return file->getBoolValue ("ghostMovement", true);
}
void TriadSettings::setGhostMovement (bool on)
{
    reload();
    file->setValue ("ghostMovement", on);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
void TriadSettings::setFavouritesByType (bool on)
{
    reload();
    file->setValue ("favouritesByType", on);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
juce::String TriadSettings::getFavouriteType (const juce::String& key) const
{
    reload();
    juce::StringArray lines;
    lines.addLines (file->getValue ("favouriteTypes"));
    for (const auto& line : lines)
        if (line.upToLastOccurrenceOf ("=", false, false) == key) return line.fromLastOccurrenceOf ("=", false, false);
    return {};
}
void TriadSettings::setFavouriteType (const juce::String& key, const juce::String& type)
{
    reload();
    juce::StringArray lines;
    lines.addLines (file->getValue ("favouriteTypes"));
    lines.removeEmptyStrings();
    for (int i = lines.size(); --i >= 0;)
        if (lines[i].upToLastOccurrenceOf ("=", false, false) == key) lines.remove (i);
    if (type.isNotEmpty()) lines.add (key + "=" + type);
    file->setValue ("favouriteTypes", lines.joinIntoString ("\n"));
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
juce::File TriadSettings::presetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Triad/Presets");
}
juce::File TriadSettings::chainFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Triad/Chains");
}
juce::String TriadSettings::getStartupPreset() const
{
    reload();
    return file->getValue ("startupPreset", {});
}
void TriadSettings::setStartupPreset (const juce::String& choice)
{
    reload();
    file->setValue ("startupPreset", choice);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
juce::File TriadSettings::startupSettingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Triad/Startup settings.triadpreset");
}
juce::File TriadSettings::startupPresetFile (const juce::String& choice)
{
    if (choice.isEmpty()) return {};
    if (choice == currentSettings) return startupSettingsFile();
    // (0.28.0: it may lie in a folder of one's own)
    const auto here = presetFolder().getChildFile (choice + ".triadpreset"); if (here.existsAsFile()) return here; for (const auto& f : triad::presetTree::presets (presetFolder())) if (f.getFileNameWithoutExtension() == choice) return f; return here;
}
juce::File TriadSettings::lfoShapeFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Triad/LFO Shapes");
}
juce::File TriadSettings::favouriteShapesFile()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Triad/Favorites.triadfavs");
}
juce::File TriadSettings::themeFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Triad/Themes");
}
juce::String TriadSettings::getThemeName() const
{
    reload();
    return file->getValue ("theme", "Triad");
}
juce::String TriadSettings::getCustomTheme() const
{
    reload();
    return file->getValue ("themeCustom");
}
void TriadSettings::setTheme (const juce::String& name, const juce::String& customText)
{
    reload();
    file->setValue ("theme", name);
    if (customText.isNotEmpty()) file->setValue ("themeCustom", customText);
    file->saveIfNeeded();
    loadedModification = options().getDefaultFile().getLastModificationTime();
}
