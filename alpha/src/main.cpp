#include "Nova.h"
// WinMain opens the window, Direct3D 9, XAudio2 and DirectInput 8, creates the game and runs the message loop. each frame copies input, updates and renders the game, and waits for the configured minimum frame time.
#include <winsock2.h>
#include <windows.h>
#include "cube/SessionClock.h"
#include "cube/CrashGuard.h"
#include "cube/Clipboard.h"
#include <mmsystem.h>
#include <shellapi.h>
#include <direct.h>
#include <d3d9.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <string>
#include <cstdio>
#include <vector>
#include <algorithm>

#include "plasma/D3D9Engine.h"
#include "plasma/D3D9Pool.h"
#include "plasma/FontEngine.h"
#include "plasma/Vector.h"
#include "cube/CubeShader.h"
#include "cube/WollayControls.h"
#include "cube/Gamepad.h" // 2.2.224: controller support
#include "cube/GameController.h"
#include "cube/DefaultBlocks.h"
#include "cube/Options.h"
#include "cube/XAudio2Engine.h"

#include "cube/PlaytestInput.h"
#include "cube/FieldFrameTiming.h"
#include "cube/FrameComparison.h"
#include "cube/PlaytestUi.h"
#include "VigilSurveyFrame.h"
#include "cube/NovaBloom.h"
#include "cube/NovaShadows.h"
#include "cube/FlashTrace.h"

using namespace cube;

// The device's settings (anonymous: this file's own): an anti-aliasing option step is two samples;
// a failed reset is retried every 100 ms.
namespace {
enum {
    SamplesPerAntiAliasingStep = 2
};
enum {
    DeviceResetRetryDelay = 100
};
}

IDirect3DDevice9 *g_device;

IDirect3D9 *g_direct3d;

CubeShader *g_shader;

HWND g_window;

HINSTANCE g_instance;

GameController *g_game;

plasma::D3D9Engine *g_engine;

bool g_cursorShown; // the cursor was free in the last frame
bool g_deviceLost;  // Present reported D3DERR_DEVICELOST.
// 2.2.15: a reset is asked for by WM_SIZE / WM_SETFOCUS / an options change and done between frames
// (resetDevice), never inside WndProc; the back buffer the device has now, to skip needless resets.
bool g_resetWanted;
UINT g_backWidth, g_backHeight;
int g_backAntiAliasing = -1;
bool g_backFullscreen;
bool g_resourcesReleased;
// The global options hold the display settings in use.
Options options;

bool g_readInput = true; // never cleared

bool resetDevice(bool unused);

LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    // A click or key that closed Controls still belongs to that panel until released.
    static bool editorButton[3]{}, editorKey[256]{}, editorChar[256]{};
    const bool pressed=message==WM_LBUTTONDOWN || message==WM_MBUTTONDOWN || message==WM_RBUTTONDOWN;
    const bool released=message==WM_LBUTTONUP || message==WM_MBUTTONUP || message==WM_RBUTTONUP;
    if (pressed || released) {
        const int slot=(message==WM_LBUTTONDOWN || message==WM_LBUTTONUP)?0:
            (message==WM_RBUTTONDOWN || message==WM_RBUTTONUP)?1:2;
        if (released && editorButton[slot]) { editorButton[slot]=false; return 0; }
        if (pressed) editorButton[slot]=controls::editing();
    }
    const unsigned scan=(unsigned(lParam)>>16)&255u;
    if ((message==WM_KEYUP || message==WM_SYSKEYUP) && wParam<256 && editorKey[wParam]) {
        editorKey[wParam]=false; editorChar[scan]=false; return 0;
    }
    if ((message==WM_CHAR || message==WM_SYSCHAR) && editorChar[scan]) return 0;
    if ((message==WM_KEYDOWN || message==WM_SYSKEYDOWN) && wParam<256) {
        if (editorKey[wParam] && (lParam & (1L<<30))) return 0;
        editorKey[wParam]=controls::editing(); editorChar[scan]=controls::editing();
    }
    if (controls::editing()) {
        if (message == WM_KEYDOWN || message == WM_SYSKEYDOWN) {
            if (!(lParam & (1L << 30)))
                controls::keyDown((int)wParam);
            return 0;
        }
        if (message == WM_LBUTTONDOWN || message == WM_MBUTTONDOWN || message == WM_RBUTTONDOWN) {
            int key = message == WM_LBUTTONDOWN ? VK_LBUTTON : message == WM_RBUTTONDOWN ? VK_RBUTTON : VK_MBUTTON;
            controls::click(key, (short)LOWORD(lParam), (short)HIWORD(lParam));
            return 0;
        }
        if(message==WM_MOUSEWHEEL) {
            controls::wheel(GET_WHEEL_DELTA_WPARAM(wParam));return 0;
        }
        if (message == WM_CHAR)return 0;
    }
    switch (message) {
    // 2.2.19 (RENDER C, white flashes): the window class painted the client area with the white window
    // brush whenever Windows asked for a repaint (an overlapping window, toast or overlay going away, a
    // restore, the window coming back from "not responding"), and that white stayed up until the next
    // Present: a one-frame white flash. The game draws the whole client area itself every frame, so
    // nothing is erased or painted here (the class brush is black as well, for anything else).
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        BeginPaint(window, &paint);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_SIZE:
    case WM_SETFOCUS:
        // 2.2.15: Alpha reset the device right here, waiting under the update locks for the chunk
        // mesher's pass (seconds on a deep town chunk); a focus change then froze the window, and a
        // long wait made Windows close it as "not responding". The loop resets between frames.
        g_resetWanted = true;
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_CLOSE:
        DestroyWindow(window);
        break;
    case WM_CHAR:
        if (wParam == 0x16) { // Ctrl+V (Clipboard.h)
            cube::clipboard::paste(*g_engine, *g_game);
            return 0;
        }
        g_engine->characterEntered((int)wParam);
        g_game->onKeyTyped((char)wParam);
        return 0;
    case WM_KEYUP:
        g_engine->keyReleased((unsigned short)wParam);
        g_game->handleKeyUp((unsigned char)wParam);
        return 0;
    case WM_KEYDOWN:
        g_engine->keyPressed((unsigned short)wParam);
        g_game->handleKeyDown((unsigned char)wParam);
        return 0;
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
        // 2.2.16: Left Alt sneaks now. A key pressed while it is held arrives as a system key; the game
        // still gets it (the lamp, the map). Alt itself, F10 and Alt+F4 keep Windows' handling; the
        // window-menu loop that Alt would open is refused at WM_SYSCOMMAND below.
        if (wParam < 256 && wParam != VK_MENU && wParam != VK_F10 && wParam != VK_F4) {
            if (message == WM_SYSKEYDOWN) {
                g_engine->keyPressed((unsigned short)wParam);
                g_game->handleKeyDown((unsigned char)wParam);
            } else {
                g_engine->keyReleased((unsigned short)wParam);
                g_game->handleKeyUp((unsigned char)wParam);
            }
        }
        return DefWindowProcW(window, message, wParam, lParam);
    case WM_SYSCHAR:
        return 0; // Alt + a letter: no menu-mnemonic search (it would only beep)
    case WM_LBUTTONDOWN:
        g_game->handleButtonDown(plasma::MOUSE_BUTTON_LEFT);
        break;
    case WM_LBUTTONUP:
        g_game->handleButtonUp(plasma::MOUSE_BUTTON_LEFT);
        break;
    case WM_RBUTTONDOWN:
        g_game->handleButtonDown(plasma::MOUSE_BUTTON_RIGHT);
        break;
    case WM_RBUTTONUP:
        g_game->handleButtonUp(plasma::MOUSE_BUTTON_RIGHT);
        break;
    case WM_MBUTTONDOWN:
        g_game->handleButtonDown(plasma::MOUSE_BUTTON_MIDDLE);
        break;
    case WM_MBUTTONUP:
        g_game->handleButtonUp(plasma::MOUSE_BUTTON_MIDDLE);
        break;
    case WM_MOUSEWHEEL: {
        short delta = GET_WHEEL_DELTA_WPARAM(wParam);
        if (delta < 0)
            delta = -1;
        else if (delta > 0)
            delta = 1;
        g_game->handleMouseWheel(delta);
        break;
    }
    case WM_MOUSEMOVE:
    case WM_KILLFOCUS:
        break;
    case WM_SYSCOMMAND:
        // Alt (or F10) alone opens the window's menu loop, which holds every frame until the next
        // key. The window has no menu, so the loop is refused; Alt+F4 and the rest still pass.
        if ((wParam & 0xFFF0) == SC_KEYMENU)
            return 0;
        return DefWindowProcW(window, message, wParam, lParam);
    default:
        return DefWindowProcW(window, message, wParam, lParam);
    }
    return 1;
}

