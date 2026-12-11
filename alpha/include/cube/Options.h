#pragma once
namespace cube {
// Names are the options.cfg keys read and written by this file.
struct Options {
    Options();
    void load();
    void save();
    int fullscreen;
    int resolutionX;
    int resolutionY;
    int antiAliasing;
    int renderDistance;
    int soundVolume;
    int musicVolume;
    int cameraSpeed;
    int cameraSmoothness;
    int invertY;
    int language;
    int minTimeStep;
    int archivalStories; // 0: worlds created from now on leave out the archival Wollay encounters (ArchivalChoice.h)
    int bloom; // 2.2.9: 1 (default) draws the bloom, light shafts and grade (NovaBloom.inl), 0 leaves Alpha's plain frame
    // 2.2.16 (NovaShadows.inl, NovaFx.inl): the graphics preset (0 Low = Alpha's look: no bloom, Alpha's
    // shadows, Alpha's particles; 1 Medium; 2 High, the default; 3 Custom, set by changing one of the
    // three below), the shadows (0 Original: Alpha's blob shadows, 1 Low: sun and moon shadow map,
    // 2 High: a sharper, wider sun map and shadows from the nearest fire or lamp) and the particle
    // effects (0 Original: Alpha's only, 1 Low, 2 Medium, 3 High).
    int graphics;
    int shadows;
    int particles;
    // Sets bloom, shadows and particles from a preset (0..2); 3 (Custom) leaves them.
    void applyPreset(int preset);
};
// 2.2.18 (FREEZE K): save() on a worker thread, newest settings last (a quick second Apply supersedes an
// unsaved first); the game thread never waits for the file. save() writes options.cfg.tmp and moves it
// over options.cfg, so a game closed mid-write keeps the previous file.
void saveOptionsLater(const Options &options);
}
