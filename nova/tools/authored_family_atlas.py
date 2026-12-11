"""Make a static four-view source catalogue from the authored and owned original CUBs."""
import argparse
import csv
from functools import lru_cache
from pathlib import Path
import re
import sqlite3
import struct

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from archival_art_comparison import read_alpha


def voxels(blob):
    w,d,h=struct.unpack_from('<iii',blob)
    return np.frombuffer(blob,dtype=np.uint8,offset=12).reshape(h,d,w,3)


def views(volume):
    work=(volume[:,::-1],volume.transpose(0,2,1,3)[:,::-1],volume[:,:,::-1])
    result=[]
    for orient in work:
        live=orient.any(axis=3)
        indices=live.argmax(axis=1)
        height,width=indices.shape
        raster=orient[np.arange(height)[:,None],indices,np.arange(width)]
        img=Image.fromarray(raster[::-1].copy())
        result.append(img)
    return result


def choice(rig,keys):
    corrected={'Alpaca':'alpaca','BrownAlpaca':'alpaca-brown','BrownCat':'cat-brown','Terrier':'terrier',
               'GreenSlime':'slime-green','PinkSlime':'slime-pink','BlueSlime':'slime-blue',
               'SkullBull':'skull-bull','ScottishTerrier':'scottish-terrier','SnowGolem':'golem-snow',
               'SandHorror':'sand-horror','PlantCreature':'plant-creature','Saurian':'saurian',
               'DesertRunner':'desertrunner'}
    name=corrected.get(rig,rig.lower())
    alt={'Terrier':'dog-body2','BrownCat':'cat-body','Hornet':'hornet-body','Saurian':'monster-body-reptile-shell',
         'Spitter':'squid-body','Owl':'owl-head','Devourer':'devourer-head','SnowGolem':'golem-body'}
    possible=[name+'-body',name+'-head',name,alt.get(rig,'')]
    for item in possible:
        if item in keys:return item
    return next((k for k in sorted(keys) if k.startswith(name)),'golem-body')


