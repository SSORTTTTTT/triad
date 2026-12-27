// Compiled with SoundStitch/Source on the include path: Sound Stitch's 42 presets as they are, as effects with their settings.
#include "Presets.h"
#include "Effects.h"
#include "Chains.h"
#include <iostream>
static Step stepOf (const ss::Effect& e)
{
    Step s; s.type = e.type; s.tree = e.toTree(); s.mode = e.mode;
    if (! e.isEq()) for (size_t i = 0; i < e.params.size(); ++i) if (e.params[i].note > 0) s.notes.push_back ({ (int) i, e.params[i].note });
    return s;
}
std::vector<Recipe> recipes()
{
    std::vector<Recipe> out; const auto& list = ss::presets::all();
    for (int i = 0; i < (int) list.size(); ++i)
    {
        ss::Settings s; ss::presets::load (i, s);
        Recipe r; r.folder = list[(size_t) i].folder; r.name = list[(size_t) i].name;
        for (auto* c : { &s.chainA, &s.chainB, &s.chainC })
            for (const auto& e : c->effects)
                if (e->isSplitter())
                {
                    auto* sp = dynamic_cast<ss::SplitterEffect*> (e.get());
                    for (const auto& p : e->params) if (p.name == "SPLIT") r.split = p.value;
                    for (const auto& x : sp->bandChains[0].effects) r.low.push_back (stepOf (*x));
                    for (const auto& x : sp->bandChains[1].effects) r.high.push_back (stepOf (*x));
                }
                else (r.split > 0 ? r.after : r.all).push_back (stepOf (*e));
        out.push_back (std::move (r));
    }
    return out;
}
