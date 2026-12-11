#pragma once
// Subset of the vanilla FreeImage.dll ABI used by Plasma.
enum FREE_IMAGE_FORMAT { FIF_UNKNOWN=-1, FIF_BMP=0, FIF_JPEG=2, FIF_PNG=13, FIF_PPM=14, FIF_TARGA=17, FIF_TIFF=18 };
struct FIBITMAP;
struct FIMEMORY;
extern "C" {
__declspec(dllimport) FIBITMAP* __stdcall FreeImage_LoadU(FREE_IMAGE_FORMAT,const wchar_t*,int);
__declspec(dllimport) FIBITMAP* __stdcall FreeImage_LoadFromMemory(FREE_IMAGE_FORMAT,FIMEMORY*,int);
__declspec(dllimport) FIMEMORY* __stdcall FreeImage_OpenMemory(unsigned char*,unsigned long);
__declspec(dllimport) void __stdcall FreeImage_CloseMemory(FIMEMORY*);
__declspec(dllimport) unsigned __stdcall FreeImage_GetWidth(FIBITMAP*);
__declspec(dllimport) unsigned __stdcall FreeImage_GetHeight(FIBITMAP*);
__declspec(dllimport) unsigned __stdcall FreeImage_GetLine(FIBITMAP*);
__declspec(dllimport) unsigned char* __stdcall FreeImage_GetScanLine(FIBITMAP*,int);
__declspec(dllimport) void __stdcall FreeImage_Unload(FIBITMAP*);
}
#pragma comment(linker, "/alternatename:__imp__FreeImage_LoadU@12=__imp___FreeImage_LoadU@12")
#pragma comment(linker, "/alternatename:__imp__FreeImage_LoadFromMemory@12=__imp___FreeImage_LoadFromMemory@12")
#pragma comment(linker, "/alternatename:__imp__FreeImage_OpenMemory@8=__imp___FreeImage_OpenMemory@8")
#pragma comment(linker, "/alternatename:__imp__FreeImage_CloseMemory@4=__imp___FreeImage_CloseMemory@4")
#pragma comment(linker, "/alternatename:__imp__FreeImage_GetWidth@4=__imp___FreeImage_GetWidth@4")
#pragma comment(linker, "/alternatename:__imp__FreeImage_GetHeight@4=__imp___FreeImage_GetHeight@4")
#pragma comment(linker, "/alternatename:__imp__FreeImage_GetLine@4=__imp___FreeImage_GetLine@4")
#pragma comment(linker, "/alternatename:__imp__FreeImage_GetScanLine@8=__imp___FreeImage_GetScanLine@8")
#pragma comment(linker, "/alternatename:__imp__FreeImage_Unload@4=__imp___FreeImage_Unload@4")
