#pragma once
#include "cube/VigilRuntime.h"
#include "cube/VigilPlacement.h"
struct IDirect3DDevice9;
namespace cube {
class Sprite;
namespace vigil {
// Dedicated inventory. The host serializes the quantities in Passport and
// Record, never in the freely tradeable character inventory. Entries are
// rebuilt from the same signed updates as the world and the belt.
enum class Relic { Cordial, Azure, FlaskShard, OrchardBell, Standard, Doll, Basin, Archives,
    Watchers, Orra, Brann, Princes, Cell, Prison, Bone, Armour, Eyes, Gesture,
    Scrap, Key, Envoy, Blood, Total, Goblet, Bell, Egg, Remains, EmptyFlask, Ash,
    Chair=32, StoneSeat, Anvil, Votives, Crucible };
struct Possession {Relic model; unsigned count; const wchar_t *name,*lore;};
struct KeyRing {
    Possession items[int(Relic::Total)]{};
    int size=0;
    explicit KeyRing(const State &state) {
        const auto &b=state.carried;
        const auto &r=state.record;
        // Story trophies are world-wide. Do not dump veteran party
        // progression into a new traveler's starter bag.
        auto s=r.story,q=r.quests;
        auto add=[&](Relic id,unsigned n,const wchar_t *name,const wchar_t *detail) {
            if(n)items[size++]={id,n,name,detail};
        };
        add(Relic::Cordial,bool(b.finds&bit(31)),L"Amber Flask",L"Warmth from the last campfire. Drink to restore health.");
        add(Relic::Azure,b.azure,L"Azure Flask",L"Drink to restore mana. Rest to refill.");
        add(Relic::FlaskShard,b.loose(),L"Amber Shard",L"A splinter of golden glass. Borin can fit it into an Amber Flask.");
        add(Relic::OrchardBell,(s&Sword)&&!(s&Kindled),L"Orchard Bell",L"Return this little brass bell to Nia in Hearthstead.");
        add(Relic::Standard,!!(s&Banner),L"Rook Pennant",L"A weathered cloth given into your keeping by Elsa.");
        add(Relic::Doll,!!(s&Doll),L"Frost Doll",L"A cold silver doll borne by those who return to Shivergate.");
        add(Relic::Basin,(s&Basin)&&!(s&Vows),L"Chapel Basin",L"Elsa polishes this brass bowl every spring.");
        add(Relic::Archives,!!(s&ArchiveKey),L"Cloud Library Key",L"A heavy key bearing the crest of the scholars.");
        constexpr Relic lord[]={Relic::Watchers,Relic::Orra,Relic::Brann,Relic::Princes};
        constexpr int seat[]={6,10,12,15};
        constexpr const wchar_t *names[]={L"Hunter's Seal",L"Orra's Seal",L"Brann's Seal",L"Pell's Seal"};
        for(int i=0;i<4;++i)add(lord[i],(r.bosses&bit(seat[i]))&&!(q&bit(28+i)),names[i],L"A wax seal for a seat by the hearth in Hearthstead.");
        add(Relic::Cell,!!(q&Cell),L"Tower Key",L"A key to a cell under Rookwall.");
        add(Relic::Prison,!!(q&OldCell),L"Sluice Key",L"Corroded teeth and a long shaft, flecked with prison rust.");
        add(Relic::Bone,(q&Merrin)&&!(q&Grief),L"Merrin's Keepsake",L"A silver locket from Ciderfall. Pip in Hearthstead would know it.");
        add(Relic::Armour,(q&Buckle)&&!(q&Armour),L"Barrel Armour",L"A round helm and thick plates belonging to a stranded knight.");
        add(Relic::Eyes,(s&Eyes)&&!(s&Sight),L"Dusk Lenses",L"Smoke glass lenses for Nia, the lamplighter in Hearthstead.");
        add(Relic::Gesture,!!(s&Path),L"Kite Stance",L"Stillness learned from a seated figure in the garden.");
        add(Relic::Scrap,!!(s&Scrap),L"Snowcloth",L"A cold wind slips through a tear in the canvas.");
        add(Relic::Key,!!(s&Contraption),L"Winch Key",L"Fits the crank for the library stairs in Frostleaf Vale.");
        add(Relic::Envoy,!!(s&Envoy),L"Cairn Pennant",L"An emblem worn by travellers bound for the Gilded Arcade.");
        add(Relic::Blood,(s&Blood)&&!(s&Pigment),L"Midnight Pigment",L"Blue ink for the painter at Frostleaf Vale or Winter Mill.");
    }
};
inline Relic objectId(int id){return Relic(id<int(Relic::Total)?id:100+id);}
inline Relic groundItem(int i,int k) {
    if(k>=Cache&&k<=CacheEnd)return objectId(goods::caches[i][k-Cache].item);
    if(k==Shard)return Relic::FlaskShard;
    if(k==Find)switch(i) {
        case 0:return Relic::Azure;
        case 2:return Relic::Cell;
        case 3:return Relic::Bone;
        case 11:return Relic::Prison;
        case 14:return Relic::Archives;
        case 16:return Relic::Gesture;
        case 17:return Relic::Eyes;
        case 25:return Relic::Envoy;
        default:return objectId(goods::Soul0+(std::min)(20,i));
    }
    if(k==Coffer)return objectId(i<6?goods::Small:i<12?goods::Large:goods::Chunk);
    if(k==Ritual&&scenery(i,k))return i==7?Relic::Goblet:i==19?Relic::Bell:Relic::Egg;
    return Relic::Total;
}
inline int pickId(const State &v,int i,int k){
    if(k==Coffer&&goods::memory[i]!=goods::None&&(v.record.bosses&bit(i))&&!(v.carried.honors&bit(i)))
        return goods::memory[i];
    int id=int(groundItem(i,k));return id>=100?id-100:id;
}
Sprite *model(GameController &,Relic);
Sprite *supplySprite(IDirect3DDevice9 *,int);
struct Toss { int item=0,remaining=0; };
inline thread_local std::map<long long,Toss> throwing;
void detach(Creature &);
inline thread_local bool drawingCampaign=false;
Sprite *heldCordial(Sprite *,bool azure=false);
bool useSupply(GameController &,const Item &);
void syncBag(GameController &);
bool purchase(GameController &,Creature &,const Item &,int);
std::wstring fireName(int);
void panelDraw(GameController &);
bool panelKey(GameController &,unsigned char);
bool panelClick(GameController &,bool left);
void panelOpen(GameController &);
}}
