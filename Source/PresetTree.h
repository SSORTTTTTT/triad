#pragma once
#include <juce_core/juce_core.h>

// One's own presets as they lie on the disk (0.28.0, his picks 719 to 721): folders in folders, as deep as one likes. They are real folders, so what is made in the Finder is there too, and nothing
// here ever deletes or replaces anything. A folder is said by its place under the preset folder, "Drums/808s"; "" is the preset folder itself.
namespace triad::presetTree
{
inline constexpr int deepest = 12;
inline juce::StringArray foldersIn (const juce::File& root, const juce::String& path = {}, int deep = 0)   // each before what is inside it
{
    juce::StringArray all; if (deep >= deepest) return all; auto here = (path.isEmpty() ? root : root.getChildFile (path)).findChildFiles (juce::File::findDirectories | juce::File::ignoreHiddenFiles, false); here.sort();
    for (const auto& f : here) { if (f.getFileName().startsWithChar ('.') || f.isSymbolicLink()) continue; const auto p = path.isEmpty() ? f.getFileName() : path + "/" + f.getFileName(); all.add (p); all.addArray (foldersIn (root, p, deep + 1)); } return all;
}
inline juce::Array<juce::File> presetsIn (const juce::File& folder) { auto files = folder.findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false, "*.triadpreset"); files.sort(); return files; }
// All of them in the menu's order: what is in the folders, then what is in none.
inline juce::Array<juce::File> presets (const juce::File& root) { juce::Array<juce::File> all; for (const auto& p : foldersIn (root)) all.addArray (presetsIn (root.getChildFile (p))); all.addArray (presetsIn (root)); return all; }
inline juce::String placeOf (const juce::File& root, const juce::File& folder) { return folder == root ? juce::String() : folder.getRelativePathFrom (root).replaceCharacter ('\\', '/'); }
inline juce::String spoken (const juce::String& path) { return path.isEmpty() ? juce::String ("My presets") : path.replace ("/", " / "); }
inline juce::String clean (const juce::String& name) { return juce::File::createLegalFileName (name.trim()).trimCharactersAtStart (". ").trimCharactersAtEnd (". ").substring (0, 80); }
// Each gives back what went wrong; "" when it is done.
inline juce::String makeFolder (const juce::File& root, const juce::String& in, const juce::String& name, juce::String& made)
{
    const auto n = clean (name); if (n.isEmpty()) return "It needs a name"; const auto parent = in.isEmpty() ? root : root.getChildFile (in); const auto f = parent.getChildFile (n); if (f.exists()) return "There is one with this name already"; if (in.isNotEmpty() && juce::StringArray::fromTokens (in, "/", "").size() >= deepest) return "That is as deep as it goes"; if (f.createDirectory().failed()) return "That did not work here"; made = placeOf (root, f); return {};
}
inline juce::String put (const juce::File& what, const juce::File& to)
{
    if (what == to && what.getFileName() == to.getFileName()) return {}; const bool onlyCase = what.getFullPathName().equalsIgnoreCase (to.getFullPathName()); if (to.exists() && ! onlyCase) return "There is one with this name already"; if (! what.exists()) return "It is not there any more"; if (to.isAChildOf (what)) return "It cannot go into itself"; return what.moveFileTo (to) ? juce::String() : juce::String ("That did not work here");
}
inline juce::String rename (const juce::File& what, const juce::String& name, juce::File& now) { const auto n = clean (name); if (n.isEmpty()) return "It needs a name"; const auto to = what.getSiblingFile (what.isDirectory() ? n : n + what.getFileExtension()); const auto e = put (what, to); if (e.isEmpty()) now = to; return e; }
inline juce::String moveInto (const juce::File& what, const juce::File& folder, juce::File& now) { const auto to = folder.getChildFile (what.getFileName()); if (to == what) { now = what; return {}; } const auto e = put (what, to); if (e.isEmpty()) now = to; return e; }
}
