// VoxelWidget: the customization bench (Alpha's spirit-cube editor, StaticObjectCustomizationBench).
// 2.2.15 (CustomizationBench.h): Nova's slate skin at the menus' scale; the piece turns (middle drag,
// or a drag on the empty view, or the arrows) and zooms (wheel); a palette of every cube the
// traveler owns for it, spirit cubes too strong for the piece shown locked with the reason; the
// piece's stats and its set elements beside it, with the change a placement would make; undo for
// this visit (Backspace), a voxel grid behind it, and at a market town's bench Alpha's adaption on a
// second tab. The item record, the set rules (Item::addSpirit and the power window) and the costs
// stay Alpha's.
//
// Patch 759 (the player, 2026-12-12: "The text for the weapon customizer also doesn't go properly in the
// bounding boxes. Also, remove the mirror mode, and make it so I can take cubes off of weapons and get them
// back in my inventory."): every text is cut to its box by the font's own measure, the mirror is gone, and a
// set cube picked up off the piece goes back into the bag (Take off, a click on the tray, or a click off the
// panel) where it used to break.
#include "cube/widgets/VoxelWidget.h"
#include "../BenchWork.h"
#include "../Inlay.h"
#include "cube/SmithTempers.h"
#include "cube/Gamepad.h" // 2.2.224
#include "cube/DefaultBlocks.h"
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/CubeShader.h"
#include "cube/ItemIds.h"
#include "cube/SoundIds.h"
#include "cube/StatCurves.h"
#include "cube/NovaSkin.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Language.h"
#include "plasma/Node.h"
#include "plasma/Transformation.h"
#include <windows.h>
#include <math.h>
#include <algorithm>
#include <sstream>
namespace cube {

namespace {
// The panel's 1x layout (NovaMenuLayout sizes the panel at the menus' scale k).
constexpr float Header = 30.f, ViewSide = 262.f, CellPitch = 41.f, CellSide = 37.f;
constexpr int CellsPerRow = 10;
constexpr unsigned long long NoticeMs = 3800;

std::wstring oneDecimal(float v)
{
    std::wstringstream s;
    s.setf(std::ios::fixed);
    s.precision(1);
    s << v;
    return s.str();
}
// The headline stat a piece shows: damage for a weapon, armour for worn plate.
float headline(const Item &i) { return i.category == ItemCategoryWeapon ? i.weaponDamage() : i.armor(); }
const wchar_t *headlineName(const Item &i) { return i.category == ItemCategoryWeapon ? L"Damage" : L"Armour"; }
skin::Color elementInk(int material)
{
    const plasma::Vector<4, float> c = materialColor(material, plasma::Vector<4, float>(1.f, 1.f, 1.f, 1.f), 0.f);
    return skin::rgba((std::min)(1.f, c[0] * .7f + .3f), (std::min)(1.f, c[1] * .7f + .3f), (std::min)(1.f, c[2] * .7f + .3f));
}
// Patch 759: text cut into lines no wider than width, measured by the font itself (with the dark stroke)
// in the player's language; most > 0 keeps that many lines, the last ending in "...".
std::vector<std::wstring> lines(const std::wstring &s, float size, float width, std::size_t most = 0)
{
    if (s.empty()) return {};
    return plasma::lang::wrap(plasma::lang::plain(s), width,
                              [size](const std::wstring &row) { return skin::textWidth(row, size) + 4.f * skin::K(); }, most);
}
float lineStep(float size) { return (size + 4.f) * skin::K(); }
// How many lines from the baseline y fit above bottom (one at least).
std::size_t room(float y, float bottom, float size)
{
    return std::size_t((std::max)(1.f, std::floor((bottom - y - 4.f * skin::K()) / lineStep(size)) + 1.f));
}
// Wrapped text in the widget's own space, with the skin's dark stroke: the first line's baseline at y
// (align as skin::text). Returns the baseline of the line after the last.
float wrapped(const std::wstring &s, float x, float y, float size, const skin::Color &ink, float width, std::size_t most = 0,
              int align = 0)
{
    for (const auto &row : lines(s, size, width, most)) {
        skin::text(row, x, y, size, ink, align, false, 2.f);
        y += lineStep(size);
    }
    return y;
}
// One line of text kept inside width: a size smaller when it would run over, else cut with "...".
void fitted(const std::wstring &s, float x, float y, float size, const skin::Color &ink, float width, int align = 0)
{
    if (s.empty()) return;
    float shown = size;
    while (shown > 7.f && skin::textWidth(s, shown) + 4.f * skin::K() > width) shown -= .5f;
    const auto rows = lines(s, shown, width, 1);
    if (!rows.empty()) skin::text(rows.front(), x, y, shown, ink, align, false, 2.f);
}
}

// The editor turns the item 90 degrees about z and -90 about x at first; its cube sprite is a
// single white voxel.
VoxelWidget::VoxelWidget(plasma::Engine *engine, plasma::Node *node, GameController *game)
    : Widget(engine, node),
      m_item(0),
      m_rotation(-90.0f, 0.0f, 90.0f),
      m_selectedUpgradeIndex(-1),
      m_game(game),
      m_voxelPlacementPosition(0, 0, 0),
      m_pointerOnVoxel(false),
      m_hoveredUpgradeIndex(-1),
      m_holdingPlacedUpgrade(false),
      m_upgradePickupLocation(0, 0, 0),
      m_upgradePickupMaterial(0),
      m_upgradePickupLevel(0),
      m_voxelSprite(game->m_device, false),
      m_benchTag(0),
      m_tab(TabCubes),
      m_zoom(1.f),
      m_grid(true),
      m_turning(false),
      m_pressedView(false),
      m_nextGroup(1),
      m_noticeWarn(false),
      m_noticeUntil(0),
      m_face(0, 0, 0)
{
    m_voxelSprite.resize(1, 1, 1);
    m_voxelSprite.voxel(0, 0, 0) = plasma::Vector<3, unsigned char>(255, 255, 255);
    m_voxelSprite.updateMesh();
}

void VoxelWidget::open(int benchTag)
{
    m_benchTag = benchTag;
    m_tab = TabInfuse;
    clearPiece();
    m_notice.clear();
    m_turning = false;
}

void VoxelWidget::clearPiece()
{
    m_item = 0;
    m_piece = {};
    resetInlay();
    m_trayPage=0;m_hoveredUpgradeIndex=-1;
    m_steps.clear();
    cancelUpgrade();
}

void VoxelWidget::notice(const std::wstring &text, bool warn)
{
    m_notice = text;
    m_noticeWarn = warn;
    m_noticeUntil = GetTickCount64() + NoticeMs;
}

// The piece from its slot, if the slot still holds it (an item moved, sold or swapped in the
// meantime clears the bench rather than working on whatever took its place).
Item *VoxelWidget::resolve()
{
    Item *found = m_piece.resolve(m_game->m_player);
    if (!found && m_piece.active())
        clearPiece();
    m_item = found;
    return found;
}

bool VoxelWidget::offer(int tab, int index, Item *equipped)
{
    Creature *player = m_game->m_player;
    if (!player) return false;
    Item *item = equipped;
    if (!item) {
        std::vector<std::vector<ItemStack>> &tabs = player->m_inventory.m_inventoryTabs;
        if (tab < 0 || tab >= (int)tabs.size() || index < 0 || index >= (int)tabs[tab].size() || !tabs[tab][index].quantity)
            return false;
        item = &tabs[tab][index].item;
    }
    const wchar_t *why = 0;
    if(m_tab==TabInfuse) {
        if(!smithy::workable(*item))why=L"Choose a weapon, armour, jewellery or lamp.";
        else if(item->category==ItemCategoryWeapon)why=bench::refusal(*item,m_game->m_world.m_spriteManager.itemSprite(item)!=nullptr);
    } else if (m_tab == TabAdapt)
        why = bench::adaptable(*item) ? 0 : L"Only weapons, armour, amulets and rings are adapted.";
    else
        why = bench::refusal(*item, m_game->m_world.m_spriteManager.itemSprite(item) != 0);
    if (why) {
        notice(why, true);
        m_game->playSound(SoundHumanVoice01, m_game->m_player->m_entityData.position, 1.0f, 1.0f);
        return false;
    }
    if (resolve() != item) {
        clearPiece();
        if(!m_piece.take(*player,tab,index,equipped))return false;
        m_item = item;
        m_zoom = 1.f;
    }
    cancelUpgrade();
    return true;
}

bool VoxelWidget::spiritAt(const plasma::Vector<3, int> &p, int *index) const
{
    if (!m_item) return false;
    const plasma::Vector<3, signed char> at((signed char)p[0], (signed char)p[1], (signed char)p[2]);
    const Item *piece=m_laying?&m_draft:m_item;
    for (int i = 0; i < piece->spiritCount && i < Item::SpiritCapacity; i++) {
        if (!(piece->spirits[i].position != at)) {
            if (index) *index = i;
            return true;
        }
    }
    return false;
}

bool VoxelWidget::solidAt(Sprite *sprite, const plasma::Vector<3, int> &p) const
{
    return sprite && !sprite->isEmpty(&sprite->voxel(p[0], p[1], p[2]), false);
}

// The first owned stack of a palette entry (Alpha's rule: category, id, material and power).
ItemStack *VoxelWidget::ownedStack(const Item &kind)
{
    Creature *player = m_game->m_player;
    if (!player) return 0;
    for (auto &tab : player->m_inventory.m_inventoryTabs) {
        for (auto &stack : tab) {
            if (stack.quantity > 0 && stack.item == kind)
                return &stack;
        }
    }
    return 0;
}

// Sets one cube of the selected entry at the cell, using one up from the bag.
bool VoxelWidget::setCube(const plasma::Vector<3, int> &at, int group)
{
    if (!m_item || m_selectedUpgradeIndex < 0 || m_selectedUpgradeIndex >= (int)m_availableCustomizations.size())
        return false;
    if (m_item->spiritCount >= m_item->maxSpiritCount() || spiritAt(at)) return false;
    if (at[0] < -120 || at[0] > 120 || at[1] < -120 || at[1] > 120 || at[2] < -120 || at[2] > 120) return false;
    ItemStack *stack = ownedStack(m_availableCustomizations[m_selectedUpgradeIndex].item);
    if (!stack) return false;
    Step step;
    step.kind = StepPlace;
    step.group = group;
    step.at = at;
    step.material = stack->item.material;
    step.level = stack->item.level;
    step.refund = stack->item;
    m_item->addSpirit(at[0], at[1], at[2], stack->item.material, stack->item.level);
    stack->removeOne();
    m_piece.expected=*m_item;
    m_steps.push_back(step);
    return true;
}

void VoxelWidget::undo()
{
    Creature *player = m_game->m_player;
    if (!resolve() || !player || m_steps.empty()) {
        notice(L"Nothing to undo.", false);
        return;
    }
    const int group = m_steps.back().group;
    std::vector<Item> refunds;
    bool spent = false;
    while (!m_steps.empty() && m_steps.back().group == group) {
        const Step s = m_steps.back();
        m_steps.pop_back();
        switch (s.kind) {
        case StepPlace:
            m_item->removeSpirit(s.at[0], s.at[1], s.at[2]);
            refunds.push_back(s.refund);
            break;
        case StepMove:
            m_item->removeSpirit(s.at[0], s.at[1], s.at[2]);
            m_item->addSpirit(s.from[0], s.from[1], s.from[2], s.material, s.level);
            break;
        case StepKnock:
            // Patch 759: a cube taken off went into the bag; it goes back on only if the bag still holds one.
            if (ItemStack *stack = ownedStack(s.refund)) {
                stack->removeOne();
                m_item->addSpirit(s.at[0], s.at[1], s.at[2], s.material, s.level);
            } else {
                spent = true;
            }
            break;
        }
    }
    m_piece.expected=*m_item;
    for(const auto &refund:refunds)player->m_inventory.add(refund);
    if (spent) notice(L"That cube is no longer in the bag.", true);
    resolve();
    m_holdingPlacedUpgrade = false;
    m_game->playSound(SoundDrop, player->m_entityData.position, .5f, .8f);
}

void VoxelWidget::adapt()
{
    Creature *player = m_game->m_player;
    Item *item = resolve();
    if (!player || !item) return;
    const int level = player->m_entityData.level;
    if (const wchar_t *why = bench::adaptRefusal(*item, level)) {
        notice(why, true);
        return;
    }
    const int cost = bench::adaptionCost(*item, level);
    if (player->m_inventory.m_platinumCoins < cost) {
        notice(L"Not enough platinum: " + std::to_wstring(cost) + L" needed.", true);
        return;
    }
    // Alpha's Adapt button (GameController handleButtonUp): the owner's level and the adapted flag.
    if(!bench::fit(*item,level,player->m_inventory.m_platinumCoins))return;
    m_piece.expected=*item;
    notice(L"Adapted to level " + std::to_wstring(level) + L".", false);
    m_game->playSound(SoundUpgrade2, player->m_entityData.position, 1.0f, 1.0f);
}

// Patch 759: the bag's own item for a cube set on a piece: a spirit as the elites carry them (blue), a
// cube of metal as the smith makes it (white), at the cube's level.
static Item benchCubeItem(int material, int level)
{
    Item cube;
    cube.category = ItemCategoryMaterial;
    cube.id = bench::element(material) >= 0 ? MaterialItemSpirit : MaterialItemCube;
    cube.material = (unsigned char)material;
    cube.level = (short)(std::max)(1, level);
    cube.rarity = cube.id == MaterialItemSpirit ? ItemRarityBlue : ItemRarityWhite;
    return cube;
}

// Patch 759: the held set cube comes off the piece and goes back into the bag (undone by Undo while the
// bag still holds it).
bool VoxelWidget::takeOff()
{
    Item *item = resolve();
    Creature *player = m_game->m_player;
    if (!item || !player || !m_holdingPlacedUpgrade || !spiritAt(m_upgradePickupLocation)) {
        m_holdingPlacedUpgrade = false;
        return false;
    }
    if(inlay::set(m_upgradePickupMaterial,m_upgradePickupLevel)) {
        m_holdingPlacedUpgrade=false;
        notice(L"Inlays stay on the piece. Pick one up to move it.",false);
        return true;
    }
    Step step;
    step.kind = StepKnock;
    step.group = m_nextGroup++;
    step.at = m_upgradePickupLocation;
    step.material = m_upgradePickupMaterial;
    step.level = m_upgradePickupLevel;
    step.refund = benchCubeItem(m_upgradePickupMaterial, m_upgradePickupLevel);
    item->removeSpirit(m_upgradePickupLocation[0], m_upgradePickupLocation[1], m_upgradePickupLocation[2]);
    m_piece.expected = *item;
    m_steps.push_back(step);
    player->m_inventory.add(step.refund);
    resolve();
    m_holdingPlacedUpgrade = false;
    notice(m_game->m_world.createItemName(step.refund) + L" went back into the bag.", false);
    m_game->playSound(SoundDrop, player->m_entityData.position, .5f, 1.1f);
    return true;
}

// A click on the item's model: with an upgrade selected, a cube of it is set at the free cell in
// front of the face under the pointer; a held cube is moved there; otherwise the set cube there is
// picked up.
void VoxelWidget::placeUpgrade(int, int)
{
    Item *item = resolve();
    if (!item || !m_pointerOnVoxel) return;
    Sprite *sprite = m_game->m_world.m_spriteManager.itemSprite(item);
    Creature *player = m_game->m_player;
    const plasma::Vector<3, int> target = m_voxelPlacementPosition;
    if (m_selectedUpgradeIndex >= 0 && m_selectedUpgradeIndex < (int)m_availableCustomizations.size()) {
        if (m_selectedUpgradeIndex >= (int)m_fits.size() || !m_fits[m_selectedUpgradeIndex]) return;
        if (solidAt(sprite, target) || spiritAt(target)) return;
        if (item->spiritCount >= item->maxSpiritCount()) {
            notice(L"No room for another cube (" + std::to_wstring(item->spiritCount) + L"/" +
                       std::to_wstring(item->maxSpiritCount()) + L" set).",
                   true);
            return;
        }
        if (!setCube(target, m_nextGroup++)) {
            notice(L"None of those cubes left.", true);
            return;
        }
        if (player) m_game->playSound(SoundBlock, player->m_entityData.position, .45f, 1.5f);
    } else if (m_holdingPlacedUpgrade) {
        if (target == m_upgradePickupLocation) {
            m_holdingPlacedUpgrade = false;
            return;
        }
        if (solidAt(sprite, target) || spiritAt(target)) return;
        Step step;
        step.kind = StepMove;
        step.group = m_nextGroup++;
        step.at = target;
        step.from = m_upgradePickupLocation;
        step.material = m_upgradePickupMaterial;
        step.level = m_upgradePickupLevel;
        item->removeSpirit(m_upgradePickupLocation[0], m_upgradePickupLocation[1], m_upgradePickupLocation[2]);
        item->addSpirit(target[0], target[1], target[2], m_upgradePickupMaterial, m_upgradePickupLevel);
        m_piece.expected=*item;
        m_steps.push_back(step);
        m_holdingPlacedUpgrade = false;
        if (player) m_game->playSound(SoundBlock, player->m_entityData.position, .45f, 1.3f);
    } else {
        int index = -1;
        if (spiritAt(target, &index)) {
            m_holdingPlacedUpgrade = true;
            m_upgradePickupMaterial = item->spirits[index].material;
            m_upgradePickupLevel = item->spirits[index].level;
            m_upgradePickupLocation = target;
        }
    }
}

bool VoxelWidget::press()
{
    if (!m_game->m_player) return false;
    const plasma::Vector<2, float> p = getPointerOffset();
    const bool overPanel = p[0] >= 0.f && p[1] >= 0.f && p[0] < viewWidth() && p[1] < getViewHeight();
    Item *item = resolve();
    if (overPanel) {
        for (int t = 0; t < 3; ++t) {
            if (!m_tabs[t].in(p) || t == m_tab) continue;
            m_tab = t;
            resetInlay();
            if (item && (t == TabInfuse ? !smithy::workable(*item) : t == TabAdapt ? !bench::adaptable(*item)
                                       : bench::refusal(*item, m_game->m_world.m_spriteManager.itemSprite(item) != 0) != 0))
                clearPiece();
            m_steps.clear();
            cancelUpgrade();
            return true;
        }
    }
    if(m_tab==TabInfuse)return overPanel && pressInfuse(p);
    if (m_tab == TabAdapt) {
        if (overPanel && m_adaptButton.in(p)) adapt();
        return overPanel;
    }
    if (overPanel) {
        if(m_pageTurn[0].in(p))return turnTray(-1);
        if(m_pageTurn[1].in(p))return turnTray(1);
        for (int b = 0; b < 4; ++b) {
            if (!m_buttons[b].in(p)) continue;
            switch (b) {
            case 0: undo(); break;
            case 1:
                if (!takeOff())
                    notice(gamepad::hint(L"Click a set cube on the piece first, then Take off.",
                                         L"Pick a set cube up off the piece with A first, then Take off."), false);
                break;
            case 2: m_grid = !m_grid; break;
            default: m_rotation = plasma::Vector<3, float>(-90.0f, 0.0f, 90.0f); m_zoom = 1.f; break;
            }
            return true;
        }
    }
    // Patch 759: a held set cube let go of over the tray goes back into the bag.
    if (overPanel && m_holdingPlacedUpgrade && m_tray.in(p)) {
        takeOff();
        return true;
    }
    if (m_hoveredUpgradeIndex >= 0) {
        if (m_hoveredUpgradeIndex < (int)m_fits.size() && !m_fits[m_hoveredUpgradeIndex]) {
            if (!item) notice(L"A weapon goes on the bench first.", false);
            else notice(L"This piece takes spirits of level " + std::to_wstring(bench::lowestSpiritLevel(*item)) +
                            L" to " + std::to_wstring((std::max)(1, int(item->level))) + L".",
                        true);
            m_selectedUpgradeIndex = -1;
        } else {
            selectUpgrade();
        }
        m_holdingPlacedUpgrade = false;
        return true;
    }
    if (overPanel && m_view.in(p) && item) {
        if (m_pointerOnVoxel) {
            placeUpgrade(0, 0);
        } else if (m_holdingPlacedUpgrade) {
            m_holdingPlacedUpgrade = false; // back where it was
        } else {
            m_turning = true;
        }
        return true;
    }
    if (!overPanel) {
        // Alpha: a held cube let go of off the panel, over nothing, was knocked off the piece and broke.
        // Patch 759: let go of anywhere off the panel (the bag too), it goes back into the bag (Backspace
        // puts it back on); any other click elsewhere lets go of the selection.
        if (m_holdingPlacedUpgrade && item) takeOff();
        m_selectedUpgradeIndex = -1;
        m_holdingPlacedUpgrade = false;
    }
    return overPanel;
}

void VoxelWidget::release() { m_turning = false; }

void VoxelWidget::turn(float dx, float dy)
{
    m_rotation[2] += dx * 0.5f;
    m_rotation[0] -= dy * 0.5f;
}

bool VoxelWidget::turnTray(int direction)
{
    if(m_tab!=TabCubes || m_availableCustomizations.size()<=bench::TrayPage)return false;
    m_trayPage=(std::clamp)(m_trayPage+direction,0,bench::lastPage(int(m_availableCustomizations.size())));
    m_hoveredUpgradeIndex=-1;return true;
}
bool VoxelWidget::wheel(int delta)
{
    if(delta && m_tray.in(getPointerOffset()) && turnTray(delta>0?-1:1))return true;
    if (m_tab == TabAdapt || !m_view.in(getPointerOffset()) || delta == 0) return false;
    m_zoom *= delta > 0 ? 1.12f : 1.f / 1.12f;
    m_zoom = (std::max)(.5f, (std::min)(3.f, m_zoom));
    return true;
}

bool VoxelWidget::key(unsigned char key)
{
    if (m_tab == TabAdapt) return false;
    if(m_tab==TabInfuse && key==VK_BACK) {if(m_laying && m_draft.spiritCount>m_order.original.spiritCount)--m_draft.spiritCount;return true;}
    switch (key) {
    case VK_PRIOR: return turnTray(-1);
    case VK_NEXT: return turnTray(1);
    case VK_BACK: undo(); return true;
    case VK_LEFT: m_rotation[2] -= 15.f; return true;
    case VK_RIGHT: m_rotation[2] += 15.f; return true;
    case VK_UP: m_rotation[0] -= 15.f; return true;
    case VK_DOWN: m_rotation[0] += 15.f; return true;
    case VK_HOME: m_rotation = plasma::Vector<3, float>(-90.0f, 0.0f, 90.0f); m_zoom = 1.f; return true;
    default: return false;
    }
}

void VoxelWidget::cancelUpgrade()
{
    m_selectedUpgradeIndex = -1;
    m_holdingPlacedUpgrade = false;
}

void VoxelWidget::selectUpgrade()
{
    m_selectedUpgradeIndex = m_selectedUpgradeIndex == m_hoveredUpgradeIndex ? -1 : m_hoveredUpgradeIndex;
}

// The piece's model in the view, in the previews' perspective (45 degrees, depth terms 1.0001 and
// -0.10001), scaled so its largest side fills about seven tenths of the view (times the zoom). The
// voxel under the pointer is found by walking the pointer's ray through the model (Alpha's walk:
// the boundary search starts from 10 voxels, more than any step within the model). Then the grid
// behind the model, the cube a click would set, and the set cubes, the one under the pointer pulsing.
void VoxelWidget::drawModel(Sprite *sprite, const Rect &view, const plasma::Vector<2, float> &origin)
{
    Item *item = m_laying?&m_draft:m_item;
    m_pointerOnVoxel = false;
    if (!sprite || !item) return;
    IDirect3DDevice9 *device = m_game->m_device;
    device->SetRenderState(D3DRS_ZENABLE, TRUE);
    plasma::Vector<4, float> lightPositions[PointLightSourceCount];
    plasma::Vector<3, float> lightColors[PointLightSourceCount];
    for (int i = 0; i < PointLightSourceCount; i++) {
        lightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
        lightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    }
    m_game->m_shader->apply();
    m_game->m_shader->setPointLights(lightPositions, lightColors);
    m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_game->m_shader->setAlpha(1.0f);
    m_game->m_shader->setLight(
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), plasma::Vector<4, float>(0.25f, 0.25f, 0.4f, 1.0f),
        plasma::Vector<3, float>(0.7f, 0.5f, -1.0f).normalized(), plasma::Vector<4, float>(0.45f, 0.45f, 0.45f, 1.0f));