// One frame: updates the game with the elapsed time, applies changed display options, renders and
// presents. 2.2.19: draw false (a minimized window) updates only.
void frame(bool draw)
{
    if (!g_device || !g_game)
        return;
    static std::uint64_t s_lastTime; // Previous frame time.
    auto now = session_clock::milliseconds();
    if (!s_lastTime)
        s_lastTime = now;
    field_timing::begin();
    cube::crash_guard::stage("update");
    g_game->update(int((std::min)(now - s_lastTime, std::uint64_t(2147483647))));
    field_timing::mark(field_timing::Gameplay);
    if (g_game->m_options.resolutionX != options.resolutionX || g_game->m_options.resolutionY != options.resolutionY ||
        g_game->m_options.fullscreen != options.fullscreen || g_game->m_options.antiAliasing != options.antiAliasing) {
        options = g_game->m_options;
        g_resetWanted = true;
    }
    s_lastTime = now;
    if (!draw) {
        field_timing::finish();
        return;
    }
    cube::crash_guard::stage("render");
    g_game->render();
    field_timing::mark(field_timing::Draw);
    cube::crash_guard::stage("capture");
    playtest::ui::rendered(*g_game,g_device);
    field_timing::mark(field_timing::Capture);
    // 2.2.19 (RENDER C): the hang watch's note of what this frame gave the GPU, and NOVA_FLASH_TRACE's
    // look at the finished picture (FlashTrace.h).
    {
        auto &state = flash_trace::state();
        state.foreground = GetForegroundWindow() == g_window;
        state.minimized = IsIconic(g_window) != FALSE;
        char note[400];
        flash_trace::describe(note, sizeof(note));
        cube::crash_guard::note(note);
        flash_trace::endFrame(g_device);
    }
    cube::crash_guard::stage("present");
    if (g_device->Present(0, 0, 0, 0) == D3DERR_DEVICELOST)
        g_deviceLost = true;
    field_timing::finish();
}

// 2.2.222c (test harness only): where a probe run's device setup stopped (menu-probe.py reads it).
static void probeNote(const char *step, long code)
{
    const wchar_t *probe = _wgetenv(L"NOVA_PLAYTEST_UI");
    if (!probe || !*probe) return;
    std::wstring path = std::wstring(probe) + L".d3d.txt";
    if (FILE *f = _wfopen(path.c_str(), L"a")) { fprintf(f, "%s %08lx\n", step, (unsigned long)code); fclose(f); }
}

