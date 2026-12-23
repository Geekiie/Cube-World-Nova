// CharacterWidget draws the character sheet (2.2.6): the Gear page, with the player's own figure
// standing between the equipment slots, and the Stats page, with the statistics grouped under
// Character, Offense and Defense, each row with a small pixel icon.
#include "cube/widgets/CharacterWidget.h"
#include "cube/DefaultBlocks.h"
#include "cube/Animation.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/MageSchools.h"
#include "cube/CubeShader.h"
#include "cube/GameController.h"
#include "cube/NovaSkin.h"
#include "cube/GuildEmblem.h"
#include "cube/GuildBoardView.h"
#include "cube/SoundIds.h"
#include "cube/StatCurves.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Node.h"
#include "plasma/StringConversion.h"
#include <algorithm>
#include <math.h>
#include <sstream>
namespace cube {
namespace {
// Pixel icons for the Stats page, 7 x 7 ('#' lit).
const char *const IconHeart[] = {" ## ## ", "#######", "#######", "#######", " ##### ", "  ###  ", "   #   "};
const char *const IconSword[] = {"     ##", "    ###", "   ### ", "#####  ", " ###   ", " ##    ", "#  #   "};
const char *const IconShield[] = {"#######", "#######", "#######", "#######", " ##### ", "  ###  ", "   #   "};
const char *const IconDrop[] = {"   #   ", "  ###  ", " ##### ", "#######", "#######", " ##### ", "  ###  "};
const char *const IconStar[] = {"   #   ", "  ###  ", "#######", " ##### ", " ##### ", "## # ##", "#     #"};
const char *const IconBolt[] = {"   ### ", "  ###  ", " ###   ", "###### ", "  ###  ", " ###   ", " #     "};
const char *const IconPlus[] = {"  ###  ", "  ###  ", "#######", "#######", "#######", "  ###  ", "  ###  "};
const char *const IconCrown[] = {"#  #  #", "## # ##", "#######", "#######", "#######", "       ", "#######"};

// Drawn with pixels of p screen pixels (the menus' scale, at least 1).
void icon(const char *const *rows, float x, float y, const skin::Color &c)
{
    const float p = (std::max)(1.f, std::floor(skin::state().scale * 1.5f + .5f));
    for (int r = 0; r < 7; ++r)
        for (int k = 0; k < 7; ++k)
            if (rows[r][k] == '#') {
                skin::fill(x + (k - 1) * p, y + (r - 1) * p, 3 * p, 3 * p, skin::rgba(.02f, .03f, .05f, .55f));
            }
    for (int r = 0; r < 7; ++r)
        for (int k = 0; k < 7; ++k)
            if (rows[r][k] == '#')
                skin::fill(x + k * p, y + r * p, p, p, r < 2 ? skin::lift(c, 1.15f) : c);
}

std::wstring tenths(float value)
{
    std::wstringstream text;
    text << roundTenth(value);
    return text.str();
}

std::wstring classLine(const Creature &player)
{
    std::wstringstream text;
    text << L"Level " << player.m_entityData.level;
    switch (player.m_entityData.classType) {
    case ClassWarrior:
        text << L" Warrior";
        if (player.m_entityData.specialization == SpecializationBerserker)
            text << L" | Berserker";
        else if (player.m_entityData.specialization == SpecializationGuardian)
            text << L" | Guardian";
        break;
    case ClassRanger:
        text << L" Ranger";
        if (player.m_entityData.specialization == SpecializationSniper)
            text << L" | Sniper";
        else if (player.m_entityData.specialization == SpecializationScout)
            text << L" | Scout";
        break;
    case ClassRunekeeper:
        text << (player.m_entityData.specialization == SpecializationSeer ? L" Runekeeper | Seer" : L" Runekeeper | Warden");
        break;
    case ClassRogue:
        text << L" Rogue";
        if (player.m_entityData.specialization == SpecializationAssassin)
            text << L" | Assassin";
        else if (player.m_entityData.specialization == SpecializationNinja)
            text << L" | Ninja";
        break;
    case ClassMage:
        text << L" Mage";
        if (player.m_entityData.specialization == SpecializationFire)
            text << L" | Fire";
        else if (player.m_entityData.specialization == SpecializationWater)
            text << L" | Water";
        else // 2.2.19: the earth and electric schools (MageSchools.h)
            text << L" | " << mage::schoolName(player.m_entityData.specialization);
        break;
    }
    return text.str();
}

// A rating's colour: grey below 0.8, white, green from 1.1, blue from 1.2, purple from 1.5 and
// yellow from 1.8 (Alpha's steps).
skin::Color ratingColor(float rating)
{
    if (rating < 0.8f) return skin::rgba(.7f, .7f, .7f);
    if (rating < 1.1f) return skin::rgba(1.f, 1.f, 1.f);
    if (rating < 1.2f) return skin::rgba(.3f, 1.f, .3f);
    if (rating < 1.5f) return skin::rgba(.45f, .55f, 1.f);
    if (rating < 1.8f) return skin::rgba(.72f, .40f, 1.f);
    return skin::rgba(1.f, 1.f, .25f);
}

// Both weapons' power against the level, halved without a two-handed weapon.
float weaponRating(Creature &player)
{
    float rating = 0.0f;
    Equipment &equipment = player.m_entityData.equipment;
    const float base = itemPowerScale((float)player.m_entityData.level, ItemRarityWhite);
    if (equipment.weaponLeft.category == ItemCategoryWeapon)
        rating += itemPowerScale(equipment.weaponLeft.level, equipment.weaponLeft.rarity) / base;
    if (equipment.weaponRight.category == ItemCategoryWeapon)
        rating += itemPowerScale(equipment.weaponRight.level, equipment.weaponRight.rarity) / base;
    if (!player.hasTwoHandedWeapon())
        rating *= 0.5f;
    return rating;
}

// The armour pieces' power against the level: shoulders, the chest twice, hands and feet, over five.
float armorRating(Creature &player)
{
    float rating = 0.0f;
    Equipment &equipment = player.m_entityData.equipment;
    const float base = itemPowerScale((float)player.m_entityData.level, ItemRarityWhite);
    if (equipment.shoulder.category == ItemCategoryShoulder)
        rating += itemPowerScale(equipment.shoulder.level, equipment.shoulder.rarity) / base;
    if (equipment.chest.category == ItemCategoryChest)
        rating += itemPowerScale(equipment.chest.level, equipment.chest.rarity) * 2.0f / base;
    if (equipment.hands.category == ItemCategoryHands)
        rating += itemPowerScale(equipment.hands.level, equipment.hands.rarity) / base;
    if (equipment.feet.category == ItemCategoryFeet)
        rating += itemPowerScale(equipment.feet.level, equipment.feet.rarity) / base;
    return rating / 5.0f;
}
}

CharacterWidget::CharacterWidget(plasma::Engine *engine, plasma::Node *node, GameController *game)
    : Widget(engine, node)
{
    m_game = game;
}

CharacterWidget::~CharacterWidget()
{
    delete m_figure;
}

// Left column (armour): head, shoulders, chest, hands, feet, centred on the six rows of the
// right column (accessories): neck, the two rings, light, special, pet. The main hand and the
// off hand stand side by side under the figure.
void CharacterWidget::slotPlace(int index, float size, float &x, float &y)
{
    const float right = float(SheetWidth - SlotInset) - size;
    const float half = float(SlotPitch) * .5f;
    switch (index) {
    case EquipmentButtonHead: x = float(SlotInset); y = SlotTop + half; return;
    case EquipmentButtonShoulder: x = float(SlotInset); y = SlotTop + half + SlotPitch; return;
    case EquipmentButtonChest: x = float(SlotInset); y = SlotTop + half + 2 * SlotPitch; return;
    case EquipmentButtonHands: x = float(SlotInset); y = SlotTop + half + 3 * SlotPitch; return;
    case EquipmentButtonFeet: x = float(SlotInset); y = SlotTop + half + 4 * SlotPitch; return;
    case EquipmentButtonNeck: x = right; y = float(SlotTop); return;
    case EquipmentButtonRingLeft: x = right; y = float(SlotTop + SlotPitch); return;
    case EquipmentButtonRingRight: x = right; y = float(SlotTop + 2 * SlotPitch); return;
    case EquipmentButtonLamp: x = right; y = float(SlotTop + 3 * SlotPitch); return;
    case EquipmentButtonSpecial: x = right; y = float(SlotTop + 4 * SlotPitch); return;
    case EquipmentButtonPet: x = right; y = float(SlotTop + 5 * SlotPitch); return;
    case EquipmentButtonWeaponRight: x = SheetWidth * .5f - size - 10.f; y = float(SlotTop + 5 * SlotPitch); return;
    case EquipmentButtonWeaponLeft: x = SheetWidth * .5f + 10.f; y = float(SlotTop + 5 * SlotPitch); return;
    default: x = float(SlotInset); y = float(SlotTop); return;
    }
}

// The page tabs at the right of the header strip: Gear and Stats. A click on one opens it.
bool CharacterWidget::pageTabs(bool clicked)
{
    const plasma::Vector<2, float> pointer = getPointerOffset();
    const wchar_t *labels[2] = {L"Gear", L"Stats"};
    bool changed = false;
    const float s = skin::state().scale;
    for (int k = 0; k < 2; ++k) {
        const skin::Rect q{viewWidth() - (14.f + 60.f * (2 - k) + 4.f * (1 - k)) * s, 5.f * s, 60.f * s, 20.f * s};
        const bool over = pointer[0] >= q.x && pointer[0] < q.r() && pointer[1] >= q.y && pointer[1] < q.b();
        if (over && clicked && m_page != k) {
            m_page = k;
            changed = true;
            m_game->playSound(SoundMenuTab);
        }
        skin::textTab(q, labels[k], m_page == k, over, false);
    }
    return changed;
}

// The sheet: the header (the character's name, the page tabs), then the page.
void CharacterWidget::draw()
{
    Creature *player = m_game->m_player;
    if (!player)
        return;
    skin::useEngine(m_engine);
    if (ui_style::vanilla()) {
        // Alpha's separate statistics panel. The world character remains visible
        // between the two columns of equipment, so no duplicate portrait here.
        const float k = skin::K();
        const auto white=skin::rgba(1,1,1);
        auto line=[&](std::wstring t,float y) {
            skin::text(t,10.f*k,y*k,skin::fitSize(t,12.f,240.f*k),white,0,false,3.f);
        };
        line(widenString(std::string(player->m_entityData.name)),20.f);
        line(classLine(*player),40.f);
        auto stat=[&](float y,const wchar_t *name,const std::wstring &value,skin::Color color) {
            skin::text(name,10.f*k,y*k,skin::fitSize(name,10.f,133.f*k),white,0,false,2.f);
            skin::text(value,250.f*k,y*k,skin::fitSize(value,10.f,102.f*k),color,2,false,2.f);
        };
        stat(60,L"Level",std::to_wstring(player->m_entityData.level),white);
        stat(76,L"HP",tenths(player->maxHP()),white);
        stat(92,L"Armor",tenths(player->armor()),white);
        stat(108,L"Resi",tenths(player->resistance()),white);
        stat(124,L"Crit",tenths(100.f*player->criticalChance())+L"%",white);
        stat(140,L"Tempo",tenths(100.f*player->tempo())+L"%",white);
        float raw=player->regeneration();
        stat(156,L"Reg",tenths(100.f+10.f*raw/std::pow(2.f,(player->m_entityData.level-1)*.25f))+L"% ("+tenths(raw)+L")",white);
        const float weapon=weaponRating(*player), armour=armorRating(*player);
        stat(176,L"Weapon Rating",std::to_wstring(int(weapon*100+.5f))+L"%",ratingColor(weapon));
        stat(192,L"Armor Rating",std::to_wstring(int(armour*100+.5f))+L"%",ratingColor(armour));
        skin::flush(false);
        return;
    }
    const bool down = m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT);
    const bool clicked = down && !m_wasDown;
    m_wasDown = down;
    std::wstring name = widenString(std::string(player->m_entityData.name));
    if (name.empty())
        name = L"Character";
    const float k = skin::state().scale;
    float size = 12.f;
    // 2.2.222: the rank emblem's room comes off the name's too, so it never sits on the Gear/Stats tabs.
    const float room = viewWidth() - (160.f + (guild_board::rank() >= 0 ? 26.f : 0.f)) * k;
    const float width = skin::textWidth(name, size);
    if (width > room && width > 0.f)
        size *= room / width;
    skin::text(name, 14.f * k, 21.f * k, size, skin::rgba(1.f, 1.f, 1.f), 0, false, 2.f);
    // 2.2.11: the traveler's guild rank emblem beside the name (GuildEmblem.h; the one roll of every hall).
    if (guild_board::rank() >= 0) {
        guild_emblem::draw(14.f * k + skin::textWidth(name, size) + 8.f * k, 7.f * k, 18.f * k, guild_board::rank());
        skin::flush(false);
    }
    pageTabs(clicked);
    if (m_page == PageStats)
        drawStats();
    else
        drawGear(clicked);
    skin::flush(false);
}

