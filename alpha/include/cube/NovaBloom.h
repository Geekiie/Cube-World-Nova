#pragma once
// Nova's bloom, light shafts and grade (2.2.9). The passes live in src/cube/NovaBloom.inl, which
// GameControllerRender.cpp includes and runs at the end of the world pass, before the interface.
// Its render targets are D3DPOOL_DEFAULT textures: main.cpp's resetDevice releases them before
// IDirect3DDevice9::Reset, and the next frame recreates them at the new back-buffer size.
namespace cube { namespace bloom {
void releaseDevice();
} }
