#pragma once
// Patch 717: the Controls page opened on its Controller tab (Options > Controller). WollayControls.cpp.
namespace cube {
class GameController;
namespace controls {
void openController(GameController *game);
}
}