// The Gear page: the class line over the figure, which a drag with the left button turns.
void CharacterWidget::drawGear(bool clicked)
{
    Creature &player = *m_game->m_player;
    const float k = skin::state().scale;
    const float left = (float(SlotInset) + 58.f) * k, right = viewWidth() - (float(SlotInset) + 58.f) * k;
    const float top = 40.f * k, bottom = (float(SlotTop + 5 * SlotPitch) - 8.f) * k;
    skin::text(classLine(player), viewWidth() * .5f, top + 18.f * k, 10.f, skin::pal::ink, 1, false, 2.f);
    // A soft floor under the figure.
    const float cx = viewWidth() * .5f, floor = bottom - 16.f * k;
    skin::rounded(cx - 62.f * k, floor - 5.f * k, 124.f * k, 10.f * k, skin::kr(5), skin::rgba(.02f, .03f, .05f, .0f),
                  skin::rgba(.02f, .03f, .05f, .35f));
    skin::rounded(cx - 40.f * k, floor - 3.f * k, 80.f * k, 6.f * k, skin::kr(3), skin::rgba(.02f, .03f, .05f, .30f),
                  skin::rgba(.02f, .03f, .05f, .30f));
    skin::flush(false);
    // Turning the figure: a drag that starts on it (with nothing carried).
    const plasma::Vector<2, float> pointer = getPointerOffset();
    const bool over = pointer[0] >= left && pointer[0] < right && pointer[1] >= top + 38.f * k && pointer[1] < bottom;
    if (clicked && over && m_game->m_player->m_inventory.m_cursor.quantity == 0)
        m_turning = true;
    if (!m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT))
        m_turning = false;
    if (m_turning)
        m_figureYaw -= m_engine->getPointerDelta()[0] * 0.8f;
    const plasma::Vector<2, float> content = getContentPosition();
    drawFigure(content[0] + left, content[1] + top + 38.f * k, right - left, bottom - top - 38.f * k);
}