    const float width = (float)m_engine->viewportWidth();
    const float height = (float)m_engine->viewportHeight();
    const float focal = 1.0f / tan(0.39269909f);
    const plasma::Vector<2, float> center(origin[0] + view.x + view.w * .5f, origin[1] + view.y + view.h * .5f);
    int largest = (std::max)(sprite->sizeX(), (std::max)(sprite->sizeY(), sprite->sizeZ()));
    if (largest < 1) largest = 1;
    // On screen a unit at depth 1 spans focal * height / 2 pixels.
    const float side = (std::min)(view.w, view.h) * .70f * 2.f / (focal * height) * m_zoom;
    plasma::Matrix<float> view3;
    view3.identity();
    plasma::Matrix<float> model;
    model.identity();
    model.translate(0.0f, 0.0f, 1.0f);
    model.rotateX(m_rotation[0]);
    model.rotateY(m_rotation[1]);
    model.rotateZ(m_rotation[2]);
    model.scale(side / largest, side / largest, side / largest);
    model.translate(sprite->sizeX() * -0.5f, sprite->sizeY() * -0.5f, sprite->sizeZ() * -0.5f);
    plasma::Matrix<float> projection;
    for (int i = 0; i < 16; i++)
        projection.m_elements[i] = 0.0f;
    projection.m_elements[0] = -(focal / (width / height));
    projection.m_elements[5] = focal;
    projection.m_elements[10] = 1.0001f;
    projection.m_elements[11] = 1.0f;
    projection.m_elements[14] = -0.10001f;
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((center[0] - width * 0.5f) / width * 2.0f, (center[1] - height * 0.5f) / height * -2.0f, 0.0f);
    projection = placement * projection;
    plasma::Matrix<float> inverse = projection * view3 * model;
    inverse.invert();

