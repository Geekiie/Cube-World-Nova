// 2.2.223 the cooking pot's meal (CookingMeal.h). Included by WorldUpdate.cpp before TravelRemedies.inl, at
// namespace cube scope; advanceMeal runs beside remedies::advance for every player creature.
//
// Host: a traveler eating a pot dish for two seconds (or the whole bite, if shorter) gets the dish's meal:
// MealBuff to that traveler with its effect bits and full duration, a glow of motes in the effect's colour,
// a crunch, and on a perfect dish a few gold sparks. The meal is resent every four seconds to late joiners
// (no motes) and kept in the character database, like a remedy, so leaving the world and coming back
// does not give a fresh one or lose the old one. Every peer: the time left runs down; the eater's own
// frame takes the Sickly and Leaden downsides.
// (cube/CookingMeal.h is included at the top of WorldUpdate.cpp, outside namespace cube.)
namespace cooking {
static_assert(remedy_bits::Rest == remedies::Rest && remedy_bits::Mana == remedies::Mana && remedy_bits::Breath == remedies::Breath &&
              remedy_bits::Swim == remedies::Swim && remedy_bits::Grip == remedies::Grip && remedy_bits::Ember == remedies::Ember &&
              remedy_bits::Poison == remedies::Poison && remedy_bits::Quiet == remedies::Quiet && remedy_bits::Thaw == remedies::Thaw &&
              remedy_bits::Recovery == remedies::Recovery, "the meal's remedy bits follow TravelRemedies.h");
struct SavedMeal { long long expires = 0; int bits = -1, signature = 0x314c4d43; };
static long long mealWallClock() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
static plasma::Vector<4, float> mealColor(const Dish &d) {
    switch (d.effect[0]) {
    case Mighty: case Spicy: return {1.f, .45f, .30f, .85f};
    case Tough: case Lucky: return {1.f, .84f, .40f, .85f};
    case Hasty: case Energizing: return {1.f, .78f, .38f, .85f};
    case Chilly: case Tidal: case Breezy: return {.50f, .80f, 1.f, .85f};
    case Sneaky: case Mystic: case Wise: return {.62f, .55f, 1.f, .85f};
    case Mending: case Hearty: case Soothing: case Nimble: return {.58f, .92f, .52f, .85f};
    default: return {.70f, .62f, .52f, .7f};
    }
}
static void publishMeal(Creature &who, unsigned bits, int left, ServerUpdates &out, bool fresh, bool perfect) {
    Creature::Buff status{};
    status.type = MealBuff; status.strength = float(bits); status.sourceId = who.m_id; status.timeRemaining = left;
    who.setBuff(status);
    BuffPacket packet{}; packet.targetId = packet.sourceId = who.m_id; packet.buff = status; out.buffs.push_back(packet);
    if (!fresh) return;
    Dish d; readEffects(bits, d);
    ServerUpdates::ParticlePacket motes;
    motes.position = who.m_entityData.position; motes.color = mealColor(d);
    motes.acceleration = {0, 0, .9f}; motes.count = 6; motes.size = .08f;
    motes.spread = who.m_entityData.appearance.size[0] * .4f; motes.type = ParticleGlow;
    out.particles.push_back(motes);
    if (perfect) {
        motes.color = {1.f, .86f, .42f, .95f}; motes.count = 8; motes.size = .06f; motes.acceleration = {0, 0, 1.4f};
        out.particles.push_back(motes);
    }
    ServerUpdates::SoundPacket cue{}; cue.position = who.sightPosition(); cue.sound = SoundUpgrade2; cue.pitch = perfect ? 1.25f : 1.1f;
    out.sounds.push_back(cue);
}
static void rememberMeal(World &world, Creature &who) {
    SavedMeal saved; saved.bits = who.m_mealBits; saved.expires = who.m_pendingMealExpiry;
    const auto key = traveler::key("nova/meals/v1/", who.m_legacySeal.data());
    if (world.m_database.write(key, reinterpret_cast<const char *>(&saved), sizeof(saved))) who.m_pendingMealExpiry = 0;
}
void advanceMeal(World &world, Creature &who, int elapsed, ServerUpdates &out) {
    auto &e = who.m_entityData;
    if (e.hostilityType != HostilityPlayer) return;
    if (who.m_mealMs > 0) {
        const auto realLeft = (std::max)(0LL, who.m_mealDeadline - remedies::steadyMilliseconds());
        who.m_mealMs = static_cast<int>((std::min)(realLeft, static_cast<long long>((std::max)(0, who.m_mealMs - elapsed))));
    }
    if (e.hp <= 0) { who.m_mealServed = false; return; }
    // The eater's own frame: the two downsides that act on the body directly.
    Dish now;
    if (&who == world.m_localPlayer && elapsed > 0 && elapsed < 500 && meal(who, now)) {
        const float t = elapsed * .001f, bad = penalty(now.downside, now.severity);
        if (now.downside == Sickly && e.hp > who.maxHP() * .4f)
            e.hp = (std::max)(who.maxHP() * .4f, e.hp - who.maxHP() * bad * t);
        if (now.downside == Leaden && who.m_stamina < 1.f && who.m_stamina > 0.f)
            who.m_stamina = (std::max)(0.f, who.m_stamina - elapsed * .0001f * bad);
    }
    if (world.m_client) return;
    const bool canSave = who.m_legacySeal != traveler::Seal{} && world.m_database.isOpen();
    const int clock = world.getClock();
    if (who.m_mealMs > 0 && clock / 4000 != (clock - elapsed) / 4000)
        publishMeal(who, unsigned(who.m_mealBits), who.m_mealMs, out, false, false);
    const bool checkSave = canSave && clock / 600 != (clock - elapsed) / 600;
    if (checkSave && who.m_pendingMealExpiry) rememberMeal(world, who);
    if (checkSave && !who.m_mealRestored) {
        const auto key = traveler::key("nova/meals/v1/", who.m_legacySeal.data());
        BytesIO bytes; bool found = false;
        if (world.m_database.readOptional(key, bytes, found)) {
            who.m_mealRestored = true;
            if (found && bytes.size() == sizeof(SavedMeal)) {
                SavedMeal saved; bytes.read(&saved, sizeof(saved));
                Dish d;
                if (saved.signature == 0x314c4d43 && saved.bits >= 0 && readEffects(unsigned(saved.bits), d)) {
                    const long long left = saved.expires - mealWallClock(), limit = secondsOfStep(d.duration) * 1000LL;
                    if (left > 0 && left <= limit && !who.m_mealMs) publishMeal(who, unsigned(saved.bits), int(left), out, false, false);
                }
            }
        }
    }
    // The bite that earns the meal.
    Dish dish;
    const bool eating = e.currentAbility == AbilityEat && unpack(e.actionItem, dish);
    if (!eating || e.timeSinceAbility + 150 < who.m_mealEatTime) who.m_mealServed = false;
    who.m_mealEatTime = eating ? e.timeSinceAbility : -1;
    if (!eating || who.m_mealServed) return;
    const int needed = (std::min)(2000, (std::max)(200, e.actionItem.cooldown()));
    if (e.timeSinceAbility < needed) return;
    who.m_mealServed = true;
    if (!dish.effect[0] && !dish.downside) return;   // a plain dish only fills
    const unsigned bits = effectBits(dish);
    const int seconds = secondsOfStep(dish.duration);
    who.m_mealRestored = true;
    who.m_pendingMealExpiry = mealWallClock() + seconds * 1000LL;
    publishMeal(who, bits, seconds * 1000, out, true, dish.perfect);
    if (canSave) rememberMeal(world, who);
}
}
