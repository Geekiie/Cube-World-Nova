// VoxelWidget: the customization bench (Alpha's spirit-cube editor, StaticObjectCustomizationBench).
// 2.2.15 (CustomizationBench.h): Nova's slate skin at the menus' scale; the piece turns (middle drag,
// or a drag on the empty view, or the arrows) and zooms (wheel); a palette of every cube the
// traveler owns for it, spirit cubes too strong for the piece shown locked with the reason; the
// piece's stats and its set elements beside it, with the change a placement would make; undo for
// this visit (Backspace), mirror painting across a chosen plane of the model, a voxel grid behind
// it, and at a market town's bench Alpha's adaption on a second tab. The item record, the set
// rules (Item::addSpirit and the power window) and the costs stay Alpha's.
#include "cube/widgets/VoxelWidget.h"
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
// Wrapped text in the widget's own space, with the skin's dark stroke.
void wrapped(plasma::Engine *engine, const std::wstring &s, float x, float y, float size, const skin::Color &ink, float width)
{
    if (s.empty()) return;
    skin::flush(false);
    const float k = skin::K();
    const float dark[] = {.02f, .03f, .05f, .90f * ink.a}, clear[] = {0, 0, 0, 0};
    const float fill[] = {ink.r, ink.g, ink.b, ink.a};
    auto *fonts = engine->getFontEngine();
    fonts->renderText(L"resource1.dat", s, 0.f, 2.f, skin::snap(x), skin::snap(y), size * k, 2.f * k, clear, dark, clear,
                      1 << plasma::TEXT_WRAP, width, true);
    fonts->renderText(L"resource1.dat", s, 0.f, 2.f, skin::snap(x), skin::snap(y), size * k, 0.f, fill, clear, clear,
                      1 << plasma::TEXT_WRAP, width, true);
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
      m_mirror(MirrorOff),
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
    m_tab = TabCubes;
    clearPiece();
    m_notice.clear();
    m_turning = false;
}

