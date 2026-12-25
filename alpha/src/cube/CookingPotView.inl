// 2.2.223 the cooking pot screen (CookingPotView.h), client side. Included at the end of GameControllerRender.cpp
// after CookGiveView.inl, at file scope. Drawn like the cook's give card: the menus' NovaSkin card, wells and
// buttons, text at the menus' scale, items as their own models in the wells.
//
// Left, the bag: every food, herb, part and oddment the pot will take (CookingPot.h ingredient), one well each
// with how many are left to add. Right, the pot: five wells; under them the dish they make. The dish is named
// with its effects once this traveler has cooked it (the cookbook: knownFormulas holds one entry per dish), or
// when the five match a recipe the traveler already knows (that recipe is cooked: ginseng soup, a fish dish,
// a mushroom stew...). An untried pot reads "Something new" until it is cooked.
//
// Mouse: a bag well puts one in the pot, a pot well takes it back, Cook cooks, the wheel scrolls the bag.
// Keys: arrows choose in the bag, Enter or the interact key puts the chosen thing in, Backspace takes the last
// out, 1-5 take that one out, C cooks, Esc closes. The card closes when the traveler steps out of reach.
// Cooking uses up the five at once; the pot keeps the same five ready while the bag still holds them.
#include "cube/CookingPotView.h"
#include "cube/CookingPot.h"
#include "cube/TravelCamp.h"
#include "cube/CampStew.h"
#include "cube/WollayOmens.h"
#include "cube/TravelRemedies.h"
#include "cube/NovaSkin.h"
#include "cube/WollayCrafting.h"
#include "cube/FieldBench.h"
#include "cube/FieldMaterialSound.h"
#include "cube/WollayControls.h"
#include "cube/SkillTreeFx.h"
#include "cube/GameController.h"
#include "cube/widgets/InventoryWidget.h"
#include <cstdlib>
#include <vector>