// The player's figure, posed at rest from a copy of its entity data (equipment, appearance), lit
// like the character list's previews and placed in the given window rectangle.
void CharacterWidget::drawFigure(float left, float top, float width, float height)
{
    Creature *player = m_game->m_player;
    if (!player || width < 20.f || height < 40.f)
        return;
    if (!m_figure)
        m_figure = new Creature(-52091);
    Creature &figure = *m_figure;
    figure.m_entityData = player->m_entityData;
    figure.m_entityData.position = plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(0));
    figure.m_entityData.velocity = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    figure.m_entityData.acceleration = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
    figure.m_entityData.rollTime = 0;
    figure.m_entityData.stunTime = 0;
    figure.m_entityData.binaryToggles = Creature::BinaryToggles();
    figure.m_entityData.flags = 0;
    figure.m_entityData.currentAbility = AbilityNone;
    figure.m_drawnPosition = figure.m_entityData.position;
    figure.m_drawnRotation = plasma::Vector<3, float>(0.0f, 0.0f, m_figureYaw);
    figure.m_walkAmplitude = 0.0f;
    figure.m_walkPhase += m_engine->getFrameTime() * 0.0075f;

    // 2.2.11 (the player: with Gear open every bag icon turned grey and the light changed; Stats was
    // right): the figure's light (from (0.5, 1, 1.5), behind the icons' faces), fog, camera and
    // render states were left on the device, and the bag's items, drawn after the sheet with the
    // interface's light, came out lit from behind. Everything the figure changes (render and
    // texture-stage states, shaders and their constants) is captured here and handed back below.
    IDirect3DStateBlock9 *interfaceState = nullptr;
    if (FAILED(m_game->m_device->CreateStateBlock(D3DSBT_ALL, &interfaceState)))
        interfaceState = nullptr;
    else
        interfaceState->Capture();
    // The figure's own depth: the world's depth under the sheet is cleared.
    D3DRECT area = {LONG(left), LONG(top), LONG(left + width), LONG(top + height)};
    m_game->m_device->Clear(1, &area, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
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
    m_game->m_shader->setAlpha(1.0f);
    m_game->m_shader->setShininess(0.0f);
    m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
    m_game->m_shader->setCameraPosition(plasma::Vector<3, float>(0.0f, 0.0f, 0.0f));
    m_game->m_shader->setLight(
        plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), plasma::Vector<4, float>(0.2f, 0.3f, 0.4f, 1.0f),
        plasma::Vector<3, float>(0.5f, 1.0f, 1.5f).normalized(), plasma::Vector<4, float>(0.4f, 0.4f, 0.4f, 1.0f));
    m_game->m_shader->setFogScale(1.0e9f);

    // Seen as the character list sees its characters (tilted by -95 degrees, turned by 45), from
    // the distance at which the body fills about 86% of the rectangle's height.
    const float viewportWidth = (float)m_engine->viewportWidth(), viewportHeight = (float)m_engine->viewportHeight();
    const float body = (std::min)(3.5f, (std::max)(1.5f, figure.m_entityData.appearance.size[2] * 1.2f));
    const float distance = body * viewportHeight * 1.2071f / (height * 0.86f);
    plasma::Matrix<float> view;
    view.identity();
    view.translate(0.0f, 0.0f, distance);
    view.rotateX(-95.0f);
    view.rotateZ(45.0f);
    float focal = 1.0f / tan(0.39269909f);
    plasma::Matrix<float> projection;
    for (int i = 0; i < 16; i++)
        projection.m_elements[i] = 0.0f;
    projection.m_elements[0] = -(focal / (viewportWidth / viewportHeight));
    projection.m_elements[5] = focal;
    projection.m_elements[10] = 1.0001f;
    projection.m_elements[11] = 1.0f;
    projection.m_elements[14] = -0.10001f;
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((left + width * 0.5f - viewportWidth * 0.5f) / viewportWidth * 2.0f,
                        (top + height * 0.5f - viewportHeight * 0.5f) / viewportHeight * -2.0f, 0.0f);
    projection = placement * projection;
    figure.m_animationState.addSprites(m_game->m_shader, view, projection, &m_game->m_world.m_spriteManager,
                                       m_engine->getFrameTime(), plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f),
                                       Fixed(0), Fixed(0), 0, 0);
    m_game->m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
    if (interfaceState) {
        interfaceState->Apply();
        interfaceState->Release();
    }
}

