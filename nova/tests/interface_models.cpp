#include "cube/CubeShader.h"
#include <cstdio>
#include <cmath>
#include <windows.h>

int main() {
    HWND window = CreateWindowW(L"STATIC",L"Preview shader verification",WS_POPUP,0,0,16,16,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    IDirect3D9 *d3d=Direct3DCreate9(D3D_SDK_VERSION);
    IDirect3DDevice9 *device=nullptr;
    if(!window || !d3d)return 1;
    D3DPRESENT_PARAMETERS parameters{};
    parameters.Windowed=TRUE;
    parameters.BackBufferWidth=parameters.BackBufferHeight=16;
    parameters.BackBufferFormat=D3DFMT_UNKNOWN;
    parameters.SwapEffect=D3DSWAPEFFECT_DISCARD;
    parameters.hDeviceWindow=window;
    if(FAILED(d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&parameters,&device)))return 2;
    bool passed=true;
    {
        cube::CubeShader shader(device);
        if(!shader.initialize())return 3;
        const float ranges[]={102.f,196.f,260.f,550.f};
        for(float range:ranges) {
            shader.setCameraPosition(plasma::Vector<3,float>(127.f,128.f,136.f));
            shader.setFogScale(range);
            const float before=shader.fogReciprocal();
            shader.applyInterfaceModel();
            const float after=shader.fogReciprocal();
            float eye[4]{-1.f,-1.f,-1.f,-1.f};
            HRESULT read=device->GetVertexShaderConstantF(36,eye,1);
            shader.setCameraPosition(plasma::Vector<3,float>(127.f,128.f,136.f));
            shader.setFogScale(range);
            float returned=shader.fogReciprocal();
            passed &= SUCCEEDED(read) && std::abs(1.f/range-before)<1.e-7f &&
                      after==0.f && eye[0]==0 && eye[1]==0 && eye[2]==0 && returned==before;
            std::printf("World %g blocks, device reciprocal %.9f -> interface %.9f at eye (%g,%g,%g) -> world %.9f.\n",range,before,after,eye[0],eye[1],eye[2],returned);
        }
    }
    device->Release();d3d->Release();DestroyWindow(window);
    return passed?0:4;
}
