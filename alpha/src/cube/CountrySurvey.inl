namespace cube::country_walk {
static bool surface(World &world, const Creature &player) {
    const auto &p = player.m_entityData.position;
    const int x = int(p[0]), y = int(p[1]), z = int(p[2]);
    auto *zone = world.zone(x / BlocksPerZone, y / BlocksPerZone);
    const auto *column = world.getField(x, y, zone);
    int townX, townY, floor;
    if (!column || !town_depths::canChartSurface(world, p) || town_depths::locate(world, p, townX, townY, floor))
        return false;
    // Read the finished geological column. A cave can be inside a cliff that
    // rises above its original ground reference. Tree canopies and town roofs
    // are different materials and leave the surface trail intact.
    const int top = column->m_baseZ + column->m_size;
    for (int h = (std::max)(z + 2, column->m_baseZ); h < top; ++h) {
        const int material = column->m_blocks[h - column->m_baseZ].blockType();
        if ((material == BlockBuilding && h <= column->m_groundZ + 8 && z + 4 < h) ||
            material == BlockRock || material == BlockGround || material == BlockGrass ||
            material == BlockSand || material == BlockSnow || material == BlockSolid) return false;
    }
    return true;
}

static void receipt(World &world, const Creature &player, int id, ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};
    e.player = player.m_id;
    e.reply = Receipt;
    e.layer = id;
    e.worldSeed = world.getSeed();
    e.discoveries = traveler::stamp(player.m_legacySeal.data());
    out.scarPassages.push_back(e);
}

static void sample(World &world, Creature &player, ServerUpdates &out) {
    auto &state = player.m_countryVisit;
    if (world.getName().empty() || player.m_legacySeal == traveler::Seal{} || player.m_awaitingField) {
        state.reset();
        return;
    }
    if (!state || state->seal != player.m_legacySeal || state->seed != world.getSeed() || state->worldName != world.getName()) {
        state = std::make_shared<Visit>();
        state->seal = player.m_legacySeal;
        state->seed = world.getSeed();
        state->worldName = world.getName();
        state->key = traveler::key("nova/country-walk/v1/", state->seal.data()) + "/" + std::to_string(state->seed);
    }
    auto &visit = *state;
    const unsigned now = unsigned(world.getClock());
    const auto &e = player.m_entityData;
    if (e.hp <= 0 || legacy::immobilized(player) || !surface(world, player)) visit.trail.id = -1;
    else {
        const int x = int(e.position[0]), y = int(e.position[1]);
        const auto land = wollay::landAt(world.m_generationSeed, x, y, true, true);
        const int id = visit.trail.advance(land, x, y, now);
        if (id >= 0 && !visit.earned.count(id) && visit.earned.size() + visit.pending.size() < MaxInteriors)
            visit.pending.insert(id);
    }
    if (visit.failed && now - visit.failedAt < 2000) return;
    if (!visit.loaded) {
        visit.loaded = readLedger(world.m_database, visit.key, visit.earned);
        if (!visit.loaded) { visit.failed = true; visit.failedAt = now; return; }
        // Replay after the field handshake even when the arrival is underground. A
        // socket can close between the host's commit and the traveler's character save.
        for (int id : visit.earned) receipt(world, player, id, out);
    }
    if (!visit.pending.empty()) {
        if (!commit(world.m_database, visit)) { visit.failed = true; visit.failedAt = now; return; }
        for (int id : visit.pending) if (visit.earned.count(id)) receipt(world, player, id, out);
        visit.pending.clear();
    }
    visit.failed = false;
}
}