    // The pointer's ray in voxel space, from the near to the far plane (only inside the view).
    const plasma::Vector<2, float> pointer = m_engine->getPointer();
    const bool inView = pointer[0] >= origin[0] + view.x && pointer[0] < origin[0] + view.x + view.w &&
                        pointer[1] >= origin[1] + view.y && pointer[1] < origin[1] + view.y + view.h;
    float x = pointer[0] / width * 2.0f - 1.0f;
    float y = 1.0f - pointer[1] / height * 2.0f;
    float w = 1.0f / (inverse.m_elements[7] * y + inverse.m_elements[3] * x + inverse.m_elements[15]);
    const plasma::Vector<3, float> start(w * (inverse.m_elements[4] * y + inverse.m_elements[0] * x + inverse.m_elements[12]),
                                         w * (inverse.m_elements[5] * y + inverse.m_elements[1] * x + inverse.m_elements[13]),
                                         w * (inverse.m_elements[6] * y + inverse.m_elements[2] * x + inverse.m_elements[14]));
    w = 1.0f / (y * inverse.m_elements[7] + x * inverse.m_elements[3] + inverse.m_elements[11] + inverse.m_elements[15]);
    plasma::Vector<3, float> direction(
        w * (y * inverse.m_elements[4] + x * inverse.m_elements[0] + inverse.m_elements[8] + inverse.m_elements[12]) - start[0],
        w * (y * inverse.m_elements[5] + x * inverse.m_elements[1] + inverse.m_elements[9] + inverse.m_elements[13]) - start[1],
        w * (y * inverse.m_elements[6] + x * inverse.m_elements[2] + inverse.m_elements[10] + inverse.m_elements[14]) - start[2]);
    const float length = sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
    if (length > 0.f) {
        direction[0] /= length;
        direction[1] /= length;
        direction[2] /= length;
    }