def context(mod,name,wild,items,keys):
    n=re.sub('^z+-','',name)
    if name+'.cub' in wild:
        row=wild[name+'.cub']
        return ('Field animals',row['Species'],choice(row['Alpha animation rig'],keys),row['Alpha animation rig'],
                row['Habitat']+' / '+row['Tactic'],'Use the assigned living race. No surviving Wollay plate identifies this invented species.')
    if name+'.cub' in items:
        row=items[name+'.cub'];i=int(row['Index'])
        if i<100:
            race=next(r['Alpha animation rig'] for r in wild.values() if int(r['Index'])==i)
            return ('Harvested specimens',row['Item'],choice(race,keys),race,'Recovered native pouch model','Parent species anatomy')
        forms=['iron-dagger','iron-shield','boot','gold-ring1-random1','iron-greatmace','pumpkin-muffin','wood-boomerang','life-potion','glove','gold-ring1-random1']
        if i<110: ref='heartflower'
        elif i<210: ref=forms[(i-110)%10]
        else: ref=['iron-chest','gold-ring1-random1','light-chest','pumpkin-muffin','life-potion'][(i-210)%5]
        proxy={'heartflower':'flower-blue','boots':'iron-foot','glove':'iron-hand','shield':'shield1','ring':'iron-ring',
               'goulash':'pumpkin-muffin','dagger':'iron-dagger','hammer':'iron-hammer','boomerang':'wood-boomerang'}
        for k in [ref,proxy.get(ref,''),*sorted(keys)]:
            if k in keys and (k in (ref,proxy.get(ref,'')) or ref in k):break
        else:k='pumpkin-muffin'
        return ('Gathered and made goods',row['Item'],k,'native inventory','Native ingredient, workshop product or consumable','Same Alpha inventory object family')
    def result(family,ref,rig,action,plate):
        return family,n,ref,rig,action,plate
    archive_fittings={
        'dispatch-coat':('light-chest','scout chest on native humanoid','Shoulder harness and folded orders travel with the scout'),
        'opened-freight':('open-crate','native cargo station','Opened lashing and missing goods show the recovery'),
        'sealed-freight':('crate','native cargo station','Bound case waits for recovery on the coast'),
        'signal-housing':('lantern','native relay station','Shutter and lowered signal show the station at rest'),
        'signal-raised':('street-light','native relay station','Raised signal becomes visible after the traveler examines the relay'),
        'sleeping-sun':('runestone','native stone seal','Dark radial channels mark the dormant sun'),
        'waking-sun':('runestone','native stone seal','Lit channels carry the earned response across the stone')}
    if n.startswith('coast-and-watch-'):
        ref,rig,action=archive_fittings[n[len('coast-and-watch-'):]]
        return result('Coastal freight and watch signals',ref,rig,action,'Original fitted armor, shipping crate, lamp and carved rune')
    if n=='the-ravens-signed-fold':
        return result('The guild raven','map-tile-forest','mounted on the courier bird',
                      'Follow and read the signed expedition letter','Original folded map at common voxel pitch')
    shore={
        'shore-flowering-sedge':('cornflower','Flowering stems and seed heads on a real moist margin'),
        'shore-frosted-seedheads':('snow-bush','Winter seed heads growing above the waterline'),
        'shore-marsh-rush':('grass3','Cluster of stems at a supported marsh bank'),
        'shore-tide-wrack':('underwater-plant','Washed-up wrack gathered on a shore')} 
    if n in shore:
        ref,action=shore[n]
        return result('Growth along the water',ref,'grounded shoreline plant',action,'Original field and underwater plants')
    if n.startswith('lanris-'):
        complete=n in ('lanris-effigy','lanris-bound','lanris-restored')
        return result('The eye of Lanris','inca-statue' if complete else 'runestone',
                      'ritual sculpture or exposed fitting','Return the found eye to its actual stone face',
                      'Original carved Alpha stone figure and rune')
    if n in ('pump-handwheel','pump-flywheel'):
        return result('Underground pump','lever' if n=='pump-handwheel' else 'spinningwheel',
                      'axis-mounted foundry machine','Turn the solid wheel at its actual bearing',
                      'Original working lever and spinningwheel at common voxel pitch')
    if n in ('trail-ground-wool','trail-guest-wool') or n.startswith('trail-hamper-'):
        return result('The bedroll and its provisions','fruit-basket' if 'hamper' in n else 'bed',
                      'placed traveling camp gear','Occupied or spare bedding and the carried provisions',
                      'Original native bed or filled food basket at common voxel pitch')
    if mod=='wollay-combat':return result('Sylphs',('insect-guard-wing' if 'wing' in n else 'hand2' if 'hand' in n else 'elf-head-m01' if '-m' in n else 'elf-head-f01'),'native winged humanoid','Race, follower and spell hand','B01/07–08')
    hands=['mason','rivet','sill','wax-choir','clinker','veils','lap','turner','inlet','auger','antler','scribe']
    bodies=['rockling-head','ogre-hand','crocodile-head','hornet-body','firebeetle-head','frightener-head',
            'golem-snow-hand','golem-hand','squid-body','barkbeetle-head','alpaca-head','skeleton-hand']
    if n.startswith('lower-court-') and n[12:] in hands:
        rid=hands.index(n[12:])
        return result('Deep keepers and their tools',bodies[rid],'authored court tool on Alpha joint',
                      'Fitted implement follows the keeper’s native combat rig','Native keeper body, jaw or hand')
    if n.startswith('scar-work-'):
        rid=int(n.split('-')[-1])
        ref=['minotaur-head','crab-body','djinn-head','golem-ember-body','saurian-helmet','lich-head',
             'devourer-head','cyclops-body','turtle-body','golem-ember-head'][rid]
        return result('Deep keepers and their tools',ref,'native district keeper',
                      'Fitted work and three-signature court','Original body range; Scar keeper work')
    if n.startswith(('travel-cab','travel-armour','travel-gauntlet','travel-tread')):
        part={'travel-cab':'golem-head','travel-armour':'golem-arm','travel-gauntlet':'golem-hand','travel-tread':'golem-foot'}[n]
        return result('Imperial visitors',part,'golem','Native walked and struck joint','B04/01')
    if n.startswith('maw-') or n.startswith('mimic-'):
        group=n.split('-')[1];body={'canvas':'troll','lintel':'golem','pollard':'plant-creature',
            'peddler':'gnoll','croft':'troll','coffer':'biter'}.get(group,'troll')
        suffix=n.split('-')[-1]
        original={'canvas':'tent','lintel':'gate','croft':'frame-house01','pollard':'tree1','peddler':'open-crate',
            'coffer':'chest-base02','cottage':'frame-house01','tree':'tree1','chime':'copper-nugget'}.get(group,'troll-body')
        if suffix in ('face','hand','foot'):original=body+'-'+('head' if suffix=='face' else suffix)
        return result('Six mimics',original,body,'Prop disguise, native animation after reveal, outlined sweep and native recovery',
                      'Original Alpha prop or corresponding articulated anatomy')
    if n.startswith('journal-float'):
        return result('Street, work and camp','fish1','book art','Tackle illustration recorded in the native journal','Ordinary angler’s float')
    if n=='chains':
        return result('Quest goods and small props','workbench','world furnishing','Forked rope, hemp loop and splint-fire rescue','B04/08–10')
    if n=='travel-hood' or n=='travel-sleeve':
        return result('Burial ground','lich-head' if n=='travel-hood' else 'lich-arm','lich','Native shroud or reaching sleeve','B05/01–02')
    if n in ('travel-helm','attire-imperial-diadem','travel-coat','attire-imperial-plate'):
        return result('Imperial visitors','iron-chest' if n in ('travel-coat','attire-imperial-plate') else 'human-head-f01',
                      'human head or chest','Racial face, equipment and dress','B03/04,08–09 and B04/08')
    if n.startswith('attire-') and any(v in n for v in ('robe','habit','coat')):
        return result('Fitted travelers and dress','light-chest','humanoid torso','Native arms and legs cross under the garment','B03/06–07; B05/03')
    if n.startswith(('grove-','treant','archdruid','portal','runestone')):
        return result('Far Rune and its grove','golem-body' if any(v in n for v in ['bough','root','trunk','kn','crown','treant']) else 'dwarf-head','golem / dwarf / world stone','Walk, rooted strike, channel or stationary threshold','B03/05 & B04/02–05')
    if n in ('mech','soldier','empress','parachute') or n.startswith(('travel-cab','travel-chass','travel-armour','travel-gauntlet','travel-tread','travel-helm','travel-coat','attire-imperial')):
        return result('Imperial visitors','golem-body' if n in ('mech','travel-cab','travel-chassis','travel-armour','travel-gauntlet','travel-tread') else 'human-head-m01','golem / human','Five-joint patrol or native infantry gear socket','B03/04,08–09; B04/01,08')
    if n.startswith(('wraith','travel-shroud','travel-hood','travel-sleeve','ghost-gnoll','attire-burial','tombstone')):
        return result('Burial ground','gnoll-body' if 'gnoll' in n or 'burial' in n else 'lich-body','polar gnoll / lich','Glide, sleeve reach or grave furnishing','B05/01–04')
    if n.startswith(('mimic-','maw-')):return result('Six mimics','troll-body','troll, golem, gnoll, plant or biter','Guise switches to articulated face and feet; six shaped blows','Original chest, tent, tree, lintel and house')
    if n.startswith('angling-') or n.startswith(('coil-','fish-char','fish-perch')):return result('Schools and sea legends','fish1' if not n.startswith('coil-') else 'shark','articulated fish or segmented water body','Swim, turn, bite, breach or inventory catch','Alpha fish and shark')
    if n.startswith(('moonwake-','obsidian-','crownback-','riven-','basalt-','cindertrail-','roost-','wr-','travel-star','travel-facet','travel-storm','travel-coal')):
        if n.startswith(('roost-hart','wr-cinder')):k='alpaca-body'
        elif n.startswith(('roost-moth','wr-lumen')):k='bat-body'
        elif n.startswith(('moonwake-',)):k='shark'
        elif n.startswith(('crownback-',)):k='turtle-body'
        elif n.startswith(('cindertrail-',)):k='wolf-body'
        elif n.startswith('obsidian-'):k='dragon-body'
        elif n.startswith('travel-'):k='slime-blue'
        elif n.startswith('wr-oracle'):k='frog-body'
        else:k='golem-body'
        return result('Companions and wandering giants',k,'original race or dedicated segmented rig','Native walking, wing articulation, swimming, guarding or companion response','B02/06–08; B04/01; Alpha creature')
    if n.startswith(('scar-work-','lower-court-','typefounders-')):
        return result('Deep keepers and their tools','golem-hand','creature joint or held machine tool','Native strike, guard, shape response and fitted work implement','Native miner, golem, minotaur and lich')
    if n.startswith(('attire-','angel','paladin','pirate','preacher','journal-float','brass-spectacles','festival-antlers','river-bandanna','trail-hat','wildflower-crown','travel-belt','travel-dial','travel-needle')):
        return result('Fitted travelers and dress','human-head-m01','Alpha native traveler or owned equipment','Race-specific head, headwear, hand or equipment socket','B02/06-08; B03/06–07; B05/03; B06/03')
    if n.startswith(('guild-specimen-',)):return result('Guild specimens','hornet-head','native pouch','Distinct bounty part and native world drop','Compare parent animal or material')
    if n.startswith(('grave-','meteor-','meridian-','windglass-','tide-shell','caern-','eclipse-','graft-','assay-','pump-','kiln-','flood-gauge','listening-coil','tuning-wedge','dawncleft','nightskein','legacy-','island-')):
        return result('Ruins and recovered finds','crystal','native world XYZ, weapon or pouch','Touch, read, ring, expose, mine, harvest or wield','Original ore, masonry, implement or grave')
    field_gear={
        'expedition-register':('map-tile-forest','native writing desk','Read the returned regional expedition leaf at the guild desk'),
        'camp-snowshoes':('boot','outside tent rack','Snowfield travel leaves laced wooden snowshoes on the pack'),
        'camp-waterskin':('water-flask','outside tent rack','The drylands supply a stitched waterskin for the road'),
        'camp-lead':('wood-staff-new1','outside tent rack','A looped companion lead remembers the animal who traveled here'),
        'camp-pennant':('glider','outside tent rack','The journey pennant belongs to the furnished traveling camp')}
    if n in field_gear:
        ref,rig,action=field_gear[n]
        return result('Street, work and camp',ref,rig,action,'Native book, carried gear and camp furnishing scale')
    if n.startswith(('camp-','trail-','dipper-','wayside-','quay-','freight-','road-','coopers-','guild-','herbalists-','stillwater-','soundings-','watch-')):
        return result('Street, work and camp','workbench','native resident, world object or held good','Cargo, station, rest, service, camp memory or vehicle','B04/08–10; B05/05–10; B06/07–09')
    return result('Quest goods and small props','workbench' if mod in ('wollay-quests','lantern-vale') else 'pumpkin-muffin','original native item or world object','Inspect, read, equip, harvest, consume or place at its registered location','Nearest original world/inventory family; no unique period plate known')


