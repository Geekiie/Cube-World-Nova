// PreviewWidget draws item and skill descriptions.
#include "cube/DefaultBlocks.h"
#include "cube/widgets/PreviewWidget.h"
#include "cube/WollayEquipment.h"
#include "cube/GearLevel.h"
#include "cube/WollayControls.h"
#include "cube/TravelRemedies.h"
#include "cube/SmithTempers.h"
#include "cube/StarterKit.h"
#include "cube/SkillTree.h"
#include "cube/WeaponSpirits.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include "cube/CubeShader.h"
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/NovaSkin.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Node.h"
#include "plasma/Transformation.h"
namespace cube {
namespace {
using Color = plasma::Vector<4, float>;
const Color pale(1.f, 1.f, 1.f, 1.f), cyan(.2f, 1.f, 1.f, 1.f), violet(.82f, .63f, 1.f, 1.f);
const Color gain(.45f, 1.f, .45f, 1.f), loss(1.f, .42f, .40f, 1.f), muted(.84f, .88f, .94f, 1.f);

// 2.2.8: the card is laid out at the menus' scale (NovaMenuLayout.h): sizes and wrap widths here
// are 1x; positions are already in screen pixels.
float S() { return skin::state().scale; }
void label(plasma::FontEngine &font, const std::wstring &s, float x, float y, float size,
           const Color &color, int wrapWidth = 0)
{
    const Color shadow(.02f, .03f, .05f, 1.f), clear(0,0,0,0);
    auto flags = wrapWidth ? (1 << plasma::TEXT_WRAP) : plasma::TEXT_FLAGS_NONE;
    auto width = wrapWidth ? float(wrapWidth) * S() : -1.f;
    size *= S();
    font.renderText(L"resource1.dat", s, 0, 2, x, y, size, 2.f * S(), pale.m_elements,
                    shadow.m_elements, clear.m_elements, flags, width, true);
    font.renderText(L"resource1.dat", s, 0, 2, x, y, size, 0, color.m_elements,
                    clear.m_elements, clear.m_elements, flags, width, true);
}

std::wstring number(int tenths, bool sign, bool percent)
{
    std::wostringstream out;
    if (sign && tenths > 0) out << L"+";
    out << std::fixed << std::setprecision(1) << tenths / 10.0;
    if (percent) out << L"%";
    return out.str();
}

// How many lines a wrapped text takes (the font wraps at words; this counts by width).
int lines(const std::wstring &s, float size, float wrap)
{
    const float width = skin::textWidth(s, size);
    return (std::max)(1, (int)std::ceil(width / ((std::max)(40.f, wrap - size) * S())));
}

// The tooltip's type line: the kind of thing it is.
std::wstring kindOf(const Item &item)
{
    switch (item.category) {
    case ItemCategoryWeapon: return item.isTwoHanded() ? L"Two-handed weapon" : L"Weapon";
    case ItemCategoryChest: return L"Chest armor";
    case ItemCategoryHands: return L"Gloves";
    case ItemCategoryFeet: return L"Boots";
    case ItemCategoryShoulder: return L"Shoulder armor";
    case ItemCategoryNeck: return L"Amulet";
    case ItemCategoryRing: return L"Ring";
    case ItemCategoryHeadgear: return L"Headgear";
    case ItemCategoryLamp: return L"Light";
    case ItemCategorySpecial: return L"Special item";
    case ItemCategoryPet: return L"Pet";
    case ItemCategoryPetFood: return L"Pet food";
    case ItemCategoryConsumable: return L"Consumable";
    case ItemCategoryFormula: return L"Recipe";
    case ItemCategoryMaterial: return L"Material";
    case ItemCategoryCube: return L"Cube";
    case ItemCategoryCoin: return L"Coin";
    case ItemCategoryPlatinumCoin: return L"Platinum coin";
    case ItemCategoryQuestItem: return L"Quest item";
    case ItemCategoryManaCube: return L"Mana cube";
    // 2.2.17: Alpha's Leftovers are an unidentified find (a town identifier opens them).
    case ItemCategoryLeftovers: return L"Unidentified find";
    case ItemCategoryBeak: case ItemCategoryPainting: case ItemCategoryVase:
    case ItemCategoryCandle: return L"Curio";
    default: return L"Item";
    }
}
bool wearable(const Item &item)
{
    switch (item.category) {
    case ItemCategoryWeapon: case ItemCategoryChest: case ItemCategoryHands: case ItemCategoryFeet:
    case ItemCategoryShoulder: case ItemCategoryNeck: case ItemCategoryRing: case ItemCategoryHeadgear:
    case ItemCategoryLamp: return true;
    default: return false;
    }
}
std::wstring typeLine(const Item &item)
{
    if (wearable(item) || item.rarity > ItemRarityWhite)
        return std::wstring(skin::rarityName(item.rarity)) + L" " + kindOf(item);
    return kindOf(item);
}
std::wstring titleOf(GameController &game, const Item &item)
{
    // Patch 752: the name alone; the level a piece asks has a line of its own under the type line.
    return game.m_world.createItemName(item);
}

// A gear piece's block: (with a title) its name in its colour and its type line; a reserved
// drop's owner; the classes or level it needs; its main stat (12 px, cyan) and the rest (9 px,
// violet), each against the equipped pieces (green gains, red losses); a smith's lines. Returns
// the y under the block.
float equipmentPanel(GameController &game, plasma::FontEngine &font, const Item &item,
                     const std::list<Item *> &equipped, const char *reserved,
                     float x, float y, bool candidate, bool compact, bool titled)
{
    const int width = candidate ? 272 : 222;
    if (titled) {
        const std::wstring title = titleOf(game, item);
        label(font, title, x, y, compact ? 9.f : 10.f, item.textColor(), width);
        y += ((compact ? 11.f : 13.f) * float(lines(title, compact ? 9.f : 10.f, float(width))) + 2.f) * S();
        label(font, typeLine(item), x, y, 8.f, muted);
        // Patch 752: a worn piece's level under its type (the header's line on the hovered card).
        y += 11.f * S();
        const auto tone = gear_level::tone(item, *game.m_player);
        label(font, L"Level " + std::to_wstring(int(item.level)), x, y, 8.f,
              gear_level::tooHigh(item, *game.m_player) ? Color(tone.r, tone.g, tone.b, 1.f) : muted);
        y += 15.f * S();
    }
    if (reserved) {
        std::wstring owner;
        for (int i = 0; i < 15 && reserved[i]; ++i) owner.push_back(static_cast<unsigned char>(reserved[i]));
        label(font, L"Reserved for " + owner, x, y, 9.f, pale);
        y += 14.f * S();
    }
    const bool canUse = item.fitsClass(game.m_player->m_entityData.classType);
    if (!canUse || (item.flags & (1 << ItemFlagAdapted))) {
        std::wstring use;
        if (!canUse) {
            // 2.2.11: the runekeeper is no longer a class a traveler can choose; it is not named.
            const wchar_t *classes[] = {L"Warrior ", L"Ranger ", L"Mage ", L"Rogue "};
            const int types[] = {ClassWarrior, ClassRanger, ClassMage, ClassRogue};
            for (int n = 0; n < 4; ++n) if (item.fitsClass(types[n])) use += classes[n];
        }
        if (item.flags & (1 << ItemFlagAdapted)) use += L"(adapted)";
        label(font, use, x, y, 8.f, canUse ? pale : loss, width);
        y += 14.f * S();
    }
    const wchar_t *names[] = {L"Damage", L"Armor", L"Resistance", L"HP", L"Haste", L"Critical", L"Regen"};
    const auto main = wollay::mainGearStat(item);
    if (equipped.size() == 2) {
        label(font, L"Worn 1", x + 145 * S(), y, 8.f, muted);
        label(font, L"Worn 2", x + 209 * S(), y, 8.f, muted);
        y += 12.f * S();
    }
    for (int i = -1; i < wollay::GearStatCount; ++i) {
        auto stat = i == -1 ? main : static_cast<wollay::GearStat>(i);
        if (i >= 0 && stat == main) continue;
        const int value = wollay::gearTenths(item, stat);
        bool visible = value != 0;
        for (auto other : equipped) visible |= wollay::gearTenths(*other, stat) != 0;
        if (!visible) continue;
        const bool percent = stat == wollay::Haste || stat == wollay::Critical;
        const bool lead = i == -1;
        if (lead) y += (compact ? 2.f : 6.f) * S();
        auto line = std::wstring(names[stat]) + L" " + number(value, false, percent);
        label(font, line, x, y, compact ? 8.f : (lead ? 12.f : 10.f), lead ? Color(.55f, 1.f, 1.f, 1.f) : Color(.88f, .76f, 1.f, 1.f));
        float dx = x + 145.f * S();
        for (auto other : equipped) {
            const int actual = wollay::gearTenths(*other, stat);
            label(font, number(actual, false, percent), dx, y, 9.f, actual == value ? muted : actual > value ? gain : loss);
            dx += 64.f * S();
        }
        y += (compact ? 11.f : (lead ? 18.f : 14.f)) * S();
    }
    // A smith's temper on the piece, and the terms of a forge row at a smith's counter.
    for (const auto &words : smithy::lines(game, item)) {
        label(font, words, x, y, 8.f, Color(1.f, .82f, .52f, 1.f), width);
        y += 12.f * S() * float((words.size() + 63) / 64);
    }
    // 2.2.39: a kindred weapon's spirit, as far as it has woken (WeaponSpirits.h), in its own colour once
    // it has given its name.
    if (spirits::kindred(item)) {
        const auto &sp = spirits::spirit(spirits::identity(item));
        const Color voice = spirits::stage(item) >= 2 ? Color(.55f + .45f * sp.r, .55f + .45f * sp.g, .55f + .45f * sp.b, 1.f) : muted;
        for (const auto &words : spirits::lines(item)) {
            label(font, words, x, y, 8.f, voice, width);
            y += 12.f * S() * float(lines(words, 8.f, float(width)));
        }
    }
    // 2.2.11: a starting piece's line of plain description, on the hovered card only.
    if (candidate) {
        if (const wchar_t *lore = starter::lore(item)) {
            y += 4.f * S();
            label(font, lore, x, y, 8.f, pale, width);
            y += 12.f * S() * float(lines(lore, 8.f, float(width)));
        }
    }
    // Tooltips describe; the weapon-art key is listed in the key guide and controls editor.
    return y;
}

// A price line: the words at the left, the amount in coins at the right.
void priceLine(plasma::FontEngine &font, const wchar_t *words, int copper, float x, float y, float right,
               const Color &tone)
{
    label(font, words, x, y, 9.f, tone);
    skin::coins(copper, right, y, 10.f, false, false);
}
}

PreviewWidget::PreviewWidget(plasma::Engine *engine, plasma::Node *node, GameController *game)
    : Widget(engine, node),
      m_item(0),
      m_itemInfoFlag(false),
      m_skill(-1),
      m_skillLevel(0),
      m_specialization(-1),
      m_game(game)
{}

// The item card (2.2.6), in pixels from the card's top-left corner (its pivot):
// - the header: the name (10 px, in the item's text colour, wrapped at 206) from y 24; under it
//   the type line ("Rare Two-handed weapon", 8 px muted) and, for gear, the level it asks
//   ("Requires Level 3", in the level colours against the player's); at the right a 56-pixel showcase well with the item turning;
//   a rule in the rarity colour closes the header (the skin's);
// - the body: gear's stat block (main stat first, the rest under it, each against what is worn);
//   anything else's description (GameController::writeItemInfo, without its name);
// - the foot: the price while a vendor's offer is hovered, or what it sells for while trading;
// - beside it, the "Equipped" card: each worn piece of the kind with its name, type and stats.
// The cards are the skin's (NovaSkin.h, sized to m_cardHeight and m_compareHeight). Without an
// item, the hovered skill's or specialization's text.
void PreviewWidget::draw()
{
    m_node->findNode(L"star1")->setVisible(false);
    m_node->findNode(L"star2")->setVisible(false);
    m_node->findNode(L"star3")->setVisible(false);
    m_node->findNode(L"star4")->setVisible(false);
    skin::useEngine(m_engine);
    if (!m_item) {
        m_cardHeight = m_headerHeight = m_compareHeight = 0.f;
        m_showcase[2] = 0.f;
        if (m_specialization >= 0) {
            plasma::Vector<2, float> pivot = m_node->transformation()->m_pivot.value();
            m_engine->beginTextDrawing(m_node);
            m_game->writeSpecializationInfo(m_game->m_player->m_entityData.classType, m_specialization,
                                            (int)(pivot[0] + 14.0f * S()), (int)(pivot[1] + 25.0f * S()), S(), (int)(275 * S()));
            m_engine->endTextDrawing(m_node);
        }
        if (m_skill >= 0) {
            plasma::Vector<2, float> pivot = m_node->transformation()->m_pivot.value();
            m_engine->beginTextDrawing(m_node);
            m_game->writeSkillInfo(m_skill, m_skillLevel, (int)(pivot[0] + 14.0f * S()), (int)(pivot[1] + 25.0f * S()), S(),
                                   (int)(275 * S()));
            m_engine->endTextDrawing(m_node);
        }
        return;
    }
    auto &font = *m_engine->getFontEngine();
    const plasma::Vector<2, float> pivot = m_node->transformation()->m_pivot.value();
    const plasma::Vector<2, float> corner = m_node->m_matrix.transform(pivot);
    const float k = S();
    const float x = pivot[0] + 14.f * k, right = pivot[0] + 286.f * k;

    // The header.
    std::wstring title = titleOf(*m_game, *m_item);
    if (m_item->category == ItemCategoryPetFood)
        title = L"Pet food: " + title;
    const int titleLines = lines(title, 11.f, 206.f);
    label(font, title, x, pivot[1] + 24.f * k, 11.f, m_item->textColor(), 206);
    float y = pivot[1] + (24.f + 15.f * float(titleLines - 1) + 16.f) * k;
    label(font, typeLine(*m_item), x, y, 9.f, muted);
    // Patch 752: gear names the level it asks, in the level colours (red four or more above the player, orange
    // one to three above, blue at the player's level down to three below, white under that). Any other levelled
    // thing states its level in the body (GameController::writeItemInfo).
    if (m_item->scalesWithLevel() && wollay::comparesEquipment(*m_item)) {
        y += 14.f * k;
        const auto tone = gear_level::tone(*m_item, *m_game->m_player);
        label(font, gear_level::line(*m_item), x, y, 9.f, Color(tone.r, tone.g, tone.b, 1.f));
    }
    // The regions are kept at 1x (the skin multiplies them by the scale).
    const float header = (std::max)(70.f, (y - pivot[1]) / k + 14.f);
    m_headerHeight = header;
    m_showcase[0] = 230.f;
    m_showcase[1] = 8.f;
    m_showcase[2] = 56.f;
    m_showcase[3] = 56.f;

    // The model in its showcase, and the worn pieces' models on the Equipped card.
    const bool gear = wollay::comparesEquipment(*m_item);
    if (m_game->m_world.m_spriteManager.itemSprite(m_item)) {
        m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
        m_game->m_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESS);
        plasma::Vector<4, float> lightPositions[PointLightSourceCount];
        plasma::Vector<3, float> lightColors[PointLightSourceCount];
        for (int i = 0; i < PointLightSourceCount; i++) {
            lightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
            lightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        }
        m_game->m_shader->apply();
        m_game->m_shader->setPointLights(lightPositions, lightColors);
        m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        const float scale = (m_item->category == ItemCategoryRing ? 0.03f : 0.04f) * k;
        m_game->drawItem(corner[0] + (m_showcase[0] + 28.f) * k, corner[1] + (m_showcase[1] + 28.f) * k, m_game->m_previewRotation,
                         scale, m_item, -0.05f);
    }
    m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);

    // The body.
    y = pivot[1] + (header + 16.f) * k;
    bool known = false;
    if (gear) {
        const auto *drop = m_game->m_hoveredGroundItem[0] >= 0 ? m_game->m_world.item(m_game->m_hoveredGroundItem) : nullptr;
        const char *reserved = drop && &drop->item == m_item && drop->reservationMs > 0 ? drop->reservedName : nullptr;
        y = equipmentPanel(*m_game, font, *m_item, m_equippedItems, reserved, x, y, true, false, false);
        known = true;
    } else {
        // writeItemInfo writes its first line 30 pixels under the y it is given.
        m_game->writeItemInfo(m_item, (int)x, (int)(y - 26.f * k), k, (int)(272 * k), false, true, false);
    }

    // The foot: what it costs at the vendor, or what it would sell for.
    const bool offer = m_game->hasHoveredTradeItem();
    const bool selling = !offer && m_game->m_tradePanel && m_game->m_tradePanel->isVisible() &&
                         m_game->getHoveredSlot()[0] >= 0;
    if (offer || selling) {
        const float footY = known ? y + 12.f * k : pivot[1] + 282.f * k;
        skin::divider(x, footY - 15.f * k, right - x, skin::rgba(.60f, .68f, .82f, .45f));
        skin::flush(false);
        if (offer) {
            const int price = m_game->vendorQuote(m_item);
            const bool afford = m_game->m_player->m_inventory.m_copperBalance >= price;
            priceLine(font, afford ? L"Price" : L"Price (not enough coins)", price, x, footY, right, afford ? muted : loss);
        } else {
            // 2.2.18: Silver Tongue and friends (SkillTree.h sellPrice; never more than it was bought for).
            priceLine(font, L"Sells for", skill_tree::sellPrice(*m_game->m_player, *m_item, m_item->price()), x, footY, right, gain);
        }
        y = footY + 4.f * k;
    }
    // Gear's card ends under its last line; a description's length is not known here, so the
    // others keep the shape's 300 pixels.
    m_cardHeight = known ? (std::max)(110.f, (y - pivot[1]) / k + 12.f) : 300.f;

    // The Equipped card: each worn piece of the kind.
    m_compareHeight = 0.f;
    if (!m_equippedItems.empty()) {
        const float left = pivot[0] - 239.f * k;
        float top = pivot[1] + 19.f * k;
        label(font, L"Equipped", left, top, 9.f, muted);
        top += 19.f * k;
        const bool compact = m_equippedItems.size() > 1;
        if (gear) {
            for (auto worn : m_equippedItems) {
                top = equipmentPanel(*m_game, font, *worn, {}, nullptr, left, top, false, compact, true) + 10.f * k;
            }
            m_compareHeight = (std::max)(80.f, (top - pivot[1]) / k);
        } else {
            for (auto worn : m_equippedItems) {
                m_game->writeItemInfo(worn, (int)left, (int)top, k, (int)(222 * k), true, true, m_itemInfoFlag);
                top += 120.f * k;
            }
            m_compareHeight = 300.f;
        }
    }
}
}