namespace cube {
namespace cook_pot {
namespace {
using cooking::Slots;
struct Entry { Item item; int have = 0, free = 0; };
struct Preview {
    bool dirty = true, classic = false, known = false;
    int servings = 1;                 // the camp stews make two bowls
    Formula formula;
    cooking::Dish dish;
    Item result;
};
struct Panel {
    bool open = false;
    plasma::Vector<3, int> address{};
    plasma::Vector<3, Fixed> spot{};
    long long player = 0;
    int seed = 0;
    Item slot[Slots];
    int used = 0;
    std::vector<Entry> bag;
    int scroll = 0, focus = 0;
    unsigned long long openedAt = 0, cookedAt = 0;
    Item made;
    std::wstring madeName;
    bool madePerfect = false, madeNew = false, full = false;
    Preview preview;
    // Hit regions (window pixels), set by draw.
    float gridX = 0, gridY = 0, cell = 0, slotX = 0, slotY = 0, slotW = 0, slotGap = 0;
    float cookX = 0, cookY = 0, cookW = 0, cookH = 0, closeX = 0, closeY = 0, closeW = 0, closeH = 0;
    int hoverBag = -1, hoverSlot = -1, hoverButton = -1;
};
constexpr int Columns = 6, Rows = 5;
Panel panel;

bool inside(GameController &g, float x, float y, float w, float h) {
    const auto p = g.m_engine->getPointer();
    return p[0] >= x && p[0] < x + w && p[1] >= y && p[1] < y + h;
}
const Zone::Object *pot(GameController &g) {
    if (!panel.open || !g.m_player || g.m_player->m_id != panel.player || g.m_world.getSeed() != panel.seed ||
        g.m_mapOpen || g.m_player->m_entityData.hp <= 0) return nullptr;
    const auto *o = g.m_world.object(panel.address);
    // 2.2.223 (one cooking system): a camp kettle is a cooking pot too.
    // Polish: only real pots (the inn's stew pot, the kettle); a plain campfire is Alpha's Cooking tab.
    const bool kettle = o && wollay::isTravelCamp(*o) && wollay::campRole(*o) == wollay::Kettle;
    const bool stewPot = o && o->type == StaticObjectCampfire && o->unused38 == wollay::InnStewPot;
    if (!o || (!stewPot && !kettle) || o->position != panel.spot ||
        !g.m_world.canTouch(g.m_player->sightPosition(), *o, 5.f))
        return nullptr;
    return o;
}
// The bag's ingredients, merged, with what is left once the pot's five are counted out.
void readBag(GameController &g) {
    panel.bag.clear();
    if (!g.m_player) return;
    for (const auto &tab : g.m_player->m_inventory.m_inventoryTabs)
        for (const auto &stack : tab) {
            if (stack.quantity <= 0 || !cooking::ingredient(stack.item)) continue;
            bool merged = false;
            for (auto &e : panel.bag) if (e.item == stack.item) { e.have += stack.quantity; merged = true; break; }
            if (!merged) { Entry e; e.item = stack.item; e.have = stack.quantity; panel.bag.push_back(e); }
        }
    for (auto &e : panel.bag) {
        e.free = e.have;
        for (int k = 0; k < panel.used; ++k) if (panel.slot[k] == e.item) --e.free;
    }
    const int count = int(panel.bag.size());
    panel.focus = count ? (std::min)((std::max)(0, panel.focus), count - 1) : 0;
    const int maxScroll = (std::max)(0, (count + Columns - 1) / Columns - Rows);
    panel.scroll = (std::min)((std::max)(0, panel.scroll), maxScroll);
}
int freeOf(const Item &item) {
    for (const auto &e : panel.bag) if (e.item == item) return e.free;
    return -1;
}
// A recipe's ingredient matches a unit in the pot: a caught fish matches whatever its length.
bool sameUnit(const Item &want, const Item &have) {
    if (want.category != have.category || want.id != have.id || want.material != have.material) return false;
    const bool fish = want.category == ItemCategoryMaterial &&
                      ((want.id >= cooking::raw::FirstCatch && want.id < cooking::raw::FirstCatch + 5) ||
                       want.id == cooking::raw::Perch || want.id == cooking::raw::Char);
    return fish || (want.modifier == have.modifier && want.formulaCategory == have.formulaCategory);
}
Formula grouped(const Item *units, int n) {
    Formula f;
    for (int k = 0; k < n; ++k) {
        bool merged = false;
        for (auto &line : f.ingredients) if (line.item == units[k]) { ++line.quantity; merged = true; break; }
        if (!merged) { Ingredient line; line.item = units[k]; line.quantity = 1; f.ingredients.push_back(line); }
    }
    return f;
}
// The camp kettle's old dishes, cooked at any pot (2.2.223, one cooking system): pumpkin with an onion or a
// mushroom and a flask of water is the camp stew, two bowls (CampStew.h's bowls, so old bowls stack with them);
// a tea herb with a flask of water is the region's tea (TravelCamp's teas, pollen the orchard cup).
bool teaHerb(const Item &i) {
    return i.category == ItemCategoryMaterial && !i.modifier &&
           (i.id == MaterialItemMushroom || i.id == MaterialItemShimmerMushroom || i.id == MaterialItemOnionSlice ||
            i.id == MaterialItemRadishSlice || i.id == omen::PollenMaterial || i.id == MaterialItemHeartflower ||
            i.id == MaterialItemFrozenHeartflower);
}
bool plainMaterial(const Item &i, int id) {
    return i.category == ItemCategoryMaterial && i.id == id && !i.modifier && !i.material;
}
bool kettleClassic(GameController &g, Formula &out, int &servings) {
    if (!g.m_player) return false;
    const Item *pumpkin = nullptr, *water = nullptr, *other = nullptr;
    int others = 0;
    for (int k = 0; k < panel.used; ++k) {
        const Item &u = panel.slot[k];
        if (!pumpkin && plainMaterial(u, MaterialItemPumpkin)) pumpkin = &u;
        else if (!water && plainMaterial(u, MaterialItemWaterFlask)) water = &u;
        else { other = &u; ++others; }
    }
    if (!water || others != 1) return false;
    Item made;
    const short level = short((std::max)(1, int(g.m_player->m_entityData.level)));
    if (pumpkin && panel.used == 3 && (plainMaterial(*other, MaterialItemOnionSlice) || plainMaterial(*other, MaterialItemMushroom))) {
        made.category = ItemCategoryConsumable; made.id = ConsumableGinsengSoup; made.level = level;
        made.modifier = stew::BowlMark + (other->id == MaterialItemOnionSlice ? stew::Onion : stew::Mushroom);
        servings = 2;
    } else if (!pumpkin && panel.used == 2 && teaHerb(*other)) {
        const int region = wollay::campTeaRegion(g.m_world, int(panel.spot[0]), int(panel.spot[1]));
        made.category = ItemCategoryConsumable; made.id = static_cast<unsigned char>(wollay::FirstTea + (std::clamp)(region, 0, wollay::TeaCount - 1));
        made.level = level;
        if (other->id == omen::PollenMaterial) made.modifier = wollay::OrchardCupMark;
        servings = 1;
    } else return false;
    out = grouped(panel.slot, panel.used);
    out.result = made;
    out.workstationRequired = WorkstationCampfire;
    return true;
}
// A food recipe this traveler knows whose ingredients are exactly the pot's five (campfire or no station).
bool classicRecipe(GameController &g, Formula &out, int &servings) {
    servings = 1;
    if (!panel.used || !g.m_player || !g.m_player->m_playerData) return false;
    const int level = g.m_player->m_entityData.level;
    bool matched = false;
    for (const auto &known : g.m_player->m_playerData->knownFormulas) {
        if (known.level > level || known.category != ItemCategoryConsumable || cooking::isDish(known)) continue;
        Formula f;
        if (!g.m_world.findFormula(known, f) || f.ingredients.empty() || f.result.level > level) continue;
        if (matched && f.result.level <= out.result.level) continue;
        if (f.workstationRequired != WorkstationCampfire && f.workstationRequired != WorkstationNone) continue;
        std::vector<Item> units;
        for (const auto &line : f.ingredients) for (int q = 0; q < line.quantity && units.size() <= Slots; ++q) units.push_back(line.item);
        if (int(units.size()) != panel.used) continue;
        bool taken[Slots] = {};
        bool all = true;
        for (const auto &want : units) {
            bool found = false;
            for (int k = 0; k < panel.used && !found; ++k)
                if (!taken[k] && sameUnit(want, panel.slot[k])) { taken[k] = true; found = true; }
            if (!found) { all = false; break; }
        }
        if (!all) continue;
        Formula exact = grouped(panel.slot, panel.used);
        exact.result = f.result;
        exact.workstationRequired = f.workstationRequired;
        out = exact;
        matched = true;
    }
    return matched || kettleClassic(g, out, servings);
}
void refreshPreview(GameController &g) {
    auto &p = panel.preview;
    if (!p.dirty) return;
    p = Preview{};
    p.dirty = false;
    if (!panel.used) return;
    if (classicRecipe(g, p.formula, p.servings)) { p.classic = p.known = true; p.result = p.formula.result; return; }
    p.dish = cooking::resolve(panel.slot, panel.used, 1.f);
    p.result = cooking::pack(p.dish, g.m_player ? g.m_player->m_entityData.level : 1);
    p.known = g.m_player && g.m_player->knowsFormula(cooking::recipeKey(p.dish));
}
void add(GameController &g, int index) {
    if (index < 0 || index >= int(panel.bag.size()) || panel.used >= Slots) return;
    if (panel.bag[index].free <= 0) return;
    Item unit = panel.bag[index].item;
    panel.slot[panel.used++] = unit;
    panel.preview.dirty = true;
    panel.made = Item(); panel.full = false;
    g.playSound(field_sound::Bowl, panel.spot, .22f, 1.f + .04f * float(panel.used));
    readBag(g);
}
void removeAt(GameController &g, int k) {
    if (k < 0 || k >= panel.used) return;
    for (int i = k; i + 1 < panel.used; ++i) panel.slot[i] = panel.slot[i + 1];
    panel.slot[--panel.used] = Item();
    panel.preview.dirty = true;
    panel.full = false;
    readBag(g);
}
std::string recordWords(const std::wstring &w) {
    std::string s;
    for (wchar_t c : w) s += c == L'é' ? 'e' : (c < 128 ? char(c) : '?');
    return s;
}
void puff(GameController &g, bool perfect) {
    for (int i = 0; i < 6; ++i) {
        const float a = float(i) * 1.047f + .3f;
        Particle steam{};
        steam.type = ParticleLitCube; steam.age = 0; steam.lifetime = 900 + 90 * i;
        steam.position = panel.spot + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(.25f * std::cos(a), .25f * std::sin(a), .9f));
        steam.velocity = {.18f * std::cos(a), .18f * std::sin(a), 1.1f + .1f * float(i % 3)};
        steam.size = .07f; steam.color = {.92f, .92f, .90f, .55f}; steam.matrix.identity();
        g.m_particles.push_front(steam);
    }
    if (!perfect) return;
    for (int i = 0; i < 10; ++i) {
        const float a = float(i) * .628f;
        Particle glint{};
        glint.type = ParticleGlow; glint.lifetime = 1300 + 40 * i; glint.size = .08f;
        glint.position = panel.spot + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(.4f * std::cos(a), .4f * std::sin(a), 1.f));
        glint.startPosition = glint.position;
        glint.velocity = {-.1f * std::cos(a), -.1f * std::sin(a), .5f + .04f * float(i % 4)};
        glint.color = {1.f, .86f, .42f, 1.f}; glint.matrix.identity();
        g.m_particles.push_back(glint);
    }
}
void cook(GameController &g) {
    if (!pot(g) || !panel.used || !g.m_player || !g.m_player->m_playerData) return;
    const auto now = GetTickCount64();
    if (now - panel.openedAt < 250 || now - panel.cookedAt < 700) return;
    readBag(g);
    for (int k = 0; k < panel.used; ++k) if (freeOf(panel.slot[k]) < 0) return; // the bag changed under the pot
    refreshPreview(g);
    Creature &me = *g.m_player;
    if (panel.preview.classic) {
        // A known recipe: the crafting rules cook it (station, level, Handy's extra, the ladle).
        const Formula &f = panel.preview.formula;
        const Item probe = f.ingredients.front().item;
        const int before = wollay::unitsInBag(me.m_inventory, probe);
        if (me.knowsFormula(f.result)) {
            g.m_craftingFormula = f;
            g.craft();
        }
        if (wollay::unitsInBag(me.m_inventory, probe) >= before) {
            // The crafting rules did not take it (a recipe kept at another level): the pot cooks it itself.
            Item result;
            bool extra = false;
            const auto done = wollay::completeRecipe(g.m_world, me, f, result, extra);
            if (done == wollay::InventoryFull) { panel.full = true; g.playSound(SoundHumanVoice01, me.m_entityData.position, 1.f, 1.f); return; }
            if (done != wollay::Crafted) return;
            g.playSound(field_sound::Ladle, panel.spot, .46f, 1.f);
            g.m_inventoryWidget->updateRows();
            g.m_inventoryWidget->updateScrollButton();
        }
        // The camp stew's second bowl.
        for (int extra = 1; extra < panel.preview.servings; ++extra) wollay::addCraftBonus(me, panel.preview.formula.result);
        panel.made = panel.preview.formula.result;
        panel.madeName = g.m_world.createItemName(panel.made);
        if (panel.preview.servings > 1) panel.madeName += L" (two bowls)";
        panel.madePerfect = panel.madeNew = false;
    } else {
        const float roll = float(std::rand()) / (float(RAND_MAX) + 1.f);
        const cooking::Dish dish = cooking::resolve(panel.slot, panel.used, roll);
        Formula f = grouped(panel.slot, panel.used);
        f.result = cooking::pack(dish, me.m_entityData.level);
        f.workstationRequired = WorkstationCampfire;
        Item result;
        bool extra = false;
        const auto done = wollay::completeRecipe(g.m_world, me, f, result, extra);
        if (done == wollay::InventoryFull) { panel.full = true; g.playSound(SoundHumanVoice01, me.m_entityData.position, 1.f, 1.f); return; }
        if (done != wollay::Crafted) return;
        panel.made = result;
        panel.madeName = cooking::name(dish);
        panel.madePerfect = dish.perfect;
        const Item key = cooking::recipeKey(dish);
        panel.madeNew = !me.knowsFormula(key);
        if (panel.madeNew) {
            me.m_playerData->knownFormulas.push_back(key);
            const auto &p = me.m_entityData.position;
            const std::string words = recordWords(panel.madeName);
            nova::fire(nova::FieldRecord, 0, {&g.m_world, g.m_player, nullptr, &g},
                       {{"record", "cooked"}, {"marks", int((key.modifier & 0xffffffu) ^ (unsigned(key.formulaCategory) << 7)) & 0x7fffffff},
                        {"words", words.c_str()}, {"day", g.m_world.m_day}, {"px", int(p[0])}, {"py", int(p[1])}, {"pz", int(p[2])}});
        }
        skill_tree::practice(me, skill_tree::PracticeCraft, skill_tree::pace::Craft);
        g.playSound(field_sound::Ladle, panel.spot, .46f, dish.form == cooking::Dubious ? .8f : 1.f);
        if (dish.perfect) g.playSound(SoundCraftProc, panel.spot, 1.f, 1.f);
        g.m_inventoryWidget->updateRows();
        g.m_inventoryWidget->updateScrollButton();
    }
    puff(g, panel.madePerfect);
    panel.cookedAt = now;
    panel.full = false;
    // The same five stay in the pot while the bag still holds them; what ran out comes off.
    readBag(g);
    for (int k = panel.used - 1; k >= 0; --k) if (freeOf(panel.slot[k]) < 0) removeAt(g, k);
    panel.preview.dirty = true;
}
}