// Creates the device for the window, the engine (with the system font directory) and the shader.
bool initializeDirect3D()
{
    g_direct3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!g_direct3d)
        return false;
    D3DPRESENT_PARAMETERS parameters;
    ZeroMemory(&parameters, sizeof(parameters));
    parameters.MultiSampleType = D3DMULTISAMPLE_NONE;
    parameters.MultiSampleQuality = 0;
    parameters.BackBufferWidth = GetSystemMetrics(SM_CXSCREEN);
    parameters.BackBufferHeight = GetSystemMetrics(SM_CYSCREEN);
    parameters.Windowed = TRUE;
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    parameters.EnableAutoDepthStencil = TRUE;
    parameters.AutoDepthStencilFormat = D3DFMT_D24S8;
    if (g_direct3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_window,
                                 D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED, &parameters,
                                 &g_device) != D3D_OK) {
        g_direct3d->Release();
        g_direct3d = 0;
        // 2.2.222c (test harness only, NOVA_PLAYTEST_UI): a run on menu-probe.py's private desktop,
        // where only a Direct3D 9Ex device can be made. Its managed resources go to the default pool
        // (plasma/D3D9Pool.h). An ordinary start never comes here.
        const wchar_t *probe = _wgetenv(L"NOVA_PLAYTEST_UI");
        IDirect3D9Ex *direct3dEx = 0;
        IDirect3DDevice9Ex *deviceEx = 0;
        if (!probe || !*probe) return false;
        HRESULT made = Direct3DCreate9Ex(D3D_SDK_VERSION, &direct3dEx);
        probeNote("create9ex", made);
        if (FAILED(made)) return false;
        made = direct3dEx->CreateDeviceEx(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_window,
                                          D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED,
                                          &parameters, 0, &deviceEx);
        probeNote("deviceex", made);
        if (FAILED(made)) {
            direct3dEx->Release();
            return false;
        }
        g_direct3d = direct3dEx;
        g_device = deviceEx;
    }
    g_engine = new plasma::D3D9Engine(g_device);
    g_engine->getFontEngine()->addFontPath(L"c:\\windows\\fonts");
    if (!g_engine->setupShadersAndFrameBuffer()) {
        probeNote("engine-setup-failed", 0);
        g_device->Release();
        g_device = 0;
        g_direct3d->Release();
        g_direct3d = 0;
        return false;
    }
    g_shader = new CubeShader(g_device);
    if (!g_shader->initialize()) {
        probeNote("shader-failed", 0);
        delete g_shader;
        g_device->Release();
        g_device = 0;
        g_direct3d->Release();
        g_direct3d = 0;
        return false;
    }
    RECT client;
    GetClientRect(g_window, &client);
    g_engine->setViewport(0, 0, client.right, client.bottom, true);
    return true;
}

