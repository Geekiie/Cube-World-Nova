#pragma once
// Nova's shadow maps (2.2.16). The passes live in src/cube/NovaShadows.inl, which
// GameControllerRender.cpp includes and runs before the world's terrain pass. Its depth targets are
// D3DPOOL_DEFAULT: main.cpp's resetDevice releases them before IDirect3DDevice9::Reset, and the next
// frame recreates them.
namespace cube { namespace shadows {
void releaseDevice();
} }