void open(GameController &g, const plasma::Vector<3, int> &address) {
    const auto *o = g.m_world.object(address);
    if (!o || !g.m_player) return;
    panel = Panel{};
    panel.open = true; panel.address = address; panel.spot = o->position; panel.player = g.m_player->m_id;
    panel.seed = g.m_world.getSeed(); panel.openedAt = GetTickCount64();
    if (g.m_craftingNode) g.m_craftingNode->setVisible(false);
    // A traveler can open a kettle before ever visiting the crafting tab.
    g.updateFormulas();
    readBag(g);
}
void close() { panel.open = false; }
bool isOpen() { return panel.open; }

bool key(GameController &g, unsigned char k) {
    if (!panel.open) return false;
    if (k == VK_ESCAPE) { close(); return true; }
    if (!pot(g)) { close(); return true; }
    readBag(g);
    const int count = int(panel.bag.size());
    if (k == VK_LEFT && count) panel.focus = (panel.focus + count - 1) % count;
    else if (k == VK_RIGHT && count) panel.focus = (panel.focus + 1) % count;
    else if (k == VK_UP && count) panel.focus = (std::max)(0, panel.focus - Columns);
    else if (k == VK_DOWN && count) panel.focus = (std::min)(count - 1, panel.focus + Columns);
    else if (k == VK_RETURN || k == controls::binding("interact")) add(g, panel.focus);
    else if (k == VK_BACK) removeAt(g, panel.used - 1);
    else if (k >= '1' && k <= '5') removeAt(g, k - '1');
    else if (k == 'C') cook(g);
    // Keep the chosen well in view.
    const int row = panel.focus / Columns;
    if (row < panel.scroll) panel.scroll = row;
    if (row >= panel.scroll + Rows) panel.scroll = row - Rows + 1;
    return true; // modal while open
}
bool wheel(GameController &g, int delta) {
    if (!panel.open) return false;
    readBag(g);
    panel.scroll += delta > 0 ? -1 : 1;
    readBag(g);
    return true;
}
bool click(GameController &g) {
    if (!panel.open) return false;
    if (!pot(g)) { close(); return true; }
    if (panel.hoverBag >= 0) { add(g, panel.hoverBag); return true; }
    if (panel.hoverSlot >= 0) { removeAt(g, panel.hoverSlot); return true; }
    if (panel.hoverButton == 0) { cook(g); return true; }
    if (panel.hoverButton == 1) { close(); return true; }
    return true; // modal while open
}