// Resets the device to the window's client size (or the options' resolution in fullscreen) and the
// options' antialiasing, under the game's update locks.
bool resetDevice(bool unused)
{
    bool fullscreen = options.fullscreen != 0;
    RECT client;
    if (fullscreen) {
        client.right = options.resolutionX;
        client.bottom = options.resolutionY;
    } else {
        GetClientRect(g_window, &client);
    }
    if (client.right <= 0 || client.bottom <= 0)
        return true;
    if (g_device) {
        // 2.2.15: a lost device waits until Windows hands it back; a windowed focus change with the
        // same back buffer needs no reset at all (Alpha reset on every WM_SETFOCUS).
        const HRESULT state = g_device->TestCooperativeLevel();
        if (state == D3DERR_DEVICELOST)
            return false;
        if (state == D3D_OK && !g_deviceLost && !g_resourcesReleased && UINT(client.right) == g_backWidth &&
            UINT(client.bottom) == g_backHeight && options.antiAliasing == g_backAntiAliasing &&
            fullscreen == g_backFullscreen)
            return true;
        // The workers' locks without waiting in the message loop: ask the chunk and map threads to
        // pause between passes, and come back next loop until they have.
        if (g_game) {
            g_game->m_deviceResetPending.store(true);
            if (!g_game->tryBeginUpdate())
                return false;
        }
        if (g_engine && !g_resourcesReleased) {
            g_engine->releaseDeviceResources();
            g_engine->setViewport(0, 0, client.right, client.bottom, true);
        }
        // Nova's bloom targets are D3DPOOL_DEFAULT: Reset fails while they live. The next frame
        // recreates them at the new size.
        if (!g_resourcesReleased) {
            bloom::releaseDevice();
            shadows::releaseDevice();   // 2.2.16: the shadow maps are D3DPOOL_DEFAULT too
            flash_trace::releaseDevice();   // 2.2.19/2.2.20: the flash trace's probe targets and queries
        }
        g_resourcesReleased = true;
        D3DPRESENT_PARAMETERS parameters;
        ZeroMemory(&parameters, sizeof(parameters));
        if (!options.antiAliasing)
            parameters.MultiSampleType = D3DMULTISAMPLE_NONE;
        else
            parameters.MultiSampleType = (D3DMULTISAMPLE_TYPE)(options.antiAliasing * SamplesPerAntiAliasingStep);
        parameters.MultiSampleQuality = 0;
        parameters.BackBufferFormat = D3DFMT_A8R8G8B8;
        parameters.BackBufferWidth = client.right;
        parameters.BackBufferHeight = client.bottom;
        parameters.Windowed = !fullscreen;
        parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
        parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
        parameters.EnableAutoDepthStencil = TRUE;
        parameters.AutoDepthStencilFormat = D3DFMT_D24S8;
        // One attempt per loop (Alpha spun here until it worked, with the window unanswered).
        const bool reset = g_device->Reset(&parameters) == D3D_OK;
        if (g_game) {
            g_game->endUpdate();
            if (reset) {
                g_game->m_deviceResetPending.store(false);
                g_game->setWindowSize(client.right, client.bottom);
            }
        }
        if (!reset) {
            Sleep(DeviceResetRetryDelay);
            return false;
        }
        g_resourcesReleased = false;
        if (g_engine)
            g_engine->restoreDeviceResources();
        g_backWidth = UINT(client.right);
        g_backHeight = UINT(client.bottom);
        g_backAntiAliasing = options.antiAliasing;
        g_backFullscreen = fullscreen;
    }
    g_deviceLost = false;
    return true;
}