    const int paint=m_laying && item->spiritCount-m_order.original.spiritCount<m_budget?m_paint[item->spiritCount-m_order.original.spiritCount]:0;
    const bool placing = paint || m_holdingPlacedUpgrade ||
                         (m_selectedUpgradeIndex >= 0 && m_selectedUpgradeIndex < (int)m_availableCustomizations.size());
    plasma::Vector<3, int> voxel(start);
    if (start[0] < 0.0f) voxel[0]--;
    if (start[1] < 0.0f) voxel[1]--;
    if (start[2] < 0.0f) voxel[2]--;
    plasma::Vector<3, int> face(0, 0, 0);
    float distance = 0.0f;
    bool onSpirit = false;
    while (inView && length > 0.f && distance < 1000.0f) {
        if (solidAt(sprite, voxel)) m_pointerOnVoxel = true;
        for (int i = 0; i < item->spiritCount && i < Item::SpiritCapacity; i++) {
            if (m_holdingPlacedUpgrade && !(item->spirits[i].position != plasma::Vector<3, signed char>(
                                                m_upgradePickupLocation[0], m_upgradePickupLocation[1], m_upgradePickupLocation[2])))
                continue;
            if (!(item->spirits[i].position != plasma::Vector<3, signed char>(voxel[0], voxel[1], voxel[2]))) {
                m_pointerOnVoxel = true;
                onSpirit = true;
                if (!placing && m_tab==TabCubes) {
                    m_selectedUpgradeItem.category = ItemCategoryMaterial;
                    m_selectedUpgradeItem.id = item->spirits[i].material >= ItemMaterialFireSpirit ? MaterialItemSpirit : MaterialItemCube;
                    m_selectedUpgradeItem.material = item->spirits[i].material;
                    m_selectedUpgradeItem.level = (short)item->spirits[i].level;
                    m_selectedUpgradeItem.rarity = ItemRarityBlue;
                }
                break;
            }
        }
        if (m_pointerOnVoxel) break;
        float step = 10.0f;
        int axis = 0;
        for (int a = 0; a < 3; ++a) {
            if (direction[a] == 0.0f) continue;
            const float d = ((float)(direction[a] > 0.0f ? voxel[a] + 1 : voxel[a]) - (start[a] + direction[a] * distance)) / direction[a];
            if (d < step) {
                step = d;
                axis = a;
            }
        }
        face = plasma::Vector<3, int>(0, 0, 0);
        if (direction[axis] > 0.0f) {
            voxel[axis]++;
            face[axis] = -1;
        } else {
            voxel[axis]--;
            face[axis] = 1;
        }
        distance += step;
    }
    (void)onSpirit;
    m_face = face;
    m_voxelPlacementPosition = voxel;
    if (placing && m_pointerOnVoxel) m_voxelPlacementPosition += face;

