// Patch 742: the hire card. Included by GuildMenuView.inl inside namespace cube::guild_board, before openTalk.
//
// The player, 2026-12-10, of the strip "Hire for 1 silver and 10 copper / Not now" under a scout's words: "The hire
// pop-up shouldn't just be a button. It should bring up a whole window showing the npc's stats, items,
// abilities, etc."
//
// A guard or scout for hire who has named the fee (TownGuild.cpp hire, the Quote) is answered on this card in
// place of the strip: the adventurer themself turning in a frame, dressed and armed as they stand; their level,
// class and the figures their own body gives (health, damage, armor, resistance, critical chance, tempo);
// every piece they wear and carry, each drawn in a well with its name in its rarity's colour and what it adds;
// what they do once hired (each line is something the game really does: CombatBehavior's weapon fighting,
// guild::companyThreat, PartyDowned's kneeling companion, CompanionBehavior's following and fireside); the
// terms; the fee against the traveler's purse; Hire and Not now. Nothing here is sent or saved: the card reads
// the adventurer the client already holds, and its answer is the strip's own (MenuHire).
namespace {
struct HireCard {
    int selected = 0;
    bool pointerKnown = false;
    float pointerX = 0, pointerY = 0;
    skin::Rect box, hire, leave;
    Creature *figure = nullptr;
    unsigned long long shownFor = 0;
};
HireCard hireCard;
bool hireOpen() { return talk.ui.open && talk.page == PageOffer && talk.offer == 1; }
std::wstring hireTenths(float value, bool percent = false) {
    std::wostringstream out;
    out << std::fixed << std::setprecision(1) << std::floor(value * 10.f + .5f) / 10.f;
    if (percent) out << L"%";
    return out.str();
}
const wchar_t *hireClass(int classType) {
    switch (classType) {
    case ClassWarrior: return L"Warrior";
    case ClassRanger: return L"Ranger";
    case ClassMage: return L"Mage";
    case ClassRogue: return L"Rogue";
    default: return L"Adventurer";
    }
}
const wchar_t *hireSlot(const Item &item, bool offHand) {
    switch (item.category) {
    case ItemCategoryWeapon: return item.id == WeaponShield ? L"Shield" : item.isTwoHanded() ? L"Two-handed" : offHand ? L"Off hand" : L"Weapon";
    case ItemCategoryChest: return L"Chest";
    case ItemCategoryHands: return L"Gloves";
    case ItemCategoryFeet: return L"Boots";
    case ItemCategoryShoulder: return L"Shoulders";
    case ItemCategoryNeck: return L"Amulet";
    case ItemCategoryRing: return L"Ring";
    case ItemCategoryHeadgear: return L"Head";
    default: return L"";
    }
}
struct HireGear { const Item *item; bool offHand; };
std::vector<HireGear> hireGear(const Creature &s) {
    const auto &e = s.m_entityData.equipment;
    const Item *slots[] = {&e.weaponRight, &e.weaponLeft, &e.head, &e.chest, &e.shoulder, &e.hands, &e.feet, &e.neck, &e.ringRight, &e.ringLeft};
    std::vector<HireGear> out;
    for (int i = 0; i < 10; ++i)
        if (slots[i]->category != ItemCategoryNone) out.push_back({slots[i], i == 1 && e.weaponRight.category != ItemCategoryNone});
    return out;
}
struct HireAbility { std::wstring name, words; };
std::vector<HireAbility> hireAbilities(GameController &g, const Creature &s) {
    const auto &e = s.m_entityData.equipment;
    const Item *weapon = nullptr;
    bool ranged = false;
    for (const Item *hand : {&e.weaponRight, &e.weaponLeft}) {
        if (hand->category != ItemCategoryWeapon || hand->id == WeaponShield) continue;
        const bool far_ = hand->id == WeaponBow || hand->id == WeaponCrossbow || hand->id == WeaponBoomerang ||
                          hand->id == WeaponStaff || hand->id == WeaponWand;
        if (!weapon || (far_ && !ranged)) { weapon = hand; ranged = far_; }
    }
    const std::wstring with = weapon ? L" with their " + g.m_world.createItemName(*weapon) : std::wstring();
    std::vector<HireAbility> out;
    if (ranged) out.push_back({L"Marksman", L"Keeps back and strikes your foe from a distance" + with + L"."});
    else out.push_back({L"Front line", L"Closes with your foe and fights hand to hand" + with + L"."});
    out.push_back({L"Bodyguard", L"Turns on anything that attacks you or them."});
    out.push_back({L"Field aid", L"Kneels beside you when you are struck down and gets you back on your feet."});
    out.push_back({L"Road companion", L"Follows wherever you go, and sits down at your campfire."});
    return out;
}
// The adventurer as they stand, turning slowly: the character sheet's figure (CharacterWidget::drawFigure) for
// someone else's body.
void drawHireFigure(GameController &g, const Creature &s, float left, float top, float width, float height) {
    if (width < 20.f || height < 40.f) return;
    if (!hireCard.figure) hireCard.figure = new Creature(-52093);
    Creature &figure = *hireCard.figure;
    figure.m_entityData = s.m_entityData;
    figure.m_entityData.position = plasma::Vector<3, Fixed>(Fixed(0), Fixed(0), Fixed(0));
    figure.m_entityData.velocity = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    figure.m_entityData.acceleration = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    figure.m_entityData.rollTime = 0;
    figure.m_entityData.stunTime = 0;
    figure.m_entityData.binaryToggles = Creature::BinaryToggles();
    figure.m_entityData.flags = 0;
    figure.m_entityData.currentAbility = AbilityNone;
    figure.m_drawnPosition = figure.m_entityData.position;
    figure.m_drawnRotation = plasma::Vector<3, float>(0.f, 0.f, 20.f + float((GetTickCount64() - talk.ui.openedAt) % 18000ull) * .02f);
    figure.m_walkAmplitude = 0.f;
    figure.m_walkPhase += g.m_engine->getFrameTime() * .0075f;
    IDirect3DStateBlock9 *interfaceState = nullptr;
    if (FAILED(g.m_device->CreateStateBlock(D3DSBT_ALL, &interfaceState))) interfaceState = nullptr;
    else interfaceState->Capture();
    D3DRECT area = {LONG(left), LONG(top), LONG(left + width), LONG(top + height)};
    g.m_device->Clear(1, &area, D3DCLEAR_ZBUFFER, 0, 1.f, 0);
    g.m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
    g.m_device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESS);
    plasma::Vector<4, float> lightPositions[PointLightSourceCount];
    plasma::Vector<3, float> lightColors[PointLightSourceCount];
    for (int i = 0; i < PointLightSourceCount; ++i) {
        lightPositions[i] = plasma::Vector<4, float>(0.f, 0.f, 0.f, 0.f);
        lightColors[i] = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    }
    g.m_shader->apply();
    g.m_shader->setPointLights(lightPositions, lightColors);
    g.m_shader->setAlpha(1.f);
    g.m_shader->setShininess(0.f);
    g.m_shader->setMaterialColor(plasma::Vector<4, float>(1.f, 1.f, 1.f, 1.f));
    g.m_shader->setCameraPosition(plasma::Vector<3, float>(0.f, 0.f, 0.f));
    g.m_shader->setLight(plasma::Vector<4, float>(1.f, 1.f, 1.f, 1.f), plasma::Vector<4, float>(.2f, .3f, .4f, 1.f),
                         plasma::Vector<3, float>(.5f, 1.f, 1.5f).normalized(), plasma::Vector<4, float>(.4f, .4f, .4f, 1.f));
    g.m_shader->setFogScale(1.0e9f);
    const float viewportWidth = float(g.m_engine->viewportWidth()), viewportHeight = float(g.m_engine->viewportHeight());
    const float body = (std::min)(3.5f, (std::max)(1.5f, figure.m_entityData.appearance.size[2] * 1.2f));
    const float distance = body * viewportHeight * 1.2071f / (height * .82f);
    plasma::Matrix<float> view;
    view.identity();
    view.translate(0.f, 0.f, distance);
    view.rotateX(-95.f);
    view.rotateZ(45.f);
    const float focal = 1.f / std::tan(.39269909f);
    plasma::Matrix<float> projection;
    for (int i = 0; i < 16; ++i) projection.m_elements[i] = 0.f;
    projection.m_elements[0] = -(focal / (viewportWidth / viewportHeight));
    projection.m_elements[5] = focal;
    projection.m_elements[10] = 1.0001f;
    projection.m_elements[11] = 1.f;
    projection.m_elements[14] = -.10001f;
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((left + width * .5f - viewportWidth * .5f) / viewportWidth * 2.f,
                        (top + height * .5f - viewportHeight * .5f) / viewportHeight * -2.f, 0.f);
    projection = placement * projection;
    figure.m_animationState.addSprites(g.m_shader, view, projection, &g.m_world.m_spriteManager, g.m_engine->getFrameTime(),
                                       plasma::Vector<4, float>(1.f, 1.f, 1.f, 1.f), Fixed(0), Fixed(0), 0, 0);
    g.m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g.m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
    if (interfaceState) { interfaceState->Apply(); interfaceState->Release(); }
}
void hireAnswer(GameController &g, int button) {
    if (button == 0) {
        const int purse = g.m_player ? g.m_player->m_inventory.m_copperBalance : 0;
        if (purse < talk.fee) { if (g.m_player) g.playSound(SoundHumanVoice01, g.m_player->m_entityData.position, 1.f, 1.f); return; }
        choose(g, ChoiceAgree);
    } else choose(g, ChoiceLeave);
}
bool hireKey(GameController &g, unsigned char k) {
    if (k == VK_ESCAPE) { hireAnswer(g, 1); return true; }
    if (k == VK_LEFT || k == VK_RIGHT || k == VK_UP || k == VK_DOWN || k == VK_TAB) hireCard.selected ^= 1;
    else if (k == VK_RETURN) hireAnswer(g, hireCard.selected);
    // The key that spoke to them answers the card only once the card has stood a moment.
    else if (int(k) == controls::binding("interact") && GetTickCount64() - talk.ui.openedAt >= 350) hireAnswer(g, hireCard.selected);
    return true;
}
bool hireClick(GameController &g) {
    const auto &c = hireCard;
    if (inside(g, c.hire.x, c.hire.y, c.hire.w, c.hire.h)) hireAnswer(g, 0);
    else if (inside(g, c.leave.x, c.leave.y, c.leave.w, c.leave.h) || !inside(g, c.box.x, c.box.y, c.box.w, c.box.h)) hireAnswer(g, 1);
    return true;
}
void drawHire(GameController &g) {
    Creature *s = g.m_world.creatureByID(talk.speaker);
    if (!s || !g.m_player) return;
    auto &card = hireCard;
    auto &me = *g.m_player;
    const int purse = me.m_inventory.m_copperBalance;
    const bool enough = purse >= talk.fee;
    if (card.shownFor != talk.ui.openedAt) { card.shownFor = talk.ui.openedAt; card.selected = enough ? 0 : 1; card.pointerKnown = false; }
    auto &st = skin::state();
    const float keepAlpha = st.alpha, keepK = st.k;
    skin::useEngine(g.m_engine);
    st.k = (std::min)(st.k, (std::max)(.5f, (float(g.m_windowHeight) - 16.f) / 474.f));
    st.k = (std::min)(st.k, (std::max)(.5f, (float(g.m_windowWidth) - 24.f) / 610.f));
    const float k = st.k;
    const auto gear = hireGear(*s);
    const auto abilities = hireAbilities(g, *s);
    const std::wstring terms = L"The fee is paid once and is not returned. They travel with you until you send them home at a guild hall.";
    const float W = 610.f * k, pad = 16.f * k, headerH = 46.f * k;
    const float figW = 150.f * k, colGap = 16.f * k, statsW = 172.f * k;
    const float statsX0 = pad + figW + colGap, gearX0 = statsX0 + statsW + colGap, gearW = W - pad - gearX0;
    const float bodyTop = headerH + 12.f * k, bodyH = 206.f * k;
    const float nameW = 128.f * k, wordsW = W - 2 * pad - nameW;
    std::vector<std::vector<std::wstring>> abilityLines;
    float abilityH = 0.f;
    for (const auto &a : abilities) {
        abilityLines.push_back(dialog_menu::wrapText(a.words, 9.f, wordsW, 2));
        abilityH += (std::max)(size_t(1), abilityLines.back().size()) * 13.f * k + 4.f * k;
    }
    const auto termLines = dialog_menu::wrapText(terms, 8.5f, W - 2 * pad, 2);
    const float abilitiesTop = bodyTop + bodyH + 12.f * k;
    const float termsTop = abilitiesTop + 18.f * k + abilityH + 4.f * k;
    const float foot = termsTop + float(termLines.size()) * 12.f * k + 6.f * k;
    const float H = foot + 58.f * k;
    const float x = std::floor((float(g.m_windowWidth) - W) * .5f), y = std::floor((std::max)(8.f, (float(g.m_windowHeight) - H) * .5f));
    card.box = skin::Rect{x, y, W, H};
    skin::card(card.box, 46, 4);
    // The frame they stand in.
    const skin::Rect frame{x + pad, y + bodyTop, figW, bodyH};
    skin::rounded(frame, skin::kr(5), skin::rgba(.05f, .07f, .11f, .78f), skin::rgba(.10f, .14f, .22f, .78f));
    skin::outline(frame, skin::kr(5), skin::alpha(skin::pal::rim, .55f));
    // The figures.
    struct Row { const wchar_t *label; std::wstring value; skin::Color tone; };
    const skin::Color white = skin::pal::ink, muted = skin::pal::muted;
    const Row rows[] = {
        {L"Level", std::to_wstring(int(s->m_entityData.level)), white},
        {L"Class", hireClass(s->m_entityData.classType), white},
        {L"Health", hireTenths(s->maxHP()), skin::rgba(1.f, .52f, .52f)},
        {L"Damage", hireTenths(s->attackPower()), skin::rgba(.55f, 1.f, 1.f)},
        {L"Armor", hireTenths(s->armor()), skin::rgba(.62f, .80f, 1.f)},
        {L"Resistance", hireTenths(s->resistance()), skin::rgba(.62f, .80f, 1.f)},
        {L"Critical chance", hireTenths(s->criticalChance() * 100.f, true), skin::rgba(1.f, .82f, .35f)},
        {L"Tempo", hireTenths(s->tempo() * 100.f, true), skin::rgba(1.f, .92f, .45f)}};
    const float sx = x + statsX0, statStep = 22.f * k, statTop = y + bodyTop + 22.f * k;
    skin::section(L"STATS", sx, y + bodyTop + 9.f * k, statsW, true);
    for (int i = 0; i < 8; ++i)
        skin::fill(sx, statTop + float(i) * statStep + 17.f * k, statsW, (std::max)(1.f, std::floor(k)), skin::rgba(.55f, .62f, .74f, .18f));
    // Their gear, each piece in a well.
    const float gx = x + gearX0, gearTop = y + bodyTop + 22.f * k;
    const int pieces = int(gear.size());
    const float gearStep = pieces > 7 ? (bodyH - 24.f * k) / float(pieces) : 26.f * k;
    const float wellSide = (std::min)(22.f * k, gearStep - 2.f * k);
    skin::section(L"GEAR", gx, y + bodyTop + 9.f * k, gearW, true);
    for (int i = 0; i < pieces; ++i)
        skin::well(skin::Rect{gx, gearTop + float(i) * gearStep, wellSide, wellSide}, false, gear[size_t(i)].item->rarity, false);
    skin::section(L"ABILITIES", x + pad, y + abilitiesTop + 9.f * k, W - 2 * pad, true);
    skin::divider(x + pad, y + foot, W - 2 * pad);
    // The buttons.
    const auto pointer = g.m_engine->getPointer();
    const bool moved = card.pointerKnown && (pointer[0] != card.pointerX || pointer[1] != card.pointerY);
    card.pointerKnown = true; card.pointerX = float(pointer[0]); card.pointerY = float(pointer[1]);
    card.leave = skin::Rect{x + W - pad - 124.f * k, y + H - pad - 26.f * k, 124.f * k, 26.f * k};
    card.hire = skin::Rect{card.leave.x - 10.f * k - 112.f * k, card.leave.y, 112.f * k, 26.f * k};
    if (moved && inside(g, card.hire.x, card.hire.y, card.hire.w, card.hire.h)) card.selected = 0;
    if (moved && inside(g, card.leave.x, card.leave.y, card.leave.w, card.leave.h)) card.selected = 1;
    skin::button(card.hire, card.selected == 0, false, enough);
    skin::button(card.leave, card.selected == 1, false, false);
    skin::flush(true, true);

    // The words.
    const bool scout = (s->m_entityData.questZone[2] & 255) == guild::Scout || s->m_entityData.classType == ClassRanger;
    std::wstring name = widenString(std::string(s->m_entityData.name, strnlen(s->m_entityData.name, sizeof(s->m_entityData.name))));
    if (name.empty()) name = scout ? L"Guild scout" : L"Guild guard";
    const std::wstring town = townName(g, townKey(talk.townX, talk.townY));
    skin::text(name, x + pad, y + 20.f * k, 13.f, white, 0, true, 2.f);
    skin::text(std::wstring(scout ? L"Guild scout for hire" : L"Guild guard for hire") + (town.empty() ? L"" : L", " + town),
               x + pad, y + 37.f * k, 9.f, skin::pal::gold, 0, true, 2.f);
    skin::text(L"Level " + std::to_wstring(int(s->m_entityData.level)) + L" " + hireClass(s->m_entityData.classType),
               x + W - pad, y + 20.f * k, 10.f, muted, 2, true, 2.f);
    for (int i = 0; i < 8; ++i) {
        const float base = statTop + float(i) * statStep + 11.f * k;
        skin::text(rows[i].label, sx, base, 10.f, white, 0, true, 2.f);
        skin::text(rows[i].value, sx + statsW, base, 10.f, rows[i].tone, 2, true, 2.f);
    }
    const wchar_t *statNames[] = {L"Damage", L"Armor", L"Resistance", L"HP", L"Haste", L"Critical", L"Regen"};
    for (int i = 0; i < pieces; ++i) {
        const Item &item = *gear[size_t(i)].item;
        const float rowY = gearTop + float(i) * gearStep, tx = gx + wellSide + 8.f * k;
        const auto tone = item.textColor();
        std::wstring title = g.m_world.createItemName(item);
        if (title.empty()) title = hireSlot(item, gear[size_t(i)].offHand);
        const bool two = gearStep >= 24.f * k;
        skin::text(dialog_menu::fitLabel(title, 9.5f, gx + gearW - tx), tx, rowY + (two ? 9.f : 13.f) * k, 9.5f,
                   skin::rgba(tone[0], tone[1], tone[2], 1.f), 0, true, 2.f);
        if (two) {
            const auto main = wollay::mainGearStat(item);
            const int value = wollay::gearTenths(item, main);
            const bool percent = main == wollay::Haste || main == wollay::Critical;
            std::wstring under = hireSlot(item, gear[size_t(i)].offHand);
            if (value) under += (under.empty() ? L"" : L"   ") + std::wstring(statNames[main]) + L" " + hireTenths(float(value) / 10.f, percent);
            skin::text(under, tx, rowY + 20.f * k, 8.f, muted, 0, true, 2.f);
        }
    }
    if (!pieces) skin::text(L"Carries nothing of note.", gx, gearTop + 12.f * k, 9.f, muted, 0, true, 2.f);
    float ay = y + abilitiesTop + 18.f * k + 11.f * k;
    for (size_t i = 0; i < abilities.size(); ++i) {
        skin::text(abilities[i].name, x + pad, ay, 9.5f, skin::rgba(.55f, .90f, 1.f), 0, true, 2.f);
        for (size_t n = 0; n < abilityLines[i].size(); ++n)
            skin::text(abilityLines[i][n], x + pad + nameW, ay + float(n) * 13.f * k, 9.f, white, 0, true, 2.f);
        ay += (std::max)(size_t(1), abilityLines[i].size()) * 13.f * k + 4.f * k;
    }
    for (size_t n = 0; n < termLines.size(); ++n)
        skin::text(termLines[n], x + pad, y + termsTop + 9.f * k + float(n) * 12.f * k, 8.5f, muted, 0, true, 2.f);
    skin::text(L"Fee  " + guild::coinWords(talk.fee), x + pad, y + foot + 22.f * k, 11.f, enough ? skin::pal::gold : skin::pal::bad, 0, true, 2.f);
    skin::text((enough ? L"Your purse: " : L"You have only ") + guild::coinLabel(purse), x + pad, y + foot + 40.f * k, 9.f,
               enough ? muted : skin::pal::bad, 0, true, 2.f);
    skin::text(L"Hire", card.hire.cx(), card.hire.y + card.hire.h * .5f + 4.f * k, 10.f, enough ? white : muted, 1, true, 2.f);
    skin::text(gamepad::hint(L"Not now  Esc", L"Not now  B"), card.leave.cx(), card.leave.y + card.leave.h * .5f + 4.f * k, 10.f, white, 1, true, 2.f);
    st.alpha = keepAlpha; st.k = keepK;

    // Each piece in its well, then the adventurer in the frame.
    g.m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0xffffffff, 1.f, 0);
    g.m_shader->apply();
    g.m_shader->setLight(plasma::Vector<4, float>(1, 1, 1, 1), plasma::Vector<4, float>(.2f, .3f, .4f, 1),
                         plasma::Vector<3, float>(.5f, .4f, -.6f).normalized(), plasma::Vector<4, float>(.4f, .4f, .4f, 1));
    plasma::Vector<4, float> lights[16]; plasma::Vector<3, float> colours[16];
    for (int i = 0; i < 16; ++i) { lights[i] = {0, 0, 0, 0}; colours[i] = {0, 0, 0}; }
    g.m_shader->setPointLights(lights, colours);
    g.m_shader->setMaterialColor({1, 1, 1, 1});
    for (int i = 0; i < pieces; ++i)
        g.drawItem(gx + wellSide * .5f, gearTop + float(i) * gearStep + wellSide * .5f, plasma::Vector<3, float>(-100.f, 0.f, 30.f),
                   .072f * wellSide / 132.f, gear[size_t(i)].item, 0.f);
    g.m_device->SetRenderState(D3DRS_ZENABLE, FALSE);
    drawHireFigure(g, *s, frame.x, frame.y, frame.w, frame.h);
}
}
