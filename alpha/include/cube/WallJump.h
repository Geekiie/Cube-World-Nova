#pragma once
// Patch 712 (the player, 2026-12-07: "Make it so I can jump off walls while climbing, but it takes up a bit
// of stamina. And if I hit roll and jump at the same time, I can jump roll off of the wall to.
// Jumping off should take half a section on the bar, and jump rolling should take 1 full section of
// the bar."). The stamina bar is four sections (a roll is one, CombatMoves.h), so a wall jump costs an
// eighth of the bar and a jump roll a quarter. Jump while climbing pushes off away from the wall and
// up; with the roll key down (or pressed a moment after the jump) it is a roll through the air, which
// carries further and passes through blows like any roll. The wall is not grabbed again for a moment,
// so holding the climb key does not snatch the climber straight back.
namespace cube { namespace wall_jump {
constexpr float JumpStamina = 0.125f;
constexpr float RollStamina = 0.25f;
constexpr float JumpOut = 12.f, JumpRise = 9.f;  // blocks a second away from the wall, and up
constexpr float RollOut = 21.f, RollRise = 8.f;
constexpr int LetGoMs = 450;   // the wall is out of reach this long after pushing off
constexpr int UpgradeMs = 170; // the roll key this soon after a jump still makes it a jump roll
inline int letGo = 0;          // ms left of the above (the local player's)
inline int sinceJump = 100000; // ms since the last plain wall jump
inline float awayX = 0.f, awayY = 0.f;
}} // namespace cube::wall_jump