    m_game->m_shader->setMatrices(model, view3, projection);
    sprite->draw();

    // The set cubes (the one under the pointer pulsing, the held one not at its old place).
    for (int i = 0; i < item->spiritCount && i < Item::SpiritCapacity; i++) {
        Spirit &placed = item->spirits[i];
        if (m_holdingPlacedUpgrade && !(placed.position != plasma::Vector<3, signed char>(m_upgradePickupLocation[0],
                                                                                         m_upgradePickupLocation[1],
                                                                                         m_upgradePickupLocation[2])))
            continue;
        plasma::Matrix<float> cube = model;
        cube.translate(placed.position[0], placed.position[1], placed.position[2]);
        plasma::Vector<4, float> tint(1.0f, 1.0f, 1.0f, 1.0f);
        if (!placing && m_pointerOnVoxel &&
            !(placed.position != plasma::Vector<3, signed char>(m_voxelPlacementPosition[0], m_voxelPlacementPosition[1],
                                                                m_voxelPlacementPosition[2]))) {
            cube.translate(0.5f, 0.5f, 0.5f);
            cube.scale(1.1f, 1.1f, 1.1f);
            cube.translate(-0.5f, -0.5f, -0.5f);
            tint = tint * (float)(cos(m_engine->getCaretClock() * 0.01f) * 0.2f + 1.0f);
        }
        m_game->m_shader->setMaterialColor(inlay::set(placed.material,placed.level)?inlay::tint(placed.level,tint):materialColor(placed.material, tint, 0.0f));
        m_game->m_shader->setMatrices(cube, view3, projection);
        m_voxelSprite.draw();
    }

    // The cube a click would set, solid at the free cell in front of the face under the pointer.
    const int pending = paint?ItemMaterialIron:m_holdingPlacedUpgrade ? m_upgradePickupMaterial
                        : placing ? m_availableCustomizations[m_selectedUpgradeIndex].item.material : -1;
    if (placing && m_pointerOnVoxel && !solidAt(sprite, m_voxelPlacementPosition) && !spiritAt(m_voxelPlacementPosition)) {
        plasma::Matrix<float> cube = model;
        cube.translate((float)m_voxelPlacementPosition[0], (float)m_voxelPlacementPosition[1], (float)m_voxelPlacementPosition[2]);
        const float pulse = (float)(cos(m_engine->getCaretClock() * 0.008f) * 0.15f + 1.05f);
        const auto white=plasma::Vector<4,float>(pulse,pulse,pulse,1.f);
        const int dye=paint?paint:m_holdingPlacedUpgrade?m_upgradePickupLevel:0;
        m_game->m_shader->setMaterialColor(inlay::set(pending,dye)?inlay::tint(dye,white):materialColor(pending,white,0.f));
        m_game->m_shader->setMatrices(cube, view3, projection);
        m_voxelSprite.draw();
    }

    // The translucent grid behind the model.
    DWORD blend = FALSE, source = D3DBLEND_ONE, target = D3DBLEND_ZERO, zwrite = TRUE;
    device->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    device->GetRenderState(D3DRS_SRCBLEND, &source);
    device->GetRenderState(D3DRS_DESTBLEND, &target);
    device->GetRenderState(D3DRS_ZWRITEENABLE, &zwrite);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    if (m_grid) {
        // A checker of the model's voxels on the plane under its lowest layer (z = 0 in its frame).
        for (int gx = 0; gx < sprite->sizeX(); ++gx) {
            for (int gy = 0; gy < sprite->sizeY(); ++gy) {
                const bool dark = ((gx + gy) & 1) != 0;
                plasma::Matrix<float> cell = model;
                cell.translate((float)gx, (float)gy, -0.06f);
                cell.scale(1.f, 1.f, .04f);
                m_game->m_shader->setAlpha(dark ? .30f : .16f);
                m_game->m_shader->setMaterialColor(dark ? plasma::Vector<4, float>(.35f, .55f, .70f, dark ? .30f : .16f)
                                                        : plasma::Vector<4, float>(.80f, .90f, 1.f, .16f));
                m_game->m_shader->setMatrices(cell, view3, projection);
                m_voxelSprite.draw();
            }
        }
    }
    m_game->m_shader->setAlpha(1.0f);
    m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    device->SetRenderState(D3DRS_ZWRITEENABLE, zwrite);
    device->SetRenderState(D3DRS_SRCBLEND, source);
    device->SetRenderState(D3DRS_DESTBLEND, target);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, blend);
}