// Opens the window and the devices, creates the game and runs the message loop until WM_QUIT.
// Command line: "server" hosts, any other first argument is a server address to join.
int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
    cube::crash_guard::install(L"client"); // 2.2.15: a crash leaves nova\logs\crash.log and a minidump
    const bool fileOnly=GetEnvironmentVariableW(L"NOVA_VIGIL_QA",nullptr,0)>0;
    const bool towerPhoto=fileOnly && GetEnvironmentVariableW(L"NOVA_VIGIL_TOWER_PHOTO",nullptr,0)>0;
    if(fileOnly) {
        if(!vigil::survey_frame::isolated() || !GetEnvironmentVariableW(L"NOVA_PLAYTEST_UI",nullptr,0))return 8;
        SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);
    }
    if (!nova::start()) return 2;
    if (nova::checking()) return 0;
    g_instance = instance;
    WSADATA winsock;
    WSAStartup(MAKEWORD(2, 2), &winsock);

    WNDCLASSW windowClass;
    windowClass.style = 0;
    windowClass.lpfnWndProc = WndProc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = g_instance;
    windowClass.hIcon = LoadIconW(g_instance, L"Cube");
    windowClass.hCursor = 0;
    // 2.2.19: black, not the white window colour (see WM_ERASEBKGND).
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszMenuName = L"Cube";
    windowClass.lpszClassName = L"Cube";
    if (!RegisterClassW(&windowClass))
        return 0;
    // The window starts at 200, 200, 800 x 600 pixels.
    g_window = CreateWindowExW(0, L"Cube", L"Cube", WS_OVERLAPPEDWINDOW | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 200, 200,
                               towerPhoto?1936:fileOnly?1296:800, towerPhoto?1119:fileOnly?759:600, 0, 0, g_instance, 0);
    if (!g_window)
        return 0;
    if (!initializeDirect3D()) {
        if(fileOnly)return 9;
        MessageBoxA(g_window,
                    "Could not initialize Direct3D. Please make sure the latest DirectX End-User Runtime is installed: "
                    "http://www.microsoft.com/en-us/download/details.aspx?id=35",
                    "Cube World", MB_OK);
        return 0;
    }

    // The distinct display resolutions, for the options screen.
    UINT modeCount = g_direct3d->GetAdapterModeCount(D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8);
    std::vector<plasma::Vector<2, int>> resolutions;
    for (UINT i = 0; i < modeCount; i++) {
        D3DDISPLAYMODE mode;
        g_direct3d->EnumAdapterModes(D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8, i, &mode);
        bool known = false;
        for (std::vector<plasma::Vector<2, int>>::iterator it = resolutions.begin(); it != resolutions.end(); ++it) {
            if (*it == plasma::Vector<2, int>(mode.Width, mode.Height)) {
                known = true;
                break;
            }
        }
        if (!known)
            resolutions.push_back(plasma::Vector<2, int>(mode.Width, mode.Height));
    }
    options.resolutionX = GetSystemMetrics(SM_CXSCREEN);
    options.resolutionY = GetSystemMetrics(SM_CYSCREEN);
    options.load();
    // In a private desktop survey only the renderer and the opted-in
    // native command file participate. Do not acquire or move input devices.
    if(fileOnly) {
        options.soundVolume=options.musicVolume=0;
        options.fullscreen=0;
        options.antiAliasing=0;
    }

    XAudio2Engine audio;
    if (!audio.initialize()) {
        if(fileOnly)return 10;
        MessageBoxA(g_window,
                    "Could not initialize XAudio2. Please make sure the latest DirectX End-User Runtime is installed: "
                    "http://www.microsoft.com/en-us/download/details.aspx?id=35",
                    "Cube World", MB_OK);
        return 0;
    }
    audio.setMusicVolume(options.musicVolume * 0.01f, 0);

    IDirectInput8W *input=nullptr;
    IDirectInputDevice8W *keyboard=nullptr,*mouse=nullptr;
    if(!fileOnly) {
        if (DirectInput8Create(instance, DIRECTINPUT_VERSION, IID_IDirectInput8W, (void **)&input, 0) != DI_OK) {
            MessageBoxA(g_window,
                        "Could not initialize DirectInput8. Please make sure the latest DirectX End-User Runtime is "
                        "installed: http://www.microsoft.com/en-us/download/details.aspx?id=35",
                        "Cube World", MB_OK);
            return 0;
        }
        input->CreateDevice(GUID_SysKeyboard, &keyboard, 0);
        keyboard->SetDataFormat(&c_dfDIKeyboard);
        keyboard->SetCooperativeLevel(g_window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
        keyboard->Acquire();
        input->CreateDevice(GUID_SysMouse, &mouse, 0);
        mouse->SetDataFormat(&c_dfDIMouse);
        mouse->SetCooperativeLevel(g_window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
        mouse->Acquire();
    }

    int argumentCount = 0;
    bool server = false;
    std::string serverAddress;
    LPWSTR *arguments = CommandLineToArgvW(GetCommandLineW(), &argumentCount);
    if (arguments) {
        if (argumentCount >= 2) {
            if (std::wstring(arguments[1]) == L"server")
                server = true;
            else {
                std::wstring address(arguments[1]);
                serverAddress = narrowString(address);
            }
        }
        LocalFree(arguments);
    }
    _mkdir("Save");

    g_game = new GameController(g_device, g_shader, g_engine, &audio, &options, &resolutions, server, serverAddress);
    if(fileOnly)g_resetWanted=true; // no ShowWindow / WM_SIZE in this path
    if(!fileOnly) {
        ShowWindow(g_window, SW_MAXIMIZE);
        SetCursor(0);
        ShowCursor(FALSE);
        UpdateWindow(g_window);
        SetFocus(g_window);
    }
    timeBeginPeriod(1);

    MSG message;
    bool previouslyForeground=false;
    // 2.2.17 (freezes): a main thread stuck for 12 s leaves a "hang" entry with every thread's stack in
    // nova\logs\crash.log (CrashGuard.h watch); the loop beats once a pass.
    cube::crash_guard::watch(12000);
    cube::crash_guard::window(g_window);
    for (;;) {
        cube::crash_guard::beat();
        auto frameStart = session_clock::milliseconds();
        if (PeekMessageW(&message, 0, 0, 0, PM_NOREMOVE) == TRUE) {
            if (!GetMessageW(&message, 0, 0, 0))
                break;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (g_game->m_quit)
            PostQuitMessage(0);
        // GetFocus is thread-local. A covered client can retain its own last
        // focus window even while another game owns the physical mouse.
        // 2.2.224: a scripted controller test (NOVA_PLAYTEST_PAD, Gamepad.cpp) runs on a hidden desktop,
        // where the window is never the foreground one; it reads its pad as if focused.
        static const bool padProbe=GetEnvironmentVariableW(L"NOVA_PLAYTEST_PAD",nullptr,0)>0;
        const bool foreground=!fileOnly && g_readInput && ((GetForegroundWindow()==g_window && GetFocus()==g_window) || padProbe) && !IsIconic(g_window);
        if (foreground) {
            if(!previouslyForeground) {
                keyboard->Acquire();mouse->Acquire();
                DIMOUSESTATE discarded{};
                mouse->GetDeviceState(sizeof(discarded),&discarded);
                g_cursorShown=g_game->isCursorVisible();
            }
            // A free cursor appears where the engine's pointer is; otherwise it is kept in the middle of the
            // focused window.
            RECT client;
            GetClientRect(g_window, &client);
            POINT cursor;
            GetCursorPos(&cursor);
            ScreenToClient(g_window, &cursor);
            if (g_game->isCursorVisible()) {
                if (!g_cursorShown) {
                    POINT pointer;
                    pointer.x = (int)g_engine->getPointer()[0];
                    pointer.y = (int)g_engine->getPointer()[1];
                    ClientToScreen(g_window, &pointer);
                    SetCursorPos(pointer.x, pointer.y);
                }
                g_cursorShown = true;
            } else {
                cursor.x = client.right / 2;
                cursor.y = client.bottom / 2;
                g_cursorShown = false;
                ClientToScreen(g_window, &cursor);
                SetCursorPos(cursor.x, cursor.y);
            }
        }
        if (foreground) {
            unsigned char keys[256]{};
            keyboard->GetDeviceState(sizeof(keys), keys);
            DIMOUSESTATE mouseState{};
            mouse->GetDeviceState(sizeof(mouseState), &mouseState);
            // 2.2.224: the controller presses the keys and buttons of the actions it plays (Gamepad.h);
            // a key, a click or mouse motion hands the prompts back to the keyboard.
            {
                bool real = mouseState.lX || mouseState.lY || mouseState.lZ;
                for (int b = 0; b < 4 && !real; ++b) real = mouseState.rgbButtons[b] != 0;
                for (int k = 0; k < 256 && !real; ++k) real = keys[k] != 0;
                cube::gamepad::frame(*g_game, g_window, keys, mouseState.rgbButtons, real, options.fullscreen);
            }
            g_game->m_inputs[InputKeyShift] = keys[DIK_LSHIFT] != 0;
            g_game->m_inputs[InputKeyShift2] = keys[DIK_LSHIFT] != 0;
            controls::sample(g_game->m_inputs, keys, mouseState.rgbButtons, g_game->isCursorVisible());
            if (g_game->isCursorVisible() && !playtest::ui::holdingPointer()) {
                POINT cursor;
                GetCursorPos(&cursor);
                if (!options.fullscreen)
                    ScreenToClient(g_window, &cursor);
                g_game->handleMouseMove((float)cursor.x, (float)cursor.y);
            } else if (!g_game->isCursorVisible()) {
                g_game->handleMouseMove((float)mouseState.lX, (float)mouseState.lY);
            }
            g_game->m_moveStick = plasma::Vector<2, int>(0, 0);
            g_game->m_lookStick = plasma::Vector<2, int>(0, 0);
            cube::gamepad::sticks(*g_game);
        } else {
            std::fill_n(g_game->m_inputs, InputCount, false);
            if(previouslyForeground){keyboard->Unacquire();mouse->Unacquire();cube::gamepad::release(g_window);}
            unsigned char released[256]{},buttons[8]{};
            controls::sample(g_game->m_inputs,released,buttons,g_game->isCursorVisible());
            g_game->m_moveStick=g_game->m_lookStick=plasma::Vector<2,int>(0,0);
        }
        previouslyForeground=foreground;
        playtest::sample(*g_game);
        // A disposable local surveyor must qualify for the Crown's level-80
        // gate before travel. Leave the gate and normal character creation alone.
        if(towerPhoto && !g_game->m_connected && g_game->m_player &&
           std::string_view(playtest::ui::screen(*g_game))=="game" &&
           g_game->m_world.getName()=="Vantage" && g_game->m_world.getSeed()==124198 &&
           g_game->m_player->m_entityData.level<80) {
            g_game->m_world.enterRegions();
            g_game->m_player->m_entityData.level=80;
            g_game->m_world.leaveRegions();
        }
        playtest::ui::poll(*g_game,*g_engine);
        playtest::recordComparisonFrame(*g_game);
        if ((g_resetWanted || g_deviceLost) && resetDevice(false))
            g_resetWanted = false;
        // While the device waits for its reset, the loop keeps answering Windows without drawing.
        if (g_resourcesReleased || (g_deviceLost && g_device->TestCooperativeLevel() != D3D_OK)) {
            Sleep(10);
            continue;
        }
        // 2.2.19 (RENDER C, the player's three "13 s" hangs, each with the main thread inside Present in the
        // NVIDIA driver's wait): a minimized window (and a 0 x 0 client) has nowhere to show a frame, and a
        // windowed Present to it can wait in the driver until the window is shown again; the hang watch
        // then logged the wait as a hang (at 12 s; the entries' "12.9 s" was the watch's limit, not the
        // wait's length). While minimized the loop answers Windows and the game keeps its clock (an
        // update without a draw), drawing nothing; the first frame after the restore draws as usual.
        {
            RECT client{};
            GetClientRect(g_window, &client);
            if (IsIconic(g_window) || client.right <= 0 || client.bottom <= 0) {
                frame(false);
                cube::crash_guard::stage("minimized");
                Sleep(15);
                continue;
            }
        }
        frame(true);
        if(fileOnly)vigil::survey_frame::sample(*g_game);
        auto elapsed = session_clock::milliseconds() - frameStart;
        if ((int)elapsed < g_game->m_options.minTimeStep)
            Sleep(g_game->m_options.minTimeStep - elapsed);
        // 2.2.19: in the background (another window in front) at most about 30 frames a second, so a covered
        // window does not queue frames to the driver faster than the desktop takes them.
        if (!foreground) {
            const auto spent = session_clock::milliseconds() - frameStart;
            if (spent < 33)
                Sleep(33 - spent);
        }
    }
    timeEndPeriod(1);

    delete g_game;
    delete g_engine;
    if(keyboard)keyboard->Release();
    if(mouse)mouse->Release();
    if(input)input->Release();
    delete g_shader;
    if (g_device)
        g_device->Release();
    if (g_direct3d)
        g_direct3d->Release();
    WSACleanup();
    return 0;
}