void draw(GameController &g) {
    if (!panel.open) return;
    if (!pot(g)) { close(); return; }
    readBag(g);
    refreshPreview(g);
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    const float k = st.k;
    const float pad = 14.f * k, headerH = float(skin::HeaderHeight) * k;
    const float cell = 48.f * k, gap = 4.f * k;
    const float gridW = Columns * cell + (Columns - 1) * gap, gridH = Rows * cell + (Rows - 1) * gap;
    const float potW = Slots * 46.f * k + (Slots - 1) * 6.f * k;
    float W = pad * 3 + gridW + potW + 8.f * k;
    W = (std::min)(W, float(g.m_windowWidth) - 16.f);
    const float H = headerH + 24.f * k + gridH + 58.f * k;
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f), y = std::floor((std::max)(8.f, (float(g.m_windowHeight) - H) * .52f));
    skin::card(skin::Rect{x, y, W, H}, skin::HeaderHeight, 0);
    const float top = y + headerH + 22.f * k;
    panel.gridX = x + pad; panel.gridY = top; panel.cell = cell;
    const float right = x + pad * 2 + gridW + 8.f * k;
    const float sw = 46.f * k, sgap = 6.f * k;
    panel.slotX = right; panel.slotY = top; panel.slotW = sw; panel.slotGap = sgap;
    const auto pointer = g.m_engine->getPointer();
    (void)pointer;
    panel.hoverBag = panel.hoverSlot = panel.hoverButton = -1;
    // The bag.
    const int count = int(panel.bag.size());
    for (int r = 0; r < Rows; ++r)
        for (int c = 0; c < Columns; ++c) {
            const int index = (panel.scroll + r) * Columns + c;
            const float cx = panel.gridX + c * (cell + gap), cy = panel.gridY + r * (cell + gap);
            const bool has = index < count;
            const bool hover = has && inside(g, cx, cy, cell, cell);
            if (hover) panel.hoverBag = index;
            skin::well(skin::Rect{cx, cy, cell, cell}, hover || (has && index == panel.focus), has ? panel.bag[index].item.rarity : 0,
                       !has || panel.bag[index].free <= 0);
        }
    // The pot's five.
    for (int s = 0; s < Slots; ++s) {
        const float cx = right + s * (sw + sgap);
        const bool hover = s < panel.used && inside(g, cx, top, sw, sw);
        if (hover) panel.hoverSlot = s;
        skin::well(skin::Rect{cx, top, sw, sw}, hover, 0, s >= panel.used);
    }
    // What they make.
    const float dishY = top + sw + 26.f * k, dishWell = 64.f * k;
    skin::arrow(right + potW * .5f, top + sw + 13.f * k, int(7.f * k), 3, panel.used ? skin::pal::accent : skin::alpha(skin::pal::muted, .4f));
    skin::well(skin::Rect{right, dishY, dishWell, dishWell}, false, panel.preview.known ? panel.preview.result.rarity : 0, !panel.used);
    // Buttons.
    panel.cookW = 110.f * k; panel.cookH = 28.f * k; panel.cookX = right; panel.cookY = y + H - pad - panel.cookH;
    panel.closeW = 92.f * k; panel.closeH = 28.f * k; panel.closeX = x + W - pad - panel.closeW; panel.closeY = panel.cookY;
    const bool canCook = panel.used > 0;
    if (inside(g, panel.cookX, panel.cookY, panel.cookW, panel.cookH)) panel.hoverButton = 0;
    if (inside(g, panel.closeX, panel.closeY, panel.closeW, panel.closeH)) panel.hoverButton = 1;
    skin::button(skin::Rect{panel.cookX, panel.cookY, panel.cookW, panel.cookH}, panel.hoverButton == 0 && canCook, false, canCook);
    skin::button(skin::Rect{panel.closeX, panel.closeY, panel.closeW, panel.closeH}, panel.hoverButton == 1, false, false);
    skin::flush(true, true);
    const skin::Color white = skin::pal::ink, muted = skin::pal::muted, gold = skin::pal::gold, label = skin::pal::label;
    skin::text(L"Cooking pot", x + pad, y + 20.f * k, 12.f, white, 0, true, 2.f);
    skin::text(L"Your bag", panel.gridX, top - 7.f * k, 9.f, label, 0, true, 2.f);
    skin::text(L"In the pot", right, top - 7.f * k, 9.f, label, 0, true, 2.f);
    // Counts left to add, at each well's corner.
    for (int r = 0; r < Rows; ++r)
        for (int c = 0; c < Columns; ++c) {
            const int index = (panel.scroll + r) * Columns + c;
            if (index >= count) continue;
            const float cx = panel.gridX + c * (cell + gap), cy = panel.gridY + r * (cell + gap);
            skin::text(std::to_wstring(panel.bag[index].free), cx + cell - 5.f * k, cy + cell - 6.f * k, 9.f,
                       panel.bag[index].free > 0 ? white : muted, 2, true, 2.f);
        }
    if (!count) skin::text(L"Nothing in the bag will cook.", panel.gridX + 6.f * k, panel.gridY + 20.f * k, 10.f, muted, 0, true, 2.f);
    // The pointed-at or chosen thing's name under the bag.
    {
        const int shown = panel.hoverBag >= 0 ? panel.hoverBag : panel.hoverSlot >= 0 ? -2 : panel.focus;
        std::wstring words;
        if (shown >= 0 && shown < count) words = g.m_world.createItemName(panel.bag[shown].item);
        else if (shown == -2) words = g.m_world.createItemName(panel.slot[panel.hoverSlot]) + L"  (take out)";
        if (!words.empty()) skin::text(words, panel.gridX, panel.gridY + gridH + 18.f * k, 10.f, white, 0, true, 2.f);
    }
    // The dish.
    const float tx = right + dishWell + 10.f * k;
    float ty = dishY + 14.f * k;
    const float textRight = x + W - pad;
    auto line = [&](const std::wstring &s, float size, const skin::Color &c) {
        if (s.empty()) return;
        skin::text(s, tx, ty, size, c, 0, true, 2.f);
        ty += (size + 5.f) * k;
    };
    (void)textRight;
    const unsigned long long now = GetTickCount64();
    if (panel.made.category != ItemCategoryNone && now - panel.cookedAt < 2600) {
        line(L"You made", 9.f, label);
        line(panel.madeName, 11.f, panel.madePerfect ? gold : white);
        if (panel.madePerfect) line(L"Cooked to perfection!", 9.f, gold);
        if (panel.madeNew) line(L"A new recipe for the field guide", 9.f, skin::pal::good);
    } else if (panel.full) {
        line(L"No room in the bag for the dish.", 10.f, skin::pal::bad);
    } else if (!panel.used) {
        line(L"Put up to five things in the pot.", 10.f, muted);
        line(L"Anything goes. Some things go better together.", 9.f, muted);
    } else if (panel.preview.classic) {
        line(g.m_world.createItemName(panel.preview.result), 11.f, white);
        const float hp = remedies::healing(panel.preview.result, g.m_player->m_entityData.level);
        if (hp >= 1.f) line(L"HP +" + std::to_wstring(int(hp)), 9.f, skin::pal::good);
        line(L"A recipe you know", 9.f, muted);
    } else if (panel.preview.known) {
        line(cooking::name(panel.preview.dish), 11.f, white);
        const float hp = panel.preview.result.effectValue();
        if (hp >= 1.f) line(L"HP +" + std::to_wstring(int(hp)), 9.f, skin::pal::good);
        const auto &d = panel.preview.dish;
        for (int e = 0; e < 2; ++e) if (d.effect[e]) line(cooking::effectLine(d.effect[e], d.potency[e]), 9.f, skin::pal::good);
        if (d.downside) line(cooking::downsideLine(d.downside, d.severity), 9.f, skin::pal::ember);
        if (d.effect[0] || d.downside) line(L"Lasts " + cooking::durationText(d.duration), 9.f, muted);
    } else {
        line(L"Something new", 11.f, white);
        line(L"Cook it to find out what it is.", 9.f, muted);
    }
    skin::text(L"Cook  C", panel.cookX + panel.cookW * .5f, panel.cookY + panel.cookH * .5f + 4.f * k, 10.f, canCook ? white : muted, 1, true, 2.f);
    skin::text(gamepad::hint(L"Close  Esc",L"Close  B"), panel.closeX + panel.closeW * .5f, panel.closeY + panel.closeH * .5f + 4.f * k, 10.f, white, 1, true, 2.f);
    st.alpha = keepAlpha; st.k = keepK;
    // The things themselves in the wells, turning slowly.
    g.m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0xffffffff, 1.0f, 0);
    g.m_shader->apply();
    g.m_shader->setLight(plasma::Vector<4, float>(1, 1, 1, 1), plasma::Vector<4, float>(.2f, .3f, .4f, 1),
                         plasma::Vector<3, float>(.5f, .4f, -.6f).normalized(), plasma::Vector<4, float>(.4f, .4f, .4f, 1));
    plasma::Vector<4, float> lights[16]; plasma::Vector<3, float> colours[16];
    for (int i = 0; i < 16; ++i) { lights[i] = {0, 0, 0, 0}; colours[i] = {0, 0, 0}; }
    g.m_shader->setPointLights(lights, colours);
    const float spin = float(GetTickCount64() % 12000) * .03f;
    for (int r = 0; r < Rows; ++r)
        for (int c = 0; c < Columns; ++c) {
            const int index = (panel.scroll + r) * Columns + c;
            if (index >= count) continue;
            const float cx = panel.gridX + c * (cell + gap) + cell * .5f, cy = panel.gridY + r * (cell + gap) + cell * .5f;
            const bool spent = panel.bag[index].free <= 0;
            g.m_shader->setMaterialColor(spent ? plasma::Vector<4, float>(.45f, .45f, .45f, 1) : plasma::Vector<4, float>(1, 1, 1, 1));
            const bool turning = index == panel.hoverBag || index == panel.focus;
            g.drawItem(cx, cy, plasma::Vector<3, float>(-110.f, 0.f, turning ? spin : 30.f), .026f * k, &panel.bag[index].item, 0.f);
        }
    g.m_shader->setMaterialColor({1, 1, 1, 1});
    for (int s = 0; s < panel.used; ++s)
        g.drawItem(right + s * (sw + sgap) + sw * .5f, top + sw * .5f, plasma::Vector<3, float>(-110.f, 0.f, spin + 40.f * s), .025f * k,
                   &panel.slot[s], 0.f);
    const bool showMade = panel.made.category != ItemCategoryNone && now - panel.cookedAt < 2600;
    if (showMade || (panel.used && panel.preview.known)) {
        const Item *shown = showMade ? &panel.made : &panel.preview.result;
        // A short hop when it is served.
        const float age = showMade ? float(now - panel.cookedAt) : 9999.f;
        const float hop = age < 400.f ? std::sin(age / 400.f * 3.14159f) * 6.f * k : 0.f;
        g.drawItem(right + dishWell * .5f, dishY + dishWell * .5f - hop, plasma::Vector<3, float>(-110.f, 0.f, spin), .034f * k, shown, 0.f);
    }
}
}
}