// The Cubes tab. Left: the view (the model turning in a dark well, a line of controls under it);
// right: the piece (name, power, cubes set of the most it takes with a bar, its headline stat and
// what the selected cube would make it, the set elements). Under them CUBES: a cell for every cube
// the traveler owns for it (cubes of its own metal first, then spirits by power; a spirit too
// strong for the piece dimmed with a lock), the owned count under each. Then a line on the hovered
// or selected cube (or the bench's last notice), and the buttons: Undo, Take off, Grid, Reset view.
void VoxelWidget::drawCubes(float k, const plasma::Vector<2, float> &origin, const plasma::Vector<2, float> &pointer)
{
    Creature *player = m_game->m_player;
    Item *item = m_item;
    const float W = viewWidth(), H = getViewHeight();
    Sprite *sprite = item ? m_game->m_world.m_spriteManager.itemSprite(item) : 0;

    Item selected;
    if(m_selectedUpgradeIndex>=0 && m_selectedUpgradeIndex<int(m_availableCustomizations.size()))
        selected=m_availableCustomizations[m_selectedUpgradeIndex].item;
    m_availableCustomizations=bench::tray(player->m_inventory,item);
    m_fits.clear();
    for(const auto &s:m_availableCustomizations)m_fits.push_back(item && (bench::cube(s.item) || bench::spiritFits(*item,s.item)));
    m_selectedUpgradeIndex=selected.category?bench::chosenCell(m_availableCustomizations,selected):-1;
    if(m_selectedUpgradeIndex>=0 && !m_fits[m_selectedUpgradeIndex])m_selectedUpgradeIndex=-1;

    // Layout.
    m_view = Rect{10.f * k, (Header + 8.f) * k, ViewSide * k, ViewSide * k};
    const skin::Rect info{m_view.x + m_view.w + 8.f * k, m_view.y, W - m_view.x - m_view.w - 18.f * k, m_view.h};
    const float paletteTop = m_view.y + m_view.h + 24.f * k;
    const int rows = (std::max)(1, ((int)m_availableCustomizations.size() + CellsPerRow - 1) / CellsPerRow);
    const int pages=bench::lastPage(int(m_availableCustomizations.size()))+1;
    m_trayPage=(std::clamp)(m_trayPage,0,pages-1);
    const int first=m_trayPage*bench::TrayPage;
    const int shownRows = (std::min)(rows, 2);
    m_tray={10.f*k,paletteTop-22.f*k,W-20.f*k,shownRows*CellPitch*k+22.f*k};
    m_pageTurn[0]=m_pageTurn[1]={};
    if(pages>1) {
        m_pageTurn[0]={W-102.f*k,paletteTop-22.f*k,22.f*k,19.f*k};
        m_pageTurn[1]={W-32.f*k,paletteTop-22.f*k,22.f*k,19.f*k};
    }
    const float lineY = paletteTop + shownRows * CellPitch * k + 12.f * k;
    const float buttonY = H - 34.f * k, buttonW = (W - 20.f * k - 3.f * 6.f * k) / 4.f;
    for (int b = 0; b < 4; ++b) m_buttons[b] = Rect{10.f * k + b * (buttonW + 6.f * k), buttonY, buttonW, 24.f * k};
    m_cells.clear();
    m_hoveredUpgradeIndex = -1;
    for (int i = first; i < (int)m_availableCustomizations.size() && i < first+bench::TrayPage; ++i) {
        Rect cell{10.f * k + (i % CellsPerRow) * CellPitch * k, paletteTop + ((i-first) / CellsPerRow) * CellPitch * k, CellSide * k, CellSide * k};
        if (cell.in(pointer)) {
            m_hoveredUpgradeIndex = i;
            m_previewUpgradeItem = m_availableCustomizations[i].item;
        }
        m_cells.push_back(cell);
    }

    // What a click would set (for the pointer's caption), unless a set cube is under the pointer.
    m_selectedUpgradeItem = Item();
    if (m_holdingPlacedUpgrade) {
        m_selectedUpgradeItem.category = ItemCategoryMaterial;
        m_selectedUpgradeItem.id = m_upgradePickupMaterial >= ItemMaterialFireSpirit ? MaterialItemSpirit : MaterialItemCube;
        m_selectedUpgradeItem.level = (short)m_upgradePickupLevel;
        m_selectedUpgradeItem.material = (unsigned char)m_upgradePickupMaterial;
    } else if (m_selectedUpgradeIndex >= 0) {
        m_selectedUpgradeItem = m_availableCustomizations[m_selectedUpgradeIndex].item;
    }

    // Quads: the view's well, the info card, the cells, the buttons.
    const skin::Rect view{m_view.x, m_view.y, m_view.w, m_view.h};
    skin::rounded(view, skin::kr(4), skin::rgba(.030f, .036f, .052f, .92f), skin::rgba(.060f, .070f, .095f, .92f));
    skin::outline(view, skin::kr(4), skin::rgba(.50f, .58f, .70f, .55f));
    skin::card(info, 0, 3);
    for (int i = first; i < first+(int)m_cells.size(); ++i) {
        const Rect &c = m_cells[i-first];
        const skin::Rect q{c.x, c.y, c.w, c.h};
        skin::well(q, i == m_hoveredUpgradeIndex, m_fits[i] ? (int)m_availableCustomizations[i].item.rarity : -1, false);
        if (i == m_selectedUpgradeIndex) skin::outline(skin::grow(q, 2.f * k), skin::kr(5), skin::pal::accent);
        if (!m_fits[i]) skin::rounded(skin::inset(q, 2.f * k), skin::kr(3), skin::rgba(.02f, .03f, .05f, .55f));
    }
    if (m_cells.empty()) {
        const skin::Rect empty{10.f * k, paletteTop, W - 20.f * k, CellSide * k};
        skin::rounded(empty, skin::kr(3), skin::rgba(.05f, .06f, .085f, .65f));
    }
    const std::wstring labels[4] = {m_steps.empty() ? std::wstring(L"Undo") : L"Undo (" + std::to_wstring(m_steps.size()) + L")",
                                    L"Take off", m_grid ? L"Grid: on" : L"Grid: off", L"Reset view"};
    for (int b = 0; b < 4; ++b) {
        const skin::Rect q{m_buttons[b].x, m_buttons[b].y, m_buttons[b].w, m_buttons[b].h};
        const bool lit = b == 1 ? m_holdingPlacedUpgrade : b == 2 ? m_grid : false;
        skin::button(q, m_buttons[b].in(pointer), false, lit);
    }
    skin::flush(false);

    // The model.
    drawModel(sprite, m_view, origin);

    // The cells' cubes.
    m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    m_game->m_shader->apply();
    for (int i = first; i < first+(int)m_cells.size(); ++i) {
        Item shown(m_availableCustomizations[i].item);
        const Rect &c = m_cells[i-first];
        float scale = (i == m_hoveredUpgradeIndex || i == m_selectedUpgradeIndex ? 0.026f : 0.021f) * k;
        m_game->m_shader->setMaterialColor(m_fits[i] ? plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f)
                                                     : plasma::Vector<4, float>(.45f, .45f, .50f, 1.0f));
        m_game->drawItem(origin[0] + c.x + c.w * .5f, origin[1] + c.y + c.h * .5f, m_game->m_previewRotation, scale, &shown, 0.0f);
    }
    m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);

    // Texts.
    for (int i = first; i < first+(int)m_cells.size(); ++i) {
        const Rect &c = m_cells[i-first];
        skin::text(std::to_wstring(m_availableCustomizations[i].quantity), c.x + c.w - 3.f * k, c.y + c.h - 3.f * k, 9.f,
                   i == m_selectedUpgradeIndex ? skin::pal::accent : skin::pal::ink, 2, false, 2.f);
        if (!m_fits[i]) skin::text(L"x", c.x + 5.f * k, c.y + 11.f * k, 9.f, skin::pal::bad, 0, false, 2.f);
    }
    skin::section(L"CUBES", 10.f * k, paletteTop - 7.f * k, W - 20.f * k, false);
    if (m_cells.empty())
        fitted(item ? L"No cubes for this piece in the bag." : L"No spirit cubes in the bag.", W * .5f,
               paletteTop + CellSide * k * .5f + 4.f * k, 9.f, skin::pal::muted, W - 36.f * k, 1);
    else if(pages>1) {
        for(int side=0;side<2;++side) {
            const auto &button=m_pageTurn[side];
            skin::text(side?L">":L"<",button.x+button.w*.5f,paletteTop-7.f*k,12.f,
                (side?m_trayPage+1<pages:m_trayPage>0)?skin::pal::accent:skin::pal::muted,1,false,2.f);
        }
        skin::text(std::to_wstring(m_trayPage+1)+L"/"+std::to_wstring(pages),W-56.f*k,paletteTop-7.f*k,9.f,skin::pal::ink,1,false,2.f);
    }

    if (!item) {
        fitted(L"The bench is empty.", view.cx(), view.cy() - 6.f * k, 12.f, skin::pal::ink, view.w - 20.f * k, 1);
        wrapped(L"A weapon from the bag goes here.", view.cx(), view.cy() + 12.f * k, 9.f, skin::pal::muted, view.w - 20.f * k, 2, 1);
    } else {
        // The controls, cut to the view's width and set on its floor.
        const auto rows = lines(gamepad::hint(L"Drag to turn   Wheel to zoom   Right click lets go",
                                              L"Hold A and move to turn   LT / RT to zoom   X lets go"),
                                8.f, view.w - 16.f * k, 2);
        float at = view.b() - 8.f * k - float(rows.size() > 0 ? rows.size() - 1 : 0) * lineStep(8.f);
        for (const auto &row : rows) {
            skin::text(row, view.cx(), at, 8.f, skin::alpha(skin::pal::muted, .8f), 1, false, 2.f);
            at += lineStep(8.f);
        }
    }

    // The piece.
    // Patch 759: the first line's baseline sits a line's height inside the card, and what follows the name
    // flows after however many lines it took.
    float y = info.y + 20.f * k;
    const float left = info.x + 8.f * k, colWidth = info.w - 16.f * k;
    if (item) {
        const plasma::Vector<4, float> c = item->textColor();
        y = wrapped(m_game->m_world.createItemName(*item), left, y, 10.f, skin::rgba(c[0], c[1], c[2]), colWidth, 3);
        y += 6.f * k;
        fitted(L"Level " + std::to_wstring(int(item->level)), left, y, 9.f, skin::pal::muted, colWidth);
        y += 18.f * k;
        skin::section(L"CUBES SET", left, y, colWidth, false);
        y += 15.f * k;
        const int max = item->maxSpiritCount();
        fitted(std::to_wstring(item->spiritCount) + L" / " + std::to_wstring(max), left, y, 10.f, skin::pal::ink, colWidth);
        const skin::Rect bar{left, y + 5.f * k, colWidth, 5.f * k};
        skin::rounded(bar, skin::kr(2), skin::rgba(.03f, .04f, .06f, .85f));
        const float filled = max > 0 ? colWidth * (std::min)(1.f, (float)item->spiritCount / (float)max) : 0.f;
        if (filled > 0.f) skin::rounded(skin::Rect{left, y + 5.f * k, filled, 5.f * k}, skin::kr(2), skin::pal::accent);
        y += 26.f * k;
        // The headline stat, and what one more cube would make it.
        fitted(std::wstring(headlineName(*item)) + L" " + oneDecimal(headline(*item)), left, y, 9.f, skin::pal::ink, colWidth);
        if (m_selectedUpgradeIndex >= 0 && item->spiritCount < max) {
            Item preview = *item;
            preview.spiritCount = (std::min)(max, item->spiritCount + 1);
            y += 14.f * k;
            fitted(L"with 1 more: " + oneDecimal(headline(preview)), left, y, 9.f, skin::pal::good, colWidth);
        }
        y += 20.f * k;
        // The set elements.
        int elements[bench::ElementCount] = {0, 0, 0, 0}, plain = 0;
        for (int i = 0; i < item->spiritCount && i < Item::SpiritCapacity; ++i) {
            const int e = bench::element(item->spirits[i].material);
            if (e >= 0) ++elements[e];
            else ++plain;
        }
        skin::section(L"ELEMENTS", left, y, colWidth, false);
        y += 15.f * k;
        bool any = false;
        for (int e = 0; e < bench::ElementCount; ++e) {
            if (!elements[e]) continue;
            any = true;
            fitted(std::wstring(bench::elementName(e)) + L" x" + std::to_wstring(elements[e]), left, y, 9.f,
                   elementInk(ItemMaterialFireSpirit + e), colWidth);
            y += 13.f * k;
        }
        if (plain) {
            fitted(L"Metal x" + std::to_wstring(plain), left, y, 9.f, skin::pal::muted, colWidth);
            y += 13.f * k;
            any = true;
        }
        if (!any) fitted(L"None yet.", left, y, 9.f, skin::alpha(skin::pal::muted, .8f), colWidth);
    } else {
        wrapped(L"Cubes of a weapon's own metal and spirit cubes set onto its faces. Each makes the piece a little stronger; a spirit lends its element to combo strikes.",
                left, y, 9.f, skin::pal::muted, colWidth, room(y, info.b(), 9.f));
    }

    // The line under the palette: the bench's notice, else the hovered or selected cube.
    std::wstring line;
    skin::Color ink = skin::pal::muted;
    if (!m_notice.empty() && GetTickCount64() < m_noticeUntil) {
        line = m_notice;
        ink = m_noticeWarn ? skin::pal::ember : skin::pal::good;
    } else {
        const int at = m_hoveredUpgradeIndex >= 0 ? m_hoveredUpgradeIndex : m_selectedUpgradeIndex;
        if (at >= 0 && at < (int)m_availableCustomizations.size()) {
            const Item &c = m_availableCustomizations[at].item;
            const int e = bench::element(c.material);
            if (e >= 0) {
                line = std::wstring(bench::elementName(e)) + L" spirit, level " + std::to_wstring(c.level) + L". " + bench::elementEffect(e);
                if (!m_fits[at] && item)
                    line = L"Level " + std::to_wstring(c.level) + L" is outside the range for this piece (" +
                           std::to_wstring(bench::lowestSpiritLevel(*item)) + L" to " + std::to_wstring((std::max)(1, int(item->level))) + L").";
                ink = m_fits[at] ? elementInk(c.material) : skin::pal::bad;
            } else {
                line = m_game->m_world.createItemName(c) + L": the piece's own metal. Adds strength, no element.";
            }
        } else if (item && m_holdingPlacedUpgrade) {
            line = gamepad::hint(L"Holding a set cube: click the piece to move it, or Take off to put it back in the bag.",
                                 L"Holding a set cube: A on the piece moves it, or Take off puts it back in the bag.");
        } else if (item && m_selectedUpgradeItem.category == ItemCategoryNone) {
            line = L"Each set cube adds a tenth of a level to every stat.";
        }
    }
    // Two lines at most between the tray and the buttons.
    if (!line.empty()) wrapped(line, 12.f * k, lineY + 2.f * k, 9.f, ink, W - 24.f * k, 2);
    for (int b = 0; b < 4; ++b)
        fitted(labels[b], m_buttons[b].x + m_buttons[b].w * .5f, m_buttons[b].y + m_buttons[b].h * .5f + 4.f * k, 9.f,
               m_buttons[b].in(pointer) ? skin::rgba(.85f, .96f, 1.f) : skin::pal::ink, m_buttons[b].w - 8.f * k, 1);
}

