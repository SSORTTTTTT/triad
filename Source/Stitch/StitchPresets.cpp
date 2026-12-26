// Compiled with SoundStitch/Source on the include path: Sound Stitch's preset menu (PresetBox, his pick 300), unchanged. Only Triad
// has it: it draws the icons of the effects in a preset (FxArt).
#include "PresetBox.h"
#include "StitchBridge.h"

namespace stitch
{
using ss::ui::PresetBox;
std::unique_ptr<juce::Component> makePresetMenu (juce::Component& bar, std::function<void (int)> onPick)
{
    init();
    auto b = std::make_unique<PresetBox>();
    b->bar = &bar; b->onPick = std::move (onPick);
    return b;
}
void openPresetMenu (juce::Component& c, const std::vector<PresetFolder>& folders, const juce::String& current)
{
    auto* b = dynamic_cast<PresetBox*> (&c); if (b == nullptr) return;
    std::vector<PresetBox::Folder> list;
    for (const auto& f : folders) { PresetBox::Folder o; o.name = f.name; for (const auto& i : f.items) o.items.push_back ({ i.name, i.effects, i.id }); list.push_back (std::move (o)); }
    b->open (std::move (list), current);
}
void closePresetMenu (juce::Component& c) { if (auto* b = dynamic_cast<PresetBox*> (&c)) b->close(); }
bool isPresetMenuOpen (const juce::Component& c) { auto* b = dynamic_cast<const PresetBox*> (&c); return b != nullptr && b->isOpen(); }
void setPresetMenuCurrent (juce::Component& c, const juce::String& name) { if (auto* b = dynamic_cast<PresetBox*> (&c)) b->setCurrent (name); }
juce::Point<float> presetMenuSpot (const juce::Component& c, int folder, int item)
{
    auto* b = dynamic_cast<const PresetBox*> (&c); if (b == nullptr) return {};
    return folder >= 0 ? b->folderAt (folder) : b->itemAt (item);
}
}
