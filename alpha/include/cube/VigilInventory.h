#pragma once
#include "cube/VigilRuntime.h"
namespace cube {
class Sprite;
namespace vigil {
// Dedicated inventory. The host serializes the quantities in Passport and
// Record, never in the freely tradeable character inventory. Entries are
// rebuilt from the same signed updates as the world and the belt.
enum class Relic { Estus, Ashen, FlaskShard, Coil, Standard, Doll, Basin, Archives,
    Watchers, Aldrich, Yhorm, Princes, Cell, Prison, Bone, Armour, Eyes, Gesture,
    Scrap, Key, Envoy, Blood, Total, Goblet, Bell, Egg, Remains, EmptyFlask, Ash, Hearth, Brand, Wisp };
struct Possession {Relic model; unsigned count; const wchar_t *name,*lore;};
struct KeyRing {
    Possession items[int(Relic::Total)]{};
    int size=0;
    explicit KeyRing(const State &state) {
        const auto &b=state.carried;
        const auto &r=state.record;
        auto s=r.story,q=r.quests;
        auto add=[&](Relic id,unsigned n,const wchar_t *name,const wchar_t *detail) {
            if(n)items[size++]={id,n,name,detail};
        };
        add(Relic::Estus,1,L"Estus Flask",L"Warmth from the last bonfire. Drink to restore health.");
        add(Relic::Ashen,b.ashen,L"Ashen Estus Flask",L"A blue flask found by a fallen knight. Its charge is allotted to Estus.");
        add(Relic::FlaskShard,b.loose(),L"Estus Shard",L"A splinter of golden glass. Andre can fit it into an Estus Flask.");
        add(Relic::Coil,(s&Sword)&&!(s&Kindled),L"Coiled Sword",L"A blackened spiral drawn from the judge. Its home is a bed of ash.");
        add(Relic::Standard,!!(s&Banner),L"Small Lothric Banner",L"A weathered cloth given into your keeping by Emma.");
        add(Relic::Doll,!!(s&Doll),L"Small Doll",L"A cold silver doll borne by those who return to Irithyll.");
        add(Relic::Basin,(s&Basin)&&!(s&Vows),L"Basin of Vows",L"The consecrated bowl of the High Priestess.");
        add(Relic::Archives,!!(s&ArchiveKey),L"Grand Archives Key",L"A heavy key bearing the crest of the scholars.");
        constexpr Relic lord[]={Relic::Watchers,Relic::Aldrich,Relic::Yhorm,Relic::Princes};
        constexpr int seat[]={6,10,12,15};
        constexpr const wchar_t *names[]={L"Cinders of the Watchers",L"Cinders of Aldrich",L"Cinders of Yhorm",L"Cinders of Lothric"};
        for(int i=0;i<4;++i)add(lord[i],(r.bosses&bit(seat[i]))&&!(q&bit(28+i)),names[i],L"A lord reduced to embers. Still warm beneath the crown.");
        add(Relic::Cell,!!(q&Cell),L"Cell Key",L"An iron key to a cell below the High Wall.");
        add(Relic::Prison,!!(q&OldCell),L"Old Cell Key",L"Corroded teeth and a long shaft, flecked with prison rust.");
        add(Relic::Bone,(q&Loretta)&&!(q&Grief),L"Loretta's Bone",L"A fragile remembrance from the settlement.");
        add(Relic::Armour,(q&Patches)&&!(q&Armour),L"Catarina Armour",L"A round helm and thick plates belonging to a stranded knight.");
        add(Relic::Eyes,(s&Eyes)&&!(s&Sight),L"Eyes of a Fire Keeper",L"They see a world where the last flame has faded.");
        add(Relic::Gesture,!!(s&Path),L"Path of the Dragon",L"Stillness learned from a seated figure in the garden.");
        add(Relic::Scrap,!!(s&Scrap),L"Painting Scrap",L"A cold wind slips through a tear in the canvas.");
        add(Relic::Key,!!(s&Contraption),L"Contraption Key",L"Small, finely cut teeth for a mechanism in the library.");
        add(Relic::Envoy,!!(s&Envoy),L"Small Envoy Banner",L"The old sign of a pilgrim bound for the Ringed City.");
        add(Relic::Blood,(s&Blood)&&!(s&Pigment),L"Blood of the Dark Soul",L"A deep pigment for the painter of a new world.");
    }
};
inline Relic groundItem(int i,int k) {
    if(k==Shard)return Relic::FlaskShard;
    if(k==Find)switch(i) {
        case 0:return Relic::Ashen;
        case 2:return Relic::Cell;
        case 3:return Relic::Bone;
        case 11:return Relic::Prison;
        case 14:return Relic::Archives;
        case 16:return Relic::Gesture;
        case 17:return Relic::Eyes;
        case 25:return Relic::Envoy;
        default:return Relic::Remains;
    }
    if(k==Ritual)return i==0?Relic::Coil:i==7?Relic::Goblet:i==13?Relic::Basin:
        i==19?Relic::Bell:i==20?Relic::Coil:Relic::Egg;
    if(k==Throne4|| (k>=Throne&&k<=Throne3))return Relic::Ash;
    if(k==Passage+2)return Relic::Standard;
    if(k==Passage+25)return Relic::Envoy;
    if(k==Passage+20)return Relic::Scrap;
    if(k==Passage+17)return Relic::Gesture;
    if(k==Passage+23||k==Passage+29)return Relic::Coil;
    return Relic::Total;
}
Sprite *model(GameController &,Relic);
inline thread_local bool drawingCampaign=false;
inline thread_local int endingMs=0;
inline thread_local bool endingRelease=false;
Sprite *heldEmber(Sprite *);
Sprite *heldEstus(Sprite *);
std::wstring fireName(int);
void panelDraw(GameController &);
bool panelKey(GameController &,unsigned char);
bool panelClick(GameController &,bool left);
void panelOpen(GameController &);
}}
