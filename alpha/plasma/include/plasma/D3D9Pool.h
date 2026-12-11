#pragma once
// 2.2.222c (test harness only): the pool for resources Alpha kept in D3DPOOL_MANAGED. A game run by
// menu-probe.py lives on a private desktop, where only a Direct3D 9Ex device can be created, and 9Ex
// has no managed pool; on that device they go to the default pool (textures dynamic, so they can
// still be locked). Every ordinary start makes a plain Direct3D 9 device and keeps Alpha's managed
// pool. The device is asked, not a flag, so every module (the game and its plugins) agrees.
#include <d3d9.h>
namespace plasma {
inline bool exDevice(IDirect3DDevice9 *device)
{
    static int known = -1;
    if (known < 0 && device) {
        IDirect3DDevice9Ex *ex = 0;
        known = SUCCEEDED(device->QueryInterface(__uuidof(IDirect3DDevice9Ex), reinterpret_cast<void **>(&ex))) ? 1 : 0;
        if (ex) ex->Release();
    }
    return known == 1;
}
inline D3DPOOL managedPool(IDirect3DDevice9 *device) { return exDevice(device) ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED; }
inline DWORD managedTextureUsage(IDirect3DDevice9 *device) { return exDevice(device) ? D3DUSAGE_DYNAMIC : 0; }
inline DWORD managedBufferUsage(IDirect3DDevice9 *device) { return exDevice(device) ? D3DUSAGE_DYNAMIC : 0; }
}
