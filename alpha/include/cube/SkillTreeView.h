#pragma once
// 2.2.18 the skill book (key X, or the Esc menu's Skills icon): the trees of SkillTree.h on one glass
// card, client side (SkillTreeView.inl, included at the end of GameControllerRender.cpp). It replaces
// Alpha's one-page skill screen (whose plasma nodes stay hidden) and also runs the book's per-frame work
// (regeneration, boons, the map, treasure sense, stamina refunds).
namespace cube {
class GameController;
class Creature;
struct ServerUpdates;
namespace skill_view {
int assignedIcon(GameController &,int ability);
bool replaces(GameController &);                 // the book stands in for Alpha's skill screen
void tick(GameController &, int milliseconds, ServerUpdates &); // every frame, open or not
void prepareAlphaButtons(GameController &);       // bind the native PLX templates to the active book
void opened(GameController &);                   // the book was just opened
bool click(GameController &, int button);        // a press while the book is open (true: taken)
void release(GameController &, int button);
bool wheel(GameController &, int delta);         // zoom while the pointer is over the trees
bool key(GameController &, unsigned char key);   // Esc closes, 1-4 place an active, arrows change tree
void keyUp(unsigned char);
bool holdsPointer(GameController &);             // a drag on the trees (the camera stays put)
void draw(GameController &);
// 2.2.19: the pose a skill-tree ability shows on its caster (the local player) while it goes off; leaves the
// animation alone otherwise (GameControllerRender's pose switch).
void pose(GameController &, const Creature &, int &animation, int &animationTime, int *length = nullptr);
}
}