// The Adapt tab (a market town's bench): the piece on the bench, its power now and at its owner's
// level, its headline stat now and adapted, the platinum it costs and the purse's, and the Adapt
// button (teal, lit under the pointer, dimmed when it cannot be done, with the reason).
void VoxelWidget::drawAdapt(float k, const plasma::Vector<2, float> &origin, const plasma::Vector<2, float> &pointer)
{
    Creature *player = m_game->m_player;
    Item *item = m_item;
    const float W = viewWidth(), H = getViewHeight();
    m_hoveredUpgradeIndex = -1;
    m_selectedUpgradeItem = Item();
    m_availableCustomizations.clear();
    m_fits.clear();
    m_view = Rect{};
    for (auto &b : m_buttons) b = Rect{};
    const skin::Rect showcase{14.f * k, (Header + 12.f) * k, 120.f * k, 120.f * k};
    const skin::Rect card{showcase.r() + 10.f * k, showcase.y, W - showcase.r() - 24.f * k, 180.f * k};
    m_adaptButton = Rect{W - 140.f * k, H - 44.f * k, 126.f * k, 30.f * k};
    const int level = player->m_entityData.level;
    const wchar_t *why = item ? bench::adaptRefusal(*item, level) : 0;
    const int cost = item && !why ? bench::adaptionCost(*item, level) : 0;
    const bool can = item && !why && player->m_inventory.m_platinumCoins >= cost;
    skin::rounded(showcase, skin::kr(4), skin::rgba(.030f, .036f, .052f, .92f), skin::rgba(.060f, .070f, .095f, .92f));
    skin::outline(showcase, skin::kr(4), skin::rgba(.50f, .58f, .70f, .55f));
    skin::card(card, 0, 3);
    skin::button(skin::Rect{m_adaptButton.x, m_adaptButton.y, m_adaptButton.w, m_adaptButton.h}, can && m_adaptButton.in(pointer), false, can);
    skin::flush(false);
    if (item && m_game->m_world.m_spriteManager.itemSprite(item)) {
        m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
        m_game->m_shader->apply();
        m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        m_game->drawItem(origin[0] + showcase.cx(), origin[1] + showcase.cy(), m_game->m_previewRotation, 0.06f * k, item, 0.0f);
        m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
    }
    const float left = card.x + 10.f * k, colWidth = card.w - 20.f * k;
    float y = card.y + 18.f * k;
    if (item) {
        const plasma::Vector<4, float> c = item->textColor();
        y = wrapped(m_game->m_world.createItemName(*item), left, y + 2.f * k, 10.f, skin::rgba(c[0], c[1], c[2]), colWidth, 2);
        y += 6.f * k;
        Item adapted = *item;
        if (!why) adapted.level = (short)level;
        fitted(L"Level " + std::to_wstring(int(item->level)) + (why ? L"" : L"  >  " + std::to_wstring(int(adapted.level))), left, y, 10.f,
               skin::pal::ink, colWidth);
        y += 16.f * k;
        if (item->category == ItemCategoryWeapon || item->armor() > 0.f) {
            fitted(std::wstring(headlineName(*item)) + L" " + oneDecimal(headline(*item)) + (why ? L"" : L"  >  " + oneDecimal(headline(adapted))),
                   left, y, 9.f, why ? skin::pal::muted : skin::pal::good, colWidth);
            y += 16.f * k;
        }
        y += 8.f * k;
        skin::section(L"COST", left, y, colWidth, false);
        y += 16.f * k;
        if (why) {
            wrapped(why, left, y, 9.f, skin::pal::ember, colWidth, 3);
        } else {
            fitted(std::to_wstring(cost) + L" platinum", left, y, 10.f, skin::rgba(.78f, .62f, 1.f), colWidth);
            y += 15.f * k;
            fitted(L"In the purse: " + std::to_wstring(player->m_inventory.m_platinumCoins), left, y, 9.f,
                   player->m_inventory.m_platinumCoins >= cost ? skin::pal::muted : skin::pal::bad, colWidth);
        }
    } else {
        fitted(L"Nothing on the bench.", left, y, 10.f, skin::pal::ink, colWidth);
        y += 16.f * k;
        wrapped(L"A worn or carried weapon, armour, amulet or ring is brought up to its owner's level here, once, for platinum.",
                left, y, 9.f, skin::pal::muted, colWidth, room(y, card.b(), 9.f));
    }
    wrapped(L"An adapted piece keeps its new level and can't be adapted again.", 14.f * k,
            card.b() + 20.f * k, 8.f, skin::alpha(skin::pal::muted, .8f), W - 28.f * k, 2);
    if (!m_notice.empty() && GetTickCount64() < m_noticeUntil)
        wrapped(m_notice, 14.f * k, m_adaptButton.y - 26.f * k, 9.f, m_noticeWarn ? skin::pal::ember : skin::pal::good,
                W - 28.f * k, 1);
    fitted(L"Adapt", m_adaptButton.x + m_adaptButton.w * .5f, m_adaptButton.y + m_adaptButton.h * .5f + 4.f * k, 11.f,
           can ? skin::pal::ink : skin::alpha(skin::pal::muted, .55f), m_adaptButton.w - 8.f * k, 1);
}

