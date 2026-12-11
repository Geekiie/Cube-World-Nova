// WorldPreviewWidget draws saved-world list entries.
#include "cube/DefaultBlocks.h"
#include "cube/widgets/WorldPreviewWidget.h"
#include "cube/Animation.h"
#include "cube/Creature.h"
#include "cube/CubeShader.h"
#include "cube/GameController.h"
#include "cube/Sprite.h"
#include "cube/WorldInfo.h"
#include "cube/WorldDifficulty.h"
#include "cube/NovaSkin.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/Font.h"
#include "plasma/Node.h"
#include "plasma/StringConversion.h"
#include "plasma/Transformation.h"
#include <sstream>
namespace cube {

WorldPreviewWidget::WorldPreviewWidget(plasma::Engine *engine, plasma::Node *node, GameController *game)
    : Widget(engine, node),
      m_game(game)
{
    m_worldInfo = 0;
    m_rotation = 0.0f;
}
// A world list entry: "New world" for the empty slot; otherwise the world's preview model turning
// while the pointer is over the entry (easing back to rest otherwise), the selected character
// standing beside it when the player's last world is this one, and the name, explored area and
// seed. Its numbers are hand-set: the model's turn (0.05 degrees per millisecond under the
// pointer, eased back at 0.01 per millisecond; at rest 45 degrees), its scale 0.05, the light
// ((0.5, 0.6, 3.5), back and ambient (0.2, 0.3, 0.4) and 0.4; a fog scale of 1e9, no fog), the
// previews' perspective (45 degrees, depth terms 1.0001 and -0.10001) placed 100, 110 pixels into
// the entry (the character -100 beside it, walking as in CharacterPreviewWidget::draw), and the
// text in pixels: "New world" centred at 30 (14 high, stroke 3, wrapped at 180), the name at 200,
// 30 (14 high), the explored area at 200, 55 and the seed at 200, 80 (10).
void WorldPreviewWidget::draw()
{
    if (!m_worldInfo) {
        int x = (int)(viewWidth() * 0.5f);
        std::wstringstream text;
        text << L"New world";
        m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, (float)x, 30.0f, 14.0f, 3.0f,
                                              plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                              plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                              plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                              (1 << plasma::TEXT_CENTER) | (1 << plasma::TEXT_MIDDLE), 180.0f, true);
        m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, (float)x, 30.0f, 14.0f, 0.0f,
                                              plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                              plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                              plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                              (1 << plasma::TEXT_CENTER) | (1 << plasma::TEXT_MIDDLE), 180.0f, true);
        return;
    }

    if (m_worldInfo->m_preview) {
        m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
        plasma::Vector<4, float> lightPositions[PointLightSourceCount];
        plasma::Vector<3, float> lightColors[PointLightSourceCount];
        for (int i = 0; i < PointLightSourceCount; i++) {
            lightPositions[i] = plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f);
            lightColors[i] = plasma::Vector<3, float>(0.0f, 0.0f, 0.0f);
        }
        if (isPointerOver()) {
            m_rotation = m_rotation - m_engine->getFrameTime() * 0.05f;
        } else {
            float factor = 0.0f;
            blend(factor, 1.0f, m_engine->getFrameTime(), 0.01f);
            m_rotation = interpolateAngle(m_rotation, 0.0f, factor);
        }
        m_game->m_shader->applyInterfaceModel();
        m_game->m_shader->setWhite(0.f);
        m_game->m_shader->setDarknessColor({0.f, 0.f, 0.f, 1.f});
        m_game->m_shader->setPointLights(lightPositions, lightColors);
        m_game->m_shader->setAlpha(1.0f);
        m_game->m_shader->setShininess(0.0f);
        m_game->m_shader->setMaterialColor(plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f));
        m_game->m_shader->setCameraPosition(plasma::Vector<3, float>(0.0f, 0.0f, 0.0f));
        m_game->m_shader->setLight(
            {0.69f, 0.70f, 0.72f, 1.f}, {0.22f, 0.26f, 0.31f, 1.f},
            plasma::Vector<3, float>(0.55f, 0.65f, 1.0f).normalized(), {0.35f, 0.36f, 0.38f, 1.f});

        // A card-space orthographic view. Bound all rotations by the footprint
        // diagonal and use the actual sprite height, including the explorer pin.
        const auto local = m_node->transformation()->m_pivot.value();
        const auto origin = m_node->m_matrix * local;
        const auto pivot = m_node->m_matrix * (local + plasma::Vector<2, float>(100.f, 110.f));
        const float cardScale = (m_node->m_matrix * (local + plasma::Vector<2, float>(100.f, 0.f)) - origin).length() / 100.f;
        const float width = float(m_worldInfo->m_preview->sizeX());
        const float length = float(m_worldInfo->m_preview->sizeY());
        const float height = float(m_worldInfo->m_preview->sizeZ());
        const float diagonal = (std::max)(1.f, std::hypot(width, length));
        const float scale = (std::min)(150.f / diagonal, 126.f / (.5f * diagonal + .8660254f * height));
        const float depthSpan = 2.f + scale * (.8660254f * diagonal + .5f * height);
        plasma::Matrix<float> model;
        model.identity();
        model.rotateX(-120.f);
        model.rotateZ(m_rotation + 45.f);
        model.scale(scale, scale, scale);
        model.translate(-.5f * width, -.5f * length, -.5f * height);
        plasma::Matrix<float> projection;
        projection.identity();
        projection[0] = -2.f * cardScale / m_engine->viewportWidth();
        projection[5] = 2.f * cardScale / m_engine->viewportHeight();
        // Keep the miniature in front of the world behind the menu while
        // reserving much more than 16-bit depth precision needs for its faces.
        projection[10] = .20f / depthSpan;
        projection[12] = 2.f * pivot[0] / m_engine->viewportWidth() - 1.f;
        projection[13] = 1.f - 2.f * pivot[1] / m_engine->viewportHeight();
        projection[14] = .10f;
        plasma::Matrix<float> identity;
        identity.identity();
        m_game->m_shader->setMatrices(identity, model, projection);
        m_worldInfo->m_preview->draw();
    }

    // The selected character, posed as if walking, where the player last was in this world.
    const auto *playerData = m_game->m_player ? m_game->m_player->m_playerData : nullptr;
    Creature *creature = m_game->selectedCharacter();
    if (creature && playerData && m_worldInfo->m_travelerPin &&
        m_worldInfo->m_seed == playerData->lastWorld.first && m_worldInfo->m_name == playerData->lastWorld.second) {
        creature->m_entityData.binaryToggles = Creature::BinaryToggles();
        creature->m_entityData.flags = 0;
        creature->m_entityData.rollTime = 0;
        creature->m_entityData.stunTime = 0;
        creature->m_entityData.currentAbility = AbilityNone;
        creature->m_walkPhase += m_engine->getFrameTime() * 0.0075f;
        creature->m_drawnPosition = creature->m_entityData.position;
        creature->m_drawnRotation[2] = 0.0f;
        creature->m_walkAmplitude = 0.2f;
        blend(creature->m_entityData.acceleration, plasma::Vector<3, float>(0.0f, 8.0f, 0.0f), m_engine->getFrameTime(),
              0.01f);
        blend(creature->m_entityData.velocity, plasma::Vector<3, float>(0.0f, 3.0f, 0.0f), m_engine->getFrameTime(),
              0.01f);

        m_game->m_device->SetRenderState(D3DRS_ZENABLE, TRUE);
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
        plasma::Vector<2, float> pivot = m_node->m_matrix * m_node->transformation()->m_pivot.value();

        // Seen from 17 units, tilted by -95 degrees and turned by 45, at the creature's height; addSprites
        // places it by its x and y.
        plasma::Matrix<float> view;
        view.identity();
        view.translate(0.0f, 0.0f, 17.0f);
        view.rotateX(-95.0f);
        view.rotateZ(45.0f);
        view.translate(0.0f, 0.0f, (float)-creature->m_entityData.position[2]);

        float focal = 1.0f / tan(0.39269909f);
        plasma::Matrix<float> projection;
        for (int i = 0; i < 16; i++)
            projection.m_elements[i] = 0.0f;
        projection.m_elements[0] = -(focal / ((float)m_engine->viewportWidth() / (float)m_engine->viewportHeight()));
        projection.m_elements[5] = focal;
        projection.m_elements[10] = 1.0001f;
        projection.m_elements[11] = 1.0f;
        projection.m_elements[14] = -0.10001f;
        plasma::Matrix<float> placement;
        placement.identity();
        placement.translate(
            (pivot[0] - 100.0f - m_engine->viewportWidth() * 0.5f) / m_engine->viewportWidth() * 2.0f,
            (pivot[1] + 100.0f - m_engine->viewportHeight() * 0.5f) / m_engine->viewportHeight() * -2.0f, 0.0f);
        projection = placement * projection;
        creature->m_animationState.addSprites(
            m_game->m_shader, view, projection, &m_game->m_world.m_spriteManager, m_engine->getFrameTime(),
            plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f), -creature->m_entityData.position[0],
            -creature->m_entityData.position[1], 0, 0);
    }
    m_game->m_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    m_game->m_device->SetRenderState(D3DRS_ZENABLE, FALSE);

    // 2.2.20 (the player: "in world selection it'll show the difficulty with a different color border and a tag with
    // an icon"): the card's border in the difficulty's colour and a tag under the seed with its pixel icon,
    // drawn in the card's own space (card units; the node's matrix scales them).
    {
        auto &st = skin::state();
        const float keepAlpha = st.alpha, keepK = st.k;
        skin::useEngine(m_engine);
        st.k = 1.0f;
        float rgb[3];
        const int level = difficulty::clampLevel(m_worldInfo->m_difficulty);
        difficulty::color(level, rgb);
        const skin::Color tone = skin::rgba(rgb[0], rgb[1], rgb[2], 1.0f);
        const skin::Rect card{0.0f, 0.0f, viewWidth(), getViewHeight()};
        skin::outline(card, 5, tone);
        skin::outline(skin::inset(card, 1.0f), 4, tone);
        skin::outline(skin::inset(card, 2.0f), 3, skin::alpha(tone, .35f));
        const std::wstring label = difficulty::name(level);
        const float tagX = 200.0f, tagY = 94.0f, tagH = 22.0f;
        const float tagW = 30.0f + skin::textWidth(label, 10.0f) + 10.0f;
        const skin::Rect tag{tagX, tagY, tagW, tagH};
        skin::rounded(tag, 4, skin::rgba(rgb[0] * .30f, rgb[1] * .30f, rgb[2] * .30f, .92f),
                      skin::rgba(rgb[0] * .20f, rgb[1] * .20f, rgb[2] * .20f, .92f));
        skin::outline(tag, 4, skin::alpha(tone, .90f));
        const char *const *icon = difficulty::icon(level);
        for (int row = 0; row < 9; ++row)
            for (int column = 0; column < 9; ++column)
                if (icon[row][column] == '#')
                    skin::fill(tagX + 6.0f + column * 2.0f, tagY + 2.0f + row * 2.0f, 2.0f, 2.0f,
                               skin::rgba(.45f + .55f * rgb[0], .45f + .55f * rgb[1], .45f + .55f * rgb[2], 1.0f));
        skin::flush(false);
        skin::text(label, tagX + 30.0f, tagY + 15.0f, 10.0f,
                   skin::rgba(.55f + .45f * rgb[0], .55f + .45f * rgb[1], .55f + .45f * rgb[2], 1.0f), 0, false, 2.0f);
        const auto &visit=m_worldInfo->m_visit;
        if(visit.valid() && getViewHeight()>=155.f) {
            skin::text(visit.place(),tagX,136.f,10.f,skin::pal::ink,0,false,2.f);
            skin::text(visit.time(),tagX,151.f,9.f,skin::rgba(.80f,.82f,.78f,1.f),0,false,2.f);
        }
        st.alpha = keepAlpha;
        st.k = keepK;
    }

    std::wstringstream text;
    text << widenString(m_worldInfo->m_name);
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, 200.0f, 30.0f, 14.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          (1 << plasma::TEXT_WRAP), 180.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, 200.0f, 30.0f, 14.0f, 0.0f,
                                          plasma::Vector<4, float>(0.25f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          (1 << plasma::TEXT_WRAP), 180.0f, true);
    text.str(L"");
    text << L"Explored: " << (float)m_worldInfo->m_exploredArea << L" km\x00b2";
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, 200.0f, 55.0f, 10.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, 200.0f, 55.0f, 10.0f, 0.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    text.str(L"");
    text << L"Seed: " << m_worldInfo->m_seed;
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, 200.0f, 80.0f, 10.0f, 3.0f,
                                          plasma::Vector<4, float>(1.0f, 1.0f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
    m_engine->getFontEngine()->renderText(L"resource1.dat", text.str(), 0.0f, 2.0f, 200.0f, 80.0f, 10.0f, 0.0f,
                                          plasma::Vector<4, float>(0.5f, 0.5f, 1.0f, 1.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::Vector<4, float>(0.0f, 0.0f, 0.0f, 0.0f).m_elements,
                                          plasma::TEXT_FLAGS_NONE, -1.0f, true);
}

bool WorldPreviewWidget::contains(const plasma::Vector<2, float> &point)
{
    return point[0] >= 0.0f && point[1] >= 0.0f && point[0] < viewWidth() && point[1] < getViewHeight();
}
}

// Widens each byte to one character without code-page conversion. Shared by game and engine.
std::wstring widenString(const std::string &text)
{
    return std::wstring(text.begin(), text.end());
}