def closer_part(family,name,default,keys):
    # Historical Alpha has no journal, crankshaft or barometer sprite. Compare
    # those to the working Alpha prop or implement that shares their scale.
    n=re.sub('^z+-','',name)
    if family=='Guild specimens':
        mapping={'tine':'skull-bull-head','wax':'hornet-body','crucible':'golem-ember-body',
                 'echo':'bat-hand','elm':'barkbeetle-head','gnoll':'gnoll-head','grave':'mushroom',
                 'wolf':'wolf-body','hornet':'hornet-body','silk':'midge-body','gel':'slime-green',
                 'ogre':'ogre-hand','oracle':'frog-head','phylactery':'lich-head','rain':'frog-body',
                 'rime':'ice-crystal','river':'turtle-body','lodestone':'rockling-head',
                 'bearing':'rune-giant-body01','bone':'skeleton-hand','tideplate':'shell1',
                 'veil':'bat-hand','fleece':'sheep-body'}
    elif family=='Street, work and camp':
        mapping={'broth':'soup-ginseng','mantle':'light-chest','bowl':'bowl1','cot':'bed','pet-bed':'bed',
                 'wing':'glider','kettle':'campfire-cooking','stew-pot':'campfire-cooking','boot':'boot',
                 'journal-float':'boat','charter':'map-tile-forest','drawings':'map-tile-forest','glass':'ice-crystal',
                 'keepsake':'shell1','rack':'workbench','bathstone':'ice-crystal','hoop':'barrel',
                 'offcuts':'fence01','caps':'mushroom','cotton':'cotton','iron':'iron-nugget','roots':'ginseng-root',
                 'freight-chest':'chest-base02','ferry':'boat','haul':'boat','trail-roll':'bed','pipe':'wood-wand',
                 'scales':'workbench','slate':'map-tile-forest','line':'wood-staff-new1','pike':'iron-sword',
                 'fletch':'arrow','knell':'candle01','cartographer':'compass','warden':'iron-sword',
                 'herbalist':'heartflower','factor':'copper-coin','desk':'workbench','axle':'barrel'}
    elif family=='Ruins and recovered finds':
        mapping={'atlas':'compass','chart':'map-tile-forest','lintel':'gate','glass':'ice-crystal','cinder':'coal-nugget',
                 'pendulum':'compass','crescent':'iron-sword','caern':'skull-bull-head','listening':'iron-nugget',
                 'meridian':'ice-crystal','wedge':'iron-pickaxe','assay':'iron-pickaxe','gauge':'water-flask',
                 'graft':'fir-tree','cones':'campfire-cooking','pump':'anvil','dial':'compass','grave-ivy':'leaves',
                 'lichen':'flower-blue','shell':'shell1','dawncleft':'iron-sword','nightskein':'iron-sword',
                 'opal':'ice-crystal','plume':'parrot-body','windglass':'glider','waystone':'gate'}
    elif family=='Quest goods and small props':
        mapping={'lantern':'clay-wall-lamp','lamp':'clay-wall-lamp','barrel':'barrel','mallet':'iron-greatmace','hook':'iron-pickaxe',
                 'dressing-pick':'iron-pickaxe','chains':'fence01','register':'map-tile-forest','chronicle':'map-tile-forest',
                 'herbs':'heartflower','feverfew':'heartflower','clove':'mushroom','cress':'ginseng-root','balm':'heartflower',
                 'flax':'cotton-plant','violet':'flower-blue','filament':'cotton','bait':'fish1','chowder':'soup-ginseng',
                 'broth':'soup-ginseng','skewers':'mushroom-spit','stew':'pumpkin-mash','rolls':'croissant',
                 'rod':'wood-staff-new1','lens':'compass','lockbox':'chest-base02','mail':'iron-chest',
                 'bell':'candle01','poppy':'flower-blue','shell':'shell1','crystal':'ice-crystal','orchard-cup':'bowl1',
                 'spray':'leaves','painted-pear':'prickly-pear','pollen-fold':'flower-blue','rivet':'iron-nugget',
                 'seal':'gold-coin','spindle':'wood-staff-new1','steel':'iron-nugget','sword':'iron-sword',
                 'thorn':'ginseng-root','wing':'insect-guard-wing'}
    elif family=='Far Rune and its grove':
        mapping={'root':'golem-foot','bough':'golem-arm','knot':'golem-hand','crown':'golem-head','robe':'light-chest',
                 'portal':'gate','awake':'gate','sealed':'gate','runestone':'gate'}
    else:return default
    return next((ref for fragment,ref in mapping.items() if fragment in n and ref in keys),default)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ['kit','mods','game','out']:parser.add_argument('--'+arg,type=Path,required=True)
    parser.add_argument("--sealed",action="store_true",help="Render only the supplied installed mod tree")
    args=parser.parse_args();args.out.mkdir(parents=True,exist_ok=True)
    def sheet_rows(name):
        with (args.kit/'verification'/name).open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
    wild={r['Encounter model']:r for r in sheet_rows('fieldcraft-catalog.csv')}
    items={r['Model']:r for r in sheet_rows('fieldcraft-items.csv')}
    db=sqlite3.connect((args.game/'data1.db').resolve().as_uri()+'?mode=ro',uri=True)
    keys={str(k)[:-4] for k, in db.execute("SELECT key FROM blobs WHERE key LIKE '%.cub'")}
    @lru_cache(maxsize=None)
    def original(name):return voxels(read_alpha(db,name))
    models={}
    sources=[args.mods] if args.sealed else [args.mods,args.kit/'additions',args.kit/'overrides']
    for source in sources:
        for f in source.glob('*/models/*.cub'):models[(f.parent.parent.name,f.name)]=f
    records=[];tiles=[]
    try:
        font=ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf',13)
    except OSError:
        font=ImageFont.load_default()
    for (owner,file),f in sorted(models.items()):
        fam,label,ref,rig,use,period=context(owner,f.stem,wild,items,keys)
        ref=closer_part(fam,f.stem,ref,keys)
        if ref not in keys:
            alternatives=[k for k in sorted(keys) if ref.split('-')[0] in k]
            ref=alternatives[0] if alternatives else 'golem-body'
        arr=voxels(f.read_bytes());mask=arr.any(axis=3);z,y,x=np.where(mask)
        w,d,h=arr.shape[2],arr.shape[1],arr.shape[0]
        original_arr=original(ref);aw,ad,ah=original_arr.shape[2],original_arr.shape[1],original_arr.shape[0]
        front,side,back=views(arr);comp=views(original_arr)[0]
        rec=(fam,label,owner,file,ref+'.cub',rig,use,period,w,d,h,int(mask.sum()),len(np.unique(arr[mask],axis=0)),
             int(x.max()-x.min()+1),int(y.max()-y.min()+1),int(z.max()-z.min()+1),int(mask.any(axis=1).sum()),int(mask.any(axis=2).sum()),aw,ad,ah)
        records.append(rec)
        tile=Image.new('RGB',(384,92),(25,34,37));pen=ImageDraw.Draw(tile)
        pen.text((5,2),label[:55],font=font,fill=(232,229,207))
        pitch=min(3.0,52/max(h,ah),66/max(w,d,aw))
        for i,pic in enumerate([front,side,back,front,comp]):
            scale=pitch*(.43 if i==3 else 1)
            img=pic.resize((max(1,round(pic.width*scale)),max(1,round(pic.height*scale))),Image.Resampling.NEAREST)
            alpha=img.convert('L').point(lambda p:255 if p else 0)
            tile.paste(img,(int((i+.5)*76-img.width*.5),66-img.height),alpha)
        pen.text((5,71),f'{w}×{d}×{h}     {ref}   {aw}×{ad}×{ah}',font=font,fill=(159,184,174))
        tiles.append((fam,label,tile))
    records.sort()
    with (args.out/'authored-parts.csv').open('w',encoding='utf-8-sig',newline='') as f:
        writer=csv.writer(f);writer.writerow('family,label,mod,file,owned comparator,rig or mount,action or use,reference,width,depth,height,occupied,palette,occupied width,occupied depth,occupied height,front and back silhouette area,flank silhouette area,comparator width,comparator depth,comparator height'.split(','));writer.writerows(records)
    for group in sorted({r[0] for r in tiles}):
        group_tiles=sorted([(label,tile) for family,label,tile in tiles if family==group],key=lambda item:item[0])
        for first in range(0,len(group_tiles),27):
            chunk=group_tiles[first:first+27]
            page=Image.new('RGB',(1168,46+((len(chunk)+2)//3)*94),(35,47,49))
            pen=ImageDraw.Draw(page);pen.text((7,4),group+'    '+str(first+1)+'–'+str(first+len(chunk)),font=font,fill='white')
            pen.text((7,23),'Front   ·   right flank   ·   back   ·   distant front   ·   original Alpha part at the same voxel pitch',font=font,fill=(192,212,196))
            for i,(_,tile) in enumerate(chunk):page.paste(tile,(5+(i%3)*388,44+(i//3)*94))
            page.save(args.out/(re.sub('[^a-z0-9]+','-',group.lower()).strip('-')+'-'+str(first//27+1)+'.png'))
if __name__=='__main__':main()
