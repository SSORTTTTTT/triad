# Puts finished presets into Presets/ (what the build packs into the plug-in) and writes its index again: python3 pack.py <recipes.json> <folder with Presets/> ...
# index.txt: section|category|name|its effects, in the menu's order; within a category the older ones first.
import json, os, shutil, sys
root=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','Presets'); index=os.path.join(root,'index.txt')
ORDER=['Vocal Chain','Leads','Plucks and Keys','Pads','Synth Bass','808 and Kick','Drums and Loops','Lo-fi','Space','Moving Leads','Moving Plucks','Moving Pads','Arps','Wobble and Growl','Filter Moves','Moving Drums','Vocal FX','Time only','Volume only','Time and Volume','Time with Motion','Volume with Motion','Time and Volume with Motion']
lines=[l.rstrip('\n') for l in open(index)] if os.path.exists(index) else []; have={l.split('|')[2]:l for l in lines if l}
for recipes,out in zip(sys.argv[1::2],sys.argv[2::2]):
    for r in json.load(open(recipes)):
        f=os.path.join(r['section'],r['category'],r['name']+'.triadpreset'); os.makedirs(os.path.dirname(os.path.join(root,f)),exist_ok=True); shutil.copyfile(os.path.join(out,'Presets',f),os.path.join(root,f)); fx=[]
        for e in r['pre']+sum(r['bands'],[])+r['post']:
            if e['t'] not in fx: fx.append(e['t'])
        have[r['name']]='|'.join((r['section'],r['category'],r['name'],', '.join(fx)))
lines=sorted(have.values(),key=lambda l: ORDER.index(l.split('|')[1])); open(index,'w').write('\n'.join(lines)+'\n')
missing=[l for l in lines if not os.path.exists(os.path.join(root,*l.split('|')[:2],l.split('|')[2]+'.triadpreset'))]; print(len(lines),'presets in the index;',len(missing),'missing')