// The Stats page: three sections of rows, each an icon, a label at the left and the value at the
// right.
void CharacterWidget::drawStats()
{
    Creature &player = *m_game->m_player;
    const float k = skin::state().scale;
    const float x = 18.f * k, w = viewWidth() - 36.f * k;
    float y = 56.f * k;
    auto row = [&](const char *const *glyph, const skin::Color &tone, const wchar_t *label, const std::wstring &value,
                   const skin::Color &valueTone) {
        icon(glyph, x + 2.f * k, y - 10.f * k, tone);
        skin::text(label, x + 20.f * k, y, 10.f, skin::pal::ink, 0, false, 2.f);
        skin::text(value, x + w, y, 10.f, valueTone, 2, false, 2.f);
        skin::fill(x, y + 5.f * k, w, (std::max)(1.f, k), skin::rgba(.55f, .62f, .74f, .18f));
        y += 20.f * k;
    };
    const skin::Color white = skin::rgba(1.f, 1.f, 1.f);
    skin::section(L"CHARACTER", x, y, w, false);
    y += 18.f * k;
    row(IconCrown, skin::rgba(1.f, .85f, .35f), L"Level", std::to_wstring(player.m_entityData.level), white);
    {
        std::wstring line = classLine(player);
        const size_t space = line.find(L' ', 6);
        row(IconStar, skin::rgba(.75f, .80f, .95f), L"Class", space == std::wstring::npos ? line : line.substr(space + 1), white);
    }
    y += 6.f * k;
    skin::section(L"OFFENSE", x, y, w, false);
    y += 18.f * k;
    row(IconStar, skin::rgba(1.f, .82f, .35f), L"Critical chance", tenths(player.criticalChance() * 100.0f) + L"%", white);
    row(IconBolt, skin::rgba(1.f, .92f, .45f), L"Tempo", tenths(player.tempo() * 100.0f) + L"%", white);
    {
        const float rating = weaponRating(player);
        row(IconSword, ratingColor(rating), L"Weapon rating", std::to_wstring((int)(rating * 100.0f + 0.5f)) + L"%",
            ratingColor(rating));
    }
    y += 6.f * k;
    skin::section(L"DEFENSE", x, y, w, false);
    y += 18.f * k;
    row(IconHeart, skin::rgba(1.f, .38f, .38f), L"Health", tenths(player.maxHP()), white);
    row(IconShield, skin::rgba(.55f, .75f, 1.f), L"Armor", tenths(player.armor()), white);
    row(IconDrop, skin::rgba(.45f, .85f, 1.f), L"Resistance", tenths(player.resistance()), white);
    {
        // The regeneration: a percentage of the level's base (100 plus ten times the player's,
        // over the level curve 2^((level - 1) / 4)). 2.2.222: the raw value is no longer shown beside it.
        const float raw = player.regeneration();
        const float percent = raw * 10.0f / pow(2.0f, (player.m_entityData.level - 1) * 0.25f) + 100.0f;
        row(IconPlus, skin::rgba(.5f, .95f, .5f), L"Regeneration", tenths(percent) + L"%", white);
    }
    {
        const float rating = armorRating(player);
        row(IconShield, ratingColor(rating), L"Armor rating", std::to_wstring((int)(rating * 100.0f + 0.5f)) + L"%",
            ratingColor(rating));
    }
    skin::flush(false);
}

// Rounds to one decimal, halves away from zero (the item descriptions' statistics); a negative
// value that rounds to zero gives 0, not -0.
float roundTenth(float value)
{
    if (value < 0.0f) {
        float rounded = -roundTenth(-value);
        if (rounded == 0.0f)
            rounded = 0.0f;
        return rounded;
    }
    return (int)(value * 10.0f + 0.5f) * 0.1f;
}
}
