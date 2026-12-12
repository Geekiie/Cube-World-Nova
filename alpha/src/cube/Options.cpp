// Reads and writes options.cfg for the client.
#include "cube/Options.h"
#include "cube/InterfaceStyle.h" // patch 757: "interfaceStyle", the menus' look
#include "Nova.h"
#include "plasma/Language.h"
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <windows.h>
namespace cube {
// The settings' defaults (anonymous: this file's own): the render distance, the volumes and the
// camera's speed and smoothness in percent, the frame's minimum time in milliseconds.
namespace {
enum {
    DefaultRenderDistance = 50
};
enum {
    DefaultVolume = 100
};
enum {
    DefaultCameraSpeed = 50
};
enum {
    DefaultCameraSmoothness = 80
};
enum {
    DefaultMinTimeStep = 9
};
}

Options::Options()
    : fullscreen(0),
      resolutionX(0),
      resolutionY(0),
      antiAliasing(0),
      renderDistance(DefaultRenderDistance),
      soundVolume(DefaultVolume),
      musicVolume(DefaultVolume),
      cameraSpeed(DefaultCameraSpeed),
      cameraSmoothness(DefaultCameraSmoothness),
      invertY(0),
      language(0),
      minTimeStep(DefaultMinTimeStep),
      archivalStories(1),
      bloom(1),
      graphics(2),
      shadows(2),
      particles(3)
{}

void Options::applyPreset(int preset)
{
    graphics = preset < 0 ? 0 : preset > 3 ? 3 : preset;
    if (graphics == 0) {
        bloom = 0;
        shadows = 0;
        particles = 0;
    } else if (graphics == 1) {
        bloom = 1;
        shadows = 1;
        particles = 2;
    } else if (graphics == 2) {
        bloom = 1;
        shadows = 2;
        particles = 3;
    }
}

void Options::load()
{
    std::ifstream file("options.cfg");
    bool sawGraphics = false;
    while (file.good()) {
        std::string key;
        file >> key;
        if (!file.good())
            break;
        if (key == "fullscreen")
            file >> fullscreen;
        if (key == "resolutionX")
            file >> resolutionX;
        if (key == "resolutionY")
            file >> resolutionY;
        if (key == "antiAliasing")
            file >> antiAliasing;
        if (key == "renderDistance")
            file >> renderDistance;
        if (key == "soundVolume")
            file >> soundVolume;
        if (key == "musicVolume")
            file >> musicVolume;
        if (key == "cameraSpeed")
            file >> cameraSpeed;
        if (key == "cameraSmoothness")
            file >> cameraSmoothness;
        if (key == "language")
            file >> language;
        if (key == "invertY")
            file >> invertY;
        if (key == "archivalStories")
            file >> archivalStories;
        if (key == "minTimeStep")
            file >> minTimeStep;
        if (key == "bloom")
            file >> bloom;
        if (key == "graphics") {
            file >> graphics;
            sawGraphics = true;
        }
        if (key == "shadows")
            file >> shadows;
        if (key == "particles")
            file >> particles;
        if (key == "interfaceStyle") {
            int look = 0;
            file >> look;
            ui_style::choose(look);
        }
    }
    if (ui_style::forced() >= 0) ui_style::choose(ui_style::forced());
    // An options.cfg from before 2.2.16 keeps its bloom choice: with bloom off it reads as Custom.
    if (!sawGraphics && !bloom)
        graphics = 3;
    graphics = graphics < 0 ? 0 : graphics > 3 ? 3 : graphics;
    shadows = shadows < 0 ? 0 : shadows > 2 ? 2 : shadows;
    particles = particles < 0 ? 0 : particles > 3 ? 3 : particles;
    // The player's language (plasma/Language.h): the catalogs lie beside fonts.txt in a content pack's
    // assets/lang folder.
    if (language < 0 || language >= plasma::lang::count()) language = 0;
    plasma::lang::folder(nova::asset("lang/fonts.txt").parent_path().wstring());
    plasma::lang::select(language);
}

void Options::save()
{
    auto write = [this](std::ofstream &file) {
        file << "fullscreen " << fullscreen << std::endl;
        file << "resolutionX " << resolutionX << std::endl;
        file << "resolutionY " << resolutionY << std::endl;
        file << "antiAliasing " << antiAliasing << std::endl;
        file << "renderDistance " << renderDistance << std::endl;
        file << "soundVolume " << soundVolume << std::endl;
        file << "musicVolume " << musicVolume << std::endl;
        file << "cameraSpeed " << cameraSpeed << std::endl;
        file << "cameraSmoothness " << cameraSmoothness << std::endl;
        file << "language " << language << std::endl;
        file << "invertY " << invertY << std::endl;
        file << "minTimeStep " << minTimeStep << std::endl;
        file << "archivalStories " << archivalStories << std::endl;
        file << "bloom " << bloom << std::endl;
        file << "graphics " << graphics << std::endl;
        file << "shadows " << shadows << std::endl;
        file << "particles " << particles << std::endl;
        file << "interfaceStyle " << ui_style::chosen() << std::endl;
    };
    // 2.2.18: written beside the old file and moved over it (see Options.h saveOptionsLater); the old
    // way, straight into options.cfg, when the move cannot be made.
    {
        std::ofstream file("options.cfg.tmp", std::ios::trunc);
        write(file);
        file.close();
        if (file && MoveFileExA("options.cfg.tmp", "options.cfg", MOVEFILE_REPLACE_EXISTING)) return;
    }
    DeleteFileA("options.cfg.tmp");
    std::ofstream direct("options.cfg");
    write(direct);
}

// 2.2.18 (FREEZE K): Apply in the options card wrote options.cfg on the game thread, inside the world's
// region lock (GameController::applyOptions), on D:'s hard disk; after the disk has idled (it spins down
// after 20 minutes on this PC's power plan) one write can wait seconds. A worker writes it now.
void saveOptionsLater(const Options &options)
{
    static std::mutex lock;          // one writer at a time
    static Options latest;
    static unsigned long long wanted = 0;
    unsigned long long mine;
    {
        std::lock_guard<std::mutex> hold(lock);
        latest = options;
        mine = ++wanted;
    }
    try {
        std::thread([mine] {
            std::lock_guard<std::mutex> hold(lock);
            if (mine == wanted) latest.save(); // a newer Apply's thread writes its own settings
        }).detach();
    } catch (...) {
        std::lock_guard<std::mutex> hold(lock);
        latest.save();
    }
}

}