void VoxelWidget::clearPiece()
{
    m_item = 0;
    m_piece = {};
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
    if (m_tab == TabAdapt)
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
    for (int i = 0; i < m_item->spiritCount && i < Item::SpiritCapacity; i++) {
        if (!(m_item->spirits[i].position != at)) {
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

// A cube needs a face to sit on: a solid voxel of the model or a set cube beside it.
bool VoxelWidget::attached(Sprite *sprite, const plasma::Vector<3, int> &p) const
{
    static const int steps[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (const auto &s : steps) {
        const plasma::Vector<3, int> n(p[0] + s[0], p[1] + s[1], p[2] + s[2]);
        if (solidAt(sprite, n) || spiritAt(n)) return true;
    }
    return false;
}

// The cell across the mirror plane (the middle of the model along the chosen axis).
plasma::Vector<3, int> VoxelWidget::mirrored(Sprite *sprite, const plasma::Vector<3, int> &p) const
{
    plasma::Vector<3, int> m = p;
    if (!sprite || m_mirror == MirrorOff) return m;
    const int axis = m_mirror - MirrorX;
    const int size = axis == 0 ? sprite->sizeX() : axis == 1 ? sprite->sizeY() : sprite->sizeZ();
    m[axis] = size - 1 - p[axis];
    return m;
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
            m_item->addSpirit(s.at[0], s.at[1], s.at[2], s.material, s.level);
            break;
        }
    }
    m_piece.expected=*m_item;
    for(const auto &refund:refunds)player->m_inventory.add(refund);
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

// A click on the item's model: with an upgrade selected, a cube of it is set at the free cell in
// front of the face under the pointer (and its mirror image, when mirroring, if that cell is free
// and touches the model); a held cube is moved there; otherwise the set cube there is picked up.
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
        const int group = m_nextGroup++;
        if (!setCube(target, group)) {
            notice(L"None of those cubes left.", true);
            return;
        }
        if (m_mirror != MirrorOff) {
            const plasma::Vector<3, int> twin = mirrored(sprite, target);
            if (twin != target && !solidAt(sprite, twin) && !spiritAt(twin) && attached(sprite, twin) &&
                !setCube(twin, group) && item->spiritCount < item->maxSpiritCount())
                notice(L"Only one cube left: the mirror side stays bare.", false);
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
    if (overPanel && bench::adapts(m_benchTag)) {
        for (int t = 0; t < 2; ++t) {
            if (!m_tabs[t].in(p) || t == m_tab) continue;
            m_tab = t;
            if (item && (t == TabAdapt ? !bench::adaptable(*item)
                                       : bench::refusal(*item, m_game->m_world.m_spriteManager.itemSprite(item) != 0) != 0))
                clearPiece();
            m_steps.clear();
            cancelUpgrade();
            return true;
        }
    }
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
            case 1: m_mirror = (m_mirror + 1) % MirrorCount; break;
            case 2: m_grid = !m_grid; break;
            default: m_rotation = plasma::Vector<3, float>(-90.0f, 0.0f, 90.0f); m_zoom = 1.f; break;
            }
            return true;
        }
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
        // Alpha: a held cube let go of off the panel, over nothing, is knocked off the piece (Backspace
        // puts it back); any other click elsewhere lets go of the selection.
        if (m_holdingPlacedUpgrade && item && !m_engine->getPointerNode()) {
            Step step;
            step.kind = StepKnock;
            step.group = m_nextGroup++;
            step.at = m_upgradePickupLocation;
            step.material = m_upgradePickupMaterial;
            step.level = m_upgradePickupLevel;
            item->removeSpirit(m_upgradePickupLocation[0], m_upgradePickupLocation[1], m_upgradePickupLocation[2]);
            m_piece.expected=*item;
            m_steps.push_back(step);
            notice(L"The cube came off the piece and broke.", true);
        }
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
    if (m_tab != TabCubes || !m_view.in(getPointerOffset()) || delta == 0) return false;
    m_zoom *= delta > 0 ? 1.12f : 1.f / 1.12f;
    m_zoom = (std::max)(.5f, (std::min)(3.f, m_zoom));
    return true;
}

bool VoxelWidget::key(unsigned char key)
{
    if (m_tab != TabCubes) return false;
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
// behind the model, the mirror plane, the cube a click would set (and its mirror image), and the
// set cubes, the one under the pointer pulsing.
void VoxelWidget::drawModel(Sprite *sprite, const Rect &view, const plasma::Vector<2, float> &origin)
{
    Item *item = m_item;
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

    const bool placing = m_holdingPlacedUpgrade ||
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
                if (!placing) {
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
        m_game->m_shader->setMaterialColor(materialColor(placed.material, tint, 0.0f));
        m_game->m_shader->setMatrices(cube, view3, projection);
        m_voxelSprite.draw();
    }

    // The cube a click would set, solid at the free cell in front of the face under the pointer;
    // its mirror image fainter.
    const int pending = m_holdingPlacedUpgrade ? m_upgradePickupMaterial
                        : placing ? m_availableCustomizations[m_selectedUpgradeIndex].item.material : -1;
    if (placing && m_pointerOnVoxel && !solidAt(sprite, m_voxelPlacementPosition) && !spiritAt(m_voxelPlacementPosition)) {
        plasma::Matrix<float> cube = model;
        cube.translate((float)m_voxelPlacementPosition[0], (float)m_voxelPlacementPosition[1], (float)m_voxelPlacementPosition[2]);
        const float pulse = (float)(cos(m_engine->getCaretClock() * 0.008f) * 0.15f + 1.05f);
        m_game->m_shader->setMaterialColor(materialColor(pending, plasma::Vector<4, float>(pulse, pulse, pulse, 1.0f), 0.0f));
        m_game->m_shader->setMatrices(cube, view3, projection);
        m_voxelSprite.draw();
    }

    // Translucent guides: the grid behind the model and the mirror plane.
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
    if (m_mirror != MirrorOff) {
        const int axis = m_mirror - MirrorX;
        const float size[3] = {(float)sprite->sizeX(), (float)sprite->sizeY(), (float)sprite->sizeZ()};
        plasma::Matrix<float> plane = model;
        plasma::Vector<3, float> at(-.5f, -.5f, -.5f), extent(size[0] + 1.f, size[1] + 1.f, size[2] + 1.f);
        at[axis] = size[axis] * .5f - .02f;
        extent[axis] = .04f;
        plane.translate(at[0], at[1], at[2]);
        plane.scale(extent[0], extent[1], extent[2]);
        m_game->m_shader->setAlpha(.28f);
        m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(.38f, .82f, .96f, .28f));
        m_game->m_shader->setMatrices(plane, view3, projection);
        m_voxelSprite.draw();
        // The mirror image of the cube a click would set.
        if (placing && m_pointerOnVoxel) {
            const plasma::Vector<3, int> twin = mirrored(sprite, m_voxelPlacementPosition);
            if (twin != m_voxelPlacementPosition && !solidAt(sprite, twin) && !spiritAt(twin) && attached(sprite, twin)) {
                plasma::Matrix<float> cube = model;
                cube.translate((float)twin[0], (float)twin[1], (float)twin[2]);
                m_game->m_shader->setAlpha(.55f);
                m_game->m_shader->setMaterialColor(materialColor(pending, plasma::Vector<4, float>(1.f, 1.f, 1.f, .55f), 0.0f));
                m_game->m_shader->setMatrices(cube, view3, projection);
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
// or selected cube (or the bench's last notice), and the buttons: Undo, Mirror, Grid, Reset view.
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
    const wchar_t *mirrorNames[] = {L"Mirror: off", L"Mirror: X", L"Mirror: Y", L"Mirror: Z"};
    const std::wstring labels[4] = {m_steps.empty() ? std::wstring(L"Undo") : L"Undo (" + std::to_wstring(m_steps.size()) + L")",
                                    mirrorNames[m_mirror % MirrorCount], m_grid ? L"Grid: on" : L"Grid: off", L"Reset view"};
    for (int b = 0; b < 4; ++b) {
        const skin::Rect q{m_buttons[b].x, m_buttons[b].y, m_buttons[b].w, m_buttons[b].h};
        const bool lit = b == 1 ? m_mirror != MirrorOff : b == 2 ? m_grid : false;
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
        skin::text(item ? L"No cubes for this piece in the bag." : L"No spirit cubes in the bag.", W * .5f,
                   paletteTop + CellSide * k * .5f + 4.f * k, 9.f, skin::pal::muted, 1, false, 2.f);
    else if(pages>1) {
        for(int side=0;side<2;++side) {
            const auto &button=m_pageTurn[side];
            skin::text(side?L">":L"<",button.x+button.w*.5f,paletteTop-7.f*k,12.f,
                (side?m_trayPage+1<pages:m_trayPage>0)?skin::pal::accent:skin::pal::muted,1,false,2.f);
        }
        skin::text(std::to_wstring(m_trayPage+1)+L"/"+std::to_wstring(pages),W-56.f*k,paletteTop-7.f*k,9.f,skin::pal::ink,1,false,2.f);
    }

    if (!item) {
        skin::text(L"The bench is empty.", view.cx(), view.cy() - 6.f * k, 12.f, skin::pal::ink, 1, false, 2.f);
        skin::text(L"A weapon from the bag goes here.", view.cx(), view.cy() + 12.f * k, 9.f, skin::pal::muted, 1, false, 2.f);
    } else {
        skin::text(gamepad::hint(L"Drag to turn   Wheel to zoom   Right click lets go", L"Hold A and move to turn   LT / RT to zoom   X lets go"), view.cx(), view.b() - 8.f * k, 8.f,
                   skin::alpha(skin::pal::muted, .8f), 1, false, 2.f);
    }

    // The piece.
    float y = info.y + 16.f * k;
    const float left = info.x + 8.f * k, colWidth = info.w - 16.f * k;
    if (item) {
        const plasma::Vector<4, float> c = item->textColor();
        wrapped(m_engine, m_game->m_world.createItemName(*item), left, y - 10.f * k, 10.f, skin::rgba(c[0], c[1], c[2]), colWidth);
        y += 30.f * k;
        skin::text(L"Level " + std::to_wstring(int(item->level)), left, y, 9.f, skin::pal::muted, 0, false, 2.f);
        y += 18.f * k;
        skin::section(L"CUBES SET", left, y, colWidth, false);
        y += 15.f * k;
        const int max = item->maxSpiritCount();
        skin::text(std::to_wstring(item->spiritCount) + L" / " + std::to_wstring(max), left, y, 10.f, skin::pal::ink, 0, false, 2.f);
        const skin::Rect bar{left, y + 5.f * k, colWidth, 5.f * k};
        skin::rounded(bar, skin::kr(2), skin::rgba(.03f, .04f, .06f, .85f));
        const float filled = max > 0 ? colWidth * (std::min)(1.f, (float)item->spiritCount / (float)max) : 0.f;
        if (filled > 0.f) skin::rounded(skin::Rect{left, y + 5.f * k, filled, 5.f * k}, skin::kr(2), skin::pal::accent);
        y += 26.f * k;
        // The headline stat, and what one more cube (two, mirrored) would make it.
        skin::text(std::wstring(headlineName(*item)) + L" " + oneDecimal(headline(*item)), left, y, 9.f, skin::pal::ink, 0, false, 2.f);
        if (m_selectedUpgradeIndex >= 0 && item->spiritCount < max) {
            Item preview = *item;
            int more = 1;
            if (m_mirror != MirrorOff && sprite && m_pointerOnVoxel) {
                const plasma::Vector<3, int> twin = mirrored(sprite, m_voxelPlacementPosition);
                if (twin != m_voxelPlacementPosition && !solidAt(sprite, twin) && !spiritAt(twin) && attached(sprite, twin))
                    more = 2;
            }
            preview.spiritCount = (std::min)(max, item->spiritCount + more);
            y += 14.f * k;
            skin::text(L"with " + std::to_wstring(preview.spiritCount - item->spiritCount) + L" more: " + oneDecimal(headline(preview)),
                       left, y, 9.f, skin::pal::good, 0, false, 2.f);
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
            skin::text(std::wstring(bench::elementName(e)) + L" x" + std::to_wstring(elements[e]), left, y, 9.f,
                       elementInk(ItemMaterialFireSpirit + e), 0, false, 2.f);
            y += 13.f * k;
        }
        if (plain) {
            skin::text(L"Metal x" + std::to_wstring(plain), left, y, 9.f, skin::pal::muted, 0, false, 2.f);
            y += 13.f * k;
            any = true;
        }
        if (!any) skin::text(L"None yet.", left, y, 9.f, skin::alpha(skin::pal::muted, .8f), 0, false, 2.f);
    } else {
        wrapped(m_engine, L"Cubes of a weapon's own metal and spirit cubes set onto its faces. Each makes the piece a little stronger; a spirit lends its element to combo strikes.",
                left, y - 10.f * k, 9.f, skin::pal::muted, colWidth);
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
            line = gamepad::hint(L"Holding a set cube: a click on the piece moves it.", L"Holding a set cube: A on the piece moves it.");
        } else if (item && m_selectedUpgradeItem.category == ItemCategoryNone) {
            line = L"Each set cube adds a tenth of a level to every stat.";
        }
    }
    if (!line.empty()) wrapped(m_engine, line, 12.f * k, lineY - 9.f * k, 9.f, ink, W - 24.f * k);
    for (int b = 0; b < 4; ++b)
        skin::text(labels[b], m_buttons[b].x + m_buttons[b].w * .5f, m_buttons[b].y + m_buttons[b].h * .5f + 4.f * k, 9.f,
                   m_buttons[b].in(pointer) ? skin::rgba(.85f, .96f, 1.f) : skin::pal::ink, 1, false, 2.f);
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
        wrapped(m_engine, m_game->m_world.createItemName(*item), left, y - 10.f * k, 10.f, skin::rgba(c[0], c[1], c[2]), colWidth);
        y += 32.f * k;
        Item adapted = *item;
        if (!why) adapted.level = (short)level;
        skin::text(L"Level " + std::to_wstring(int(item->level)) + (why ? L"" : L"  >  " + std::to_wstring(int(adapted.level))), left, y, 10.f,
                   skin::pal::ink, 0, false, 2.f);
        y += 16.f * k;
        if (item->category == ItemCategoryWeapon || item->armor() > 0.f) {
            skin::text(std::wstring(headlineName(*item)) + L" " + oneDecimal(headline(*item)) + (why ? L"" : L"  >  " + oneDecimal(headline(adapted))),
                       left, y, 9.f, why ? skin::pal::muted : skin::pal::good, 0, false, 2.f);
            y += 16.f * k;
        }
        y += 8.f * k;
        skin::section(L"COST", left, y, colWidth, false);
        y += 16.f * k;
        if (why) {
            wrapped(m_engine, why, left, y - 10.f * k, 9.f, skin::pal::ember, colWidth);
        } else {
            skin::text(std::to_wstring(cost) + L" platinum", left, y, 10.f, skin::rgba(.78f, .62f, 1.f), 0, false, 2.f);
            y += 15.f * k;
            skin::text(L"In the purse: " + std::to_wstring(player->m_inventory.m_platinumCoins), left, y, 9.f,
                       player->m_inventory.m_platinumCoins >= cost ? skin::pal::muted : skin::pal::bad, 0, false, 2.f);
        }
    } else {
        skin::text(L"Nothing on the bench.", left, y, 10.f, skin::pal::ink, 0, false, 2.f);
        y += 16.f * k;
        wrapped(m_engine, L"A worn or carried weapon, armour, amulet or ring is brought up to its owner's level here, once, for platinum.",
                left, y - 10.f * k, 9.f, skin::pal::muted, colWidth);
    }
    wrapped(m_engine, L"An adapted piece keeps its new level and can't be adapted again.", 14.f * k,
            card.b() + 20.f * k, 8.f, skin::alpha(skin::pal::muted, .8f), W - 28.f * k);
    if (!m_notice.empty() && GetTickCount64() < m_noticeUntil)
        wrapped(m_engine, m_notice, 14.f * k, m_adaptButton.y - 26.f * k, 9.f, m_noticeWarn ? skin::pal::ember : skin::pal::good,
                W - 28.f * k);
    skin::text(L"Adapt", m_adaptButton.x + m_adaptButton.w * .5f, m_adaptButton.y + m_adaptButton.h * .5f + 4.f * k, 11.f,
               can ? skin::pal::ink : skin::alpha(skin::pal::muted, .55f), 1, false, 2.f);
}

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
    m_tabs[0] = m_tabs[1] = Rect{};
    if (bench::adapts(m_benchTag)) {
        const float w = 78.f * k, h = 20.f * k, top = 5.f * k;
        m_tabs[1] = Rect{viewWidth() - 10.f * k - w, top, w, h};
        m_tabs[0] = Rect{m_tabs[1].x - 6.f * k - w, top, w, h};
        const wchar_t *names[2] = {L"Cubes", L"Adapt"};
        for (int t = 0; t < 2; ++t)
            skin::textTab(skin::Rect{m_tabs[t].x, m_tabs[t].y, m_tabs[t].w, m_tabs[t].h}, names[t], t == m_tab, m_tabs[t].in(pointer), false);
    }
    if (m_tab == TabAdapt) drawAdapt(k, origin, pointer);
    else drawCubes(k, origin, pointer);
    skin::flush(false);
}
}
