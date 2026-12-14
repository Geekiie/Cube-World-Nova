// Moves the local player once per update step while no screen captures the keys.
#include "cube/DefaultBlocks.h"
#include "cube/GameController.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/SeaShips.h"
#include "cube/WollayControls.h"
#include "cube/CombatMoves.h"
#include "cube/WallJump.h"   // patch 712: jump and jump roll off a climbed wall
#ifndef CUBE_SERVER
#include "cube/WaystoneMenu.h" // patch 759: a waystone's channel holds the traveler still
#endif
#include "plasma/Engine.h"
#include "plasma/Node.h"

namespace cube {

// The player's movement (anonymous: this file's own): forces in blocks per second squared, speeds
// in blocks per second, times in milliseconds.
namespace {
enum {
    WalkForce = 80
};
enum {
    GlideForce = 8
};
enum {
    DodgeSpeed = 40
}; // horizontal
enum {
    DodgeRise = 5
};
enum {
    TargetRangeSquared = 10000
}; // 100 blocks
enum {
    JumpSpeed = 2
}; // above the horizontal speed
enum {
    MaximumRiseSpeed = 10
};
}

// Applies the movement keys (W, S, D, A) and the movement stick to the creature the player steers
// (its pet while it rides one): it climbs along a wall, dodges with the middle mouse button, swims
// along the camera or walks along the camera's heading. Then the lock-on key picks a target among
// the enemies on the screen, and space jumps. Any movement closes the inventory and the other
// screens.
void GameController::moveCharacter(int milliseconds)
{
    if (m_engine->getFocusWidget())
        return;
    // 2.2.12: at a ship's wheel the walking keys sail her (SeaShipsView.inl).
#ifndef CUBE_SERVER
    if (sea_ships::steer(*this, milliseconds))
        return;
    // Patch 759: while a waystone's channel runs the walking keys do nothing, so moving can't break it.
    if (waystones::channelling())
        return;
#endif
    bool cursorVisible = isCursorVisible();
    float force = WalkForce;
    if (m_player->isGliding())
        force = GlideForce;
    plasma::Matrix<float> yaw;
    yaw.identity();
    yaw.rotateZ(m_cameraRotation[2]);
    bool dodge = !cursorVisible && m_inputs[InputMouseMiddle] &&
                 combat_moves::affords(m_player->m_stamina, combat_moves::RollStamina); // 2.2.17: four rolls a bar

    // The target is lost when it dies or is more than 100 blocks away.
    if (m_target) {
        if (m_target->m_entityData.hp <= 0.0f ||
            plasma::Vector<3, float>(m_target->m_entityData.position - m_player->m_entityData.position)
                    .squaredLength() > TargetRangeSquared)
            m_target = 0;
    }
    m_player->m_entityData.binaryToggles.faceAim = 0;
    Creature *creature = m_player;
    if (m_player->m_petId)
        creature = m_world.creatureByID(m_player->m_petId);
    Creature::EntityData &entity = creature->m_entityData;

    // Patch 729: a roll may not cut an attack's strike or the moment after it (CombatMoves.h evadeLockMs):
    // pressed then, it is queued and comes out as soon as it may.
    auto roll = [&](const plasma::Vector<3, float> &way) {
        if (combat_moves::evadeLockMs(*creature) > 0) {
            combat_moves::queueEvade(m_world, *creature, 2, way[0], way[1]);
            return;
        }
        entity.velocity = way * DodgeSpeed + plasma::Vector<3, float>(0.0f, 0.0f, DodgeRise);
        entity.rollTime = RollDurationMs;
        creature->m_stamina -= combat_moves::RollStamina;
        entity.currentAbility = AbilityNone;
        creature->m_moves.evadeQueued = 0;
    };
    if (combat_moves::dueEvade(m_world, *creature) == 2 &&
        (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater))) &&
        combat_moves::affords(creature->m_stamina, combat_moves::RollStamina))
        roll(plasma::Vector<3, float>(creature->m_moves.evadeX, creature->m_moves.evadeY, 0.0f));

    // Bit 0 of the toggles (lamp) at a wall: climbing.
    if (m_inputs[InputKeyW]) {
        if (entity.binaryToggles.climbing && (entity.flags & (1 << CreatureFlagAtWall))) {
            entity.acceleration[2] += force * 0.2f;
        } else if (dodge) {
            if ((entity.rollTime <= 0 || entity.currentAbility != AbilityNone) &&
                (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)))) {
                roll(yaw.transformDirection(plasma::Vector<3, float>(0.0f, -1.0f, 0.0f)));
            }
        } else if ((entity.flags & (1 << CreatureFlagInWater)) && entity.currentAbility != AbilitySailBoat) {
            entity.acceleration +=
                m_cameraMatrix.transformDirection(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f)) * force;
        } else if (!entity.binaryToggles.gliding || (entity.flags & (1 << CreatureFlagOnGround)) ||
                   creature->m_stamina > 0.0f) {
            entity.acceleration += yaw.transformDirection(plasma::Vector<3, float>(0.0f, -1.0f, 0.0f)) * force;
        }
    }
    if (m_inputs[InputKeyS]) {
        if (entity.binaryToggles.climbing && (entity.flags & (1 << CreatureFlagAtWall))) {
            entity.acceleration[2] -= force * 0.2f;
        } else if (dodge) {
            if ((entity.rollTime <= 0 || entity.currentAbility != AbilityNone) &&
                (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)))) {
                roll(-(yaw.transformDirection(plasma::Vector<3, float>(0.0f, -1.0f, 0.0f))));
            }
        } else if ((entity.flags & (1 << CreatureFlagInWater)) && entity.currentAbility != AbilitySailBoat) {
            entity.acceleration +=
                m_cameraMatrix.transformDirection(plasma::Vector<3, float>(0.0f, 0.0f, -1.0f)) * force;
        } else if (!entity.binaryToggles.gliding || (entity.flags & (1 << CreatureFlagOnGround)) ||
                   creature->m_stamina > 0.0f) {
            entity.acceleration =
                entity.acceleration - yaw.transformDirection(plasma::Vector<3, float>(0.0f, -1.0f, 0.0f)) * force;
        }
    }
    if (m_inputs[InputKeyD]) {
        if (entity.binaryToggles.climbing && (entity.flags & (1 << CreatureFlagAtWall))) {
            entity.acceleration =
                entity.acceleration -
                creature->m_wallNormal.cross(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f)) * (force * 0.2f);
        } else if (dodge) {
            if ((entity.rollTime <= 0 || entity.currentAbility != AbilityNone) &&
                (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)))) {
                roll(-(yaw.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f))));
            }
        } else if ((entity.flags & (1 << CreatureFlagInWater)) && entity.currentAbility != AbilitySailBoat) {
            entity.acceleration +=
                m_cameraMatrix.transformDirection(plasma::Vector<3, float>(-1.0f, 0.0f, 0.0f)) * force;
        } else if (!entity.binaryToggles.gliding || (entity.flags & (1 << CreatureFlagOnGround)) ||
                   creature->m_stamina > 0.0f) {
            entity.acceleration =
                entity.acceleration - yaw.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f)) * force;
        }
    }
    if (m_inputs[InputKeyA]) {
        if (entity.binaryToggles.climbing && (entity.flags & (1 << CreatureFlagAtWall))) {
            entity.acceleration +=
                creature->m_wallNormal.cross(plasma::Vector<3, float>(0.0f, 0.0f, 1.0f)) * (force * 0.2f);
        } else if (dodge) {
            if ((entity.rollTime <= 0 || entity.currentAbility != AbilityNone) &&
                (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)))) {
                roll(yaw.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f)));
            }
        } else if ((entity.flags & (1 << CreatureFlagInWater)) && entity.currentAbility != AbilitySailBoat) {
            entity.acceleration +=
                m_cameraMatrix.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f)) * force;
        } else if (!entity.binaryToggles.gliding || (entity.flags & (1 << CreatureFlagOnGround)) ||
                   creature->m_stamina > 0.0f) {
            entity.acceleration += yaw.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f)) * force;
        }
    }
    // The stick's axes run from -32768 to 32767.
    if (m_moveStick[0] * m_moveStick[0] + m_moveStick[1] * m_moveStick[1] != 0) {
        if (entity.binaryToggles.climbing && (entity.flags & (1 << CreatureFlagAtWall))) {
            entity.acceleration +=
                creature->m_wallNormal.cross(plasma::Vector<3, float>(0.0f, 0.0f, -m_moveStick[0] / 32768.0f)) *
                (force * 0.2f);
            entity.acceleration[2] += force * 0.2f * m_moveStick[1] / 32768.0f;
        } else if (dodge) {
            if ((entity.rollTime <= 0 || entity.currentAbility != AbilityNone) &&
                (entity.flags & ((1 << CreatureFlagOnGround) | (1 << CreatureFlagInWater)))) {
                roll(yaw.transformDirection(plasma::Vector<3, float>(-m_moveStick[0] / 32768.0f, -m_moveStick[1] / 32768.0f, 0.0f)));
            }
        } else if (entity.flags & (1 << CreatureFlagInWater)) {
            entity.acceleration += m_cameraMatrix.transformDirection(plasma::Vector<3, float>(
                                       -m_moveStick[0] / 32768.0f, 0.0f, m_moveStick[1] / 32768.0f)) *
                                   force;
        } else if (!entity.binaryToggles.gliding || (entity.flags & (1 << CreatureFlagOnGround)) ||
                   creature->m_stamina > 0.0f) {
            entity.acceleration += yaw.transformDirection(plasma::Vector<3, float>(-m_moveStick[0] / 32768.0f,
                                                                                   -m_moveStick[1] / 32768.0f, 0.0f)) *
                                   force;
        }
    }

    // 2.2.15: the dash key (Left Shift by default; CombatMoves.h). Pressed while a movement key is
    // held, or in the air, it dashes along the keys (camera relative) at once; tapped on its own it
    // dashes the way the character faces. Shift held as a modifier (Shift+R, Shift+special item) with
    // another key pressed before it is let go does not dash.
    {
        static bool dashWasDown = false, dashSpent = false, dashModifier = false;
        static int dashHeldMs = 0;
        const bool dashDown = controls::dashHeld() && !cursorVisible && creature == m_player &&
                              entity.currentAbility != AbilityHealingStream;
        plasma::Vector<3, float> wish(0.0f, 0.0f, 0.0f);
        if (m_inputs[InputKeyW]) wish += yaw.transformDirection(plasma::Vector<3, float>(0.0f, -1.0f, 0.0f));
        if (m_inputs[InputKeyS]) wish = wish - yaw.transformDirection(plasma::Vector<3, float>(0.0f, -1.0f, 0.0f));
        if (m_inputs[InputKeyD]) wish = wish - yaw.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f));
        if (m_inputs[InputKeyA]) wish += yaw.transformDirection(plasma::Vector<3, float>(1.0f, 0.0f, 0.0f));
        if (m_moveStick[0] * m_moveStick[0] + m_moveStick[1] * m_moveStick[1] != 0)
            wish += yaw.transformDirection(
                plasma::Vector<3, float>(-m_moveStick[0] / 32768.0f, -m_moveStick[1] / 32768.0f, 0.0f));
        const bool steering = wish[0] * wish[0] + wish[1] * wish[1] > 0.01f;
        auto dash = [&](float x, float y) {
            // Patch 729: not in an attack's strike or just after it: queued for the moment it ends.
            if (combat_moves::evadeLockMs(*m_player) > 0) {
                combat_moves::queueEvade(m_world, *m_player, 1, x, y);
                dashSpent = true;
                return;
            }
            m_player->m_moves.evadeQueued = 0;
            if (combat_moves::startDash(m_world, *m_player, x, y, nullptr))
                playSound(SoundSwingSlow, m_player->m_entityData.position, 0.8f, 1.45f);
            dashSpent = true;
        };
        // Patch 729: a dash queued during an attack's strike comes out as soon as it may.
        if (creature == m_player && m_player->m_moves.evadeQueued == 1 && combat_moves::dueEvade(m_world, *m_player) == 1)
            if (combat_moves::startDash(m_world, *m_player, m_player->m_moves.evadeX, m_player->m_moves.evadeY, nullptr))
                playSound(SoundSwingSlow, m_player->m_entityData.position, 0.8f, 1.45f);
        if (dashDown && !dashWasDown) {
            dashHeldMs = 0;
            dashSpent = false;
            dashModifier = false;
            // 2.2.17: during an attack the press dashes at once, the way the keys point or, without one,
            // the way the character faces (patch 729: or is queued through the strike, see dash).
            if (steering || combat_moves::airborne(*m_player) || combat_moves::attacking(*m_player))
                dash(wish[0], wish[1]);
        } else if (dashDown) {
            dashHeldMs += milliseconds;
            if (m_inputs[InputKeyR] || m_inputs[InputKeyE] || m_inputs[InputKeyT] || m_inputs[InputKeyQ] ||
                m_inputs[InputMouseLeft] || m_inputs[InputMouseRight] || m_inputs[InputKey1] || m_inputs[InputKey2] ||
                m_inputs[InputKey3] || m_inputs[InputKey4] || controls::toolHeld())
                dashModifier = true;
            // A movement key pressed just after the dash key still counts as one press.
            if (!dashSpent && !dashModifier && steering && dashHeldMs < 120)
                dash(wish[0], wish[1]);
        } else if (dashWasDown && !dashSpent && !dashModifier && dashHeldMs < 220) {
            dash(0.0f, 0.0f);
        }
        dashWasDown = dashDown;
    }

    // The lock-on key (an input WinMain never sets) picks the nearest enemy on the screen within 200
    // blocks of the camera, or, while one is locked, the next farther one; pressed on the only one, it
    // unlocks.
    static bool lockWasDown;
    if (m_inputs[InputTargetLock] && !lockWasDown) {
        float nearestDistance = TargetRangeSquared;
        Creature *nearest = 0;
        for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
             it != m_world.m_creatures.end(); ++it) {
            Creature *other = it->second;
            if (!other ||
                (other->m_entityData.hostilityType != HostilityEnemy &&
                 !other->m_entityData.binaryToggles.combatSideOverride) ||
                other->m_entityData.hp <= 0.0f)
                continue;
            plasma::Vector<3, float> point(other->m_entityData.position +
                                           plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, 0));
            plasma::Vector<3, float> view = m_viewMatrix * point;
            if (view[2] <= 0.0f)
                continue;
            plasma::Vector<3, float> screen = m_projectionMatrix * view;
            if (screen[0] < -1.0f || screen[0] > 1.0f || screen[1] < -1.0f || screen[1] > 1.0f)
                continue;
            float distance = (other->m_entityData.position - m_player->m_entityData.position).squaredLength();
            if (distance < nearestDistance &&
                m_world.inRange(other->m_entityData.position, m_cameraPosition, true, 200.0f)) {
                nearestDistance = distance;
                nearest = other;
            }
        }
        float targetDistance = 0.0f;
        float nextDistance = TargetRangeSquared;
        Creature *next = 0;
        if (m_target)
            targetDistance = (m_target->m_entityData.position - m_player->m_entityData.position).squaredLength();
        for (std::map<long long, Creature *>::iterator it = m_world.m_creatures.begin();
             it != m_world.m_creatures.end(); ++it) {
            Creature *other = it->second;
            if (!other ||
                (other->m_entityData.hostilityType != HostilityEnemy &&
                 !other->m_entityData.binaryToggles.combatSideOverride) ||
                other->m_entityData.hp <= 0.0f)
                continue;
            plasma::Vector<3, float> point(other->m_entityData.position +
                                           plasma::Vector<3, Fixed>(m_drawOriginX, m_drawOriginY, 0));
            plasma::Vector<3, float> view = m_viewMatrix * point;
            if (view[2] <= 0.0f)
                continue;
            plasma::Vector<3, float> screen = m_projectionMatrix * view;
            if (screen[0] < -1.0f || screen[0] > 1.0f || screen[1] < -1.0f || screen[1] > 1.0f)
                continue;
            float distance = (other->m_entityData.position - m_player->m_entityData.position).squaredLength();
            if (distance < nextDistance && distance >= targetDistance &&
                m_world.inRange(other->m_entityData.position, m_cameraPosition, true, 200.0f) && other != m_target) {
                nextDistance = distance;
                next = other;
            }
        }
        if (nearest == m_target)
            m_target = 0;
        else
            m_target = nearest;
        if (next)
            m_target = next;
    }
    lockWasDown = m_inputs[InputTargetLock];
    if (entity.currentAbility == Ability52)
        entity.currentAbility = AbilityNone;

    // Space: a jump from the ground (or a roll) within the first 200 ms of holding it, faster with
    // more horizontal speed; then 100 ms of rising while it is held. In water it lifts the creature.
    static bool jumpWasDown;
    static int jumpHeldTime;
    static int jumpRiseTime;
    // Patch 712: jump pushes a climber off the wall; with the roll key it is a jump roll (WallJump.h).
    {
        wall_jump::letGo = std::max(wall_jump::letGo - milliseconds, 0);
        wall_jump::sinceJump = std::min(wall_jump::sinceJump + milliseconds, 100000);
        const bool rollKey = !cursorVisible && m_inputs[InputMouseMiddle];
        const float nx = creature->m_wallNormal[0], ny = creature->m_wallNormal[1];
        const float nl = std::sqrt(nx * nx + ny * ny);
        const bool onWall = creature == m_player && entity.binaryToggles.climbing && !entity.binaryToggles.gliding &&
                            (entity.flags & (1 << CreatureFlagAtWall)) && !(entity.flags & (1 << CreatureFlagOnGround)) &&
                            nl > 0.1f;
        if (!m_player->m_journey.hookViewMs && m_inputs[InputKeySpace] && !jumpWasDown && onWall) {
            const bool roll = rollKey && combat_moves::affords(creature->m_stamina, wall_jump::RollStamina);
            const float cost = roll ? wall_jump::RollStamina : wall_jump::JumpStamina;
            if (combat_moves::affords(creature->m_stamina, cost)) {
                wall_jump::awayX = nx / nl;
                wall_jump::awayY = ny / nl;
                const float out = roll ? wall_jump::RollOut : wall_jump::JumpOut;
                entity.velocity = plasma::Vector<3, float>(wall_jump::awayX * out, wall_jump::awayY * out,
                                                           roll ? wall_jump::RollRise : wall_jump::JumpRise);
                creature->m_stamina = std::max(0.0f, creature->m_stamina - cost);
                entity.setToggles((1 << CreatureToggleClimbing), false);
                if (roll)
                    entity.rollTime = RollDurationMs;
                wall_jump::letGo = wall_jump::LetGoMs;
                wall_jump::sinceJump = roll ? 100000 : 0;
                jumpHeldTime = 1000; // this press is spent: no second jump from it
            }
        } else if (rollKey && wall_jump::sinceJump < wall_jump::UpgradeMs && entity.rollTime == 0 &&
                   combat_moves::affords(creature->m_stamina, wall_jump::RollStamina - wall_jump::JumpStamina)) {
            entity.velocity = plasma::Vector<3, float>(wall_jump::awayX * wall_jump::RollOut,
                                                       wall_jump::awayY * wall_jump::RollOut, wall_jump::RollRise);
            creature->m_stamina = std::max(0.0f, creature->m_stamina - (wall_jump::RollStamina - wall_jump::JumpStamina));
            entity.rollTime = RollDurationMs;
            wall_jump::sinceJump = 100000;
        }
    }
    if (!m_player->m_journey.hookViewMs && m_inputs[InputKeySpace]) {
        jumpHeldTime += milliseconds;
        if (jumpHeldTime > 0) {
            if (jumpHeldTime < 200 && ((entity.flags & (1 << CreatureFlagOnGround)) || entity.rollTime != 0) &&
                entity.velocity[2] <= 0.0f) {
                entity.velocity[2] = std::min<float>(
                    sqrt(entity.velocity[0] * entity.velocity[0] + entity.velocity[1] * entity.velocity[1]) + JumpSpeed,
                    MaximumRiseSpeed);
                jumpRiseTime = 100;
            }
            if ((entity.flags & (1 << CreatureFlagInWater)) && entity.velocity[2] < MaximumRiseSpeed) {
                entity.velocity[2] += milliseconds * 0.001f;
                jumpRiseTime = 100;
            }
        }
    } else {
        jumpHeldTime = 0;
    }
    if (!m_player->m_journey.hookViewMs && jumpRiseTime > 0 && m_inputs[InputKeySpace] && entity.velocity[2] < MaximumRiseSpeed) {
        entity.velocity[2] += milliseconds * 0.08f;
        if (entity.velocity[2] >= MaximumRiseSpeed)
            entity.velocity[2] = MaximumRiseSpeed;
    }
    jumpRiseTime = std::max(jumpRiseTime - milliseconds, 0);
    jumpWasDown = m_inputs[InputKeySpace];

    if (m_player->m_entityData.acceleration.squaredLength() > 0.0f) {
        m_inventoryNode->setVisible(false);
        m_craftingNode->setVisible(false);
        m_tradePanel->setVisible(false);
        m_voxelPanel->setVisible(false);
        m_enchantPanel->setVisible(false);
        m_adaptionPanel->setVisible(false);
        m_skillsOpen = false;
        m_gameMenuOpen = false;
        m_systemPanel->setVisible(false);
    }
}

}