#include "BenchInfusion.inl"

void VoxelWidget::draw()
{
    if (!m_game->m_player) return;
    skin::useEngine(m_engine);
    const float k = skin::state().scale;
    const plasma::Vector<2, float> origin = getContentPosition();
    const plasma::Vector<2, float> pointer = getPointerOffset();
    resolve();
    if (m_tab == TabAdapt && !bench::adapts(m_benchTag)) m_tab = TabCubes;

    // The header's tabs (a market town's bench): Cubes and Adapt.
    const wchar_t *names[]={L"Cubes",L"Adapt",L"Upgrade"};
    float edge=viewWidth()-7.f*k;
    for(int t:{TabAdapt,TabCubes,TabInfuse}) {
        m_tabs[t]={};
        if(t==TabAdapt && !bench::adapts(m_benchTag))continue;
        const float w=(t==TabInfuse?76.f:58.f)*k;
        edge-=w;
        m_tabs[t]={edge,5.f*k,w,20.f*k};
        skin::textTab({edge,5.f*k,w,20.f*k},names[t],t==m_tab,m_tabs[t].in(pointer),false);
        edge-=4.f*k;
    }
    if(m_tab==TabInfuse) drawInfuse(k,origin,pointer);
    else if (m_tab == TabAdapt) drawAdapt(k, origin, pointer);
    else drawCubes(k, origin, pointer);
    skin::flush(false);
}
}
