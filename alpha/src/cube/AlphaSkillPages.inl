// Included in skill_view. Alpha uses the same book, hit rectangles, points
// and loadouts as Nova. Only the artwork changes with the interface setting.
static plasma::Texture *alphaTravelIcon(GameController &g, const Node &n)
{
    switch (n.id) {
    case 40: return g.m_skillIcons[SkillPetTaming];
    case 42: return g.m_skillIcons[SkillPetRiding];
    case 30: return g.m_skillIcons[SkillClimbing];
    case 32: return g.m_skillIcons[SkillHangGliding];
    case 31: return g.m_skillIcons[SkillSwimming];
    case 34: return g.m_skillIcons[SkillBoatDriving];
    default: return nullptr;
    }
}
static void alphaPlate(const skin::Rect &q, bool over, bool open, int rank, int committed, bool ultimate)
{
    using namespace skin::vanilla;
    const auto frame = over || rank > committed ? tone::cyan : rank ? tone::green :
                       open ? tone::white : skin::rgba(.50f,.50f,.50f,1.f);
    if (ultimate) box(skin::grow(q, 3.f*skin::K()), tone::darkGlass, skin::pal::gold, 1.f, 1.f);
    box(q, tone::darkGlass, frame);
}
