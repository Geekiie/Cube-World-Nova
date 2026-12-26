// CubeShader manages Direct3D 9 shaders and their constants.
#include "cube/CubeShader.h"
#include "cube/BodyVoxelPose.h"
// Shader headers are generated from the HLSL sources listed in shaders.json.
#include "cube/shaders/WorldVertexShader.h"
#include "cube/shaders/WorldPixelShader.h"
#include "cube/shaders/SkyPixelShader.h"
#include "cube/shaders/WaterPixelShader.h"
#include "cube/shaders/UnusedPixelShader.h"
#include "cube/shaders/CloudPixelShader.h"
#include <cmath>
#include <cstring>

namespace cube {
using plasma::Matrix;
using plasma::Vector;

// A shader constant's four floats, built from a colour.
struct ShaderColor {
    float r, g, b, a;

    ShaderColor() {}
    ShaderColor(float r, float g, float b, float a)
        : r(r),
          g(g),
          b(b),
          a(a)
    {}
    operator const float *() const { return &r; }
};

CubeShader::CubeShader(IDirect3DDevice9 *device)
    : m_device(device)
{
    m_vertexShader = 0;
    m_pixelShader = 0;
    m_skyPixelShader = 0;
    m_cloudPixelShader = 0;
    m_waterPixelShader = 0;
    m_unusedPixelShader = 0;
    m_vertexDeclaration = 0;
}

CubeShader::~CubeShader()
{
    if (m_vertexShader)
        m_vertexShader->Release();
    if (m_pixelShader)
        m_pixelShader->Release();
    if (m_waterPixelShader)
        m_waterPixelShader->Release();
    if (m_skyPixelShader)
        m_skyPixelShader->Release();
    if (m_cloudPixelShader)
        m_cloudPixelShader->Release();
    if (m_unusedPixelShader)
        m_unusedPixelShader->Release();
    if (m_vertexDeclaration)
        m_vertexDeclaration->Release();
}

void CubeShader::apply()
{
    m_device->SetVertexDeclaration(m_vertexDeclaration);
    m_device->SetVertexShader(m_vertexShader);
    m_device->SetPixelShader(m_pixelShader);
}

void CubeShader::applyInterfaceModel()
{
    apply();
    // Inventory models and portraits use their own view at the origin. The
    // shorter range over a lake or mine must end with the world pass.
    setCameraPosition(Vector<3, float>(0.0f, 0.0f, 0.0f));
    const float noFog[4] = {};
    m_device->SetVertexShaderConstantF(m_fogScale, noFog, 1);
}

void CubeShader::applyCloud()
{
    m_device->SetVertexDeclaration(m_vertexDeclaration);
    m_device->SetVertexShader(m_vertexShader);
    m_device->SetPixelShader(m_cloudPixelShader);
}

void CubeShader::applySky()
{
    m_device->SetVertexDeclaration(m_vertexDeclaration);
    m_device->SetVertexShader(m_vertexShader);
    m_device->SetPixelShader(m_skyPixelShader);
}

void CubeShader::applyWater()
{
    m_device->SetVertexDeclaration(m_vertexDeclaration);
    m_device->SetVertexShader(m_vertexShader);
    m_device->SetPixelShader(m_waterPixelShader);
}

bool CubeShader::initialize()
{
    // The vertex declaration is the chunks' (cube/Vertex.h: a UBYTE4 position whose fourth byte names
    // the face, then a D3DCOLOR); the registers are those the shaders' constant tables give their
    // variables.
    D3DVERTEXELEMENT9 elements[] = {{0, 0, D3DDECLTYPE_UBYTE4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
                                    {0, 4, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
                                    D3DDECL_END()};
    if (m_device->CreateVertexDeclaration(elements, &m_vertexDeclaration) != D3D_OK)
        return false;
    if (m_device->CreateVertexShader(worldVertexShader, &m_vertexShader) != D3D_OK)
        return false;
    setHemMotion({0,0,0,0});
    setRainFilm({0,0,0,0});
    setLampGlass({0,0,0,0});
    setMoonBounce({0,0,0,0});
    setLampResponse({0,0,0,0});
    {
        // 2.2.16 (NovaShadows.inl): no shadow terms until the world pass sets them (VS c77-c83,
        // PS c10-c11).
        const float none[7][4] = {};
        m_device->SetVertexShaderConstantF(77, none[0], 7);
        m_device->SetPixelShaderConstantF(10, none[0], 2);
        // 2.2.17b (RopeSway.inl): no swaying rope bridge until the world pass sets them (VS c84-c102).
        const float still[19][4] = {};
        m_device->SetVertexShaderConstantF(84, still[0], 19);
        // 2.2.17 (GameControllerRender.cpp creatureRim): no creature rim (VS c103) until a creature sets it.
        m_device->SetVertexShaderConstantF(103, none[0], 1);
        // 2.2.20 (GameControllerRender.cpp roomFill): no room light (VS c104) until the world pass sets it.
        m_device->SetVertexShaderConstantF(104, none[0], 3); // room fill and inactive stone surface
    }
    // 2.2.11: the light arrays moved above plasma's widget registers (c0..c27), all sixteen used.
    m_pointLightPositions = 44;
    m_skyColor1 = 0;
    m_worldViewProjMatrix = 20;
    m_worldViewMatrix = 24;
    m_worldMatrix = 27;
    m_materialColor = 32;
    m_darknessColor = 37;
    m_lightDirection = 33;
    m_lightFrontColor = 34;
    m_lightBackColor = 35;
    m_ambientColor = 38;
    m_white = 39;
    m_fogScale = 30;
    m_fogGradientTranslation = 31;
    m_pointLightColors = 60;
    m_cameraPosition = 36;
    m_skyColor2 = 1;
    m_fogColor = 2;
    m_shininess = 4;
    m_alpha = 3;
    if (m_device->CreatePixelShader(worldPixelShader, &m_pixelShader) != D3D_OK)
        return false;
    if (m_device->CreatePixelShader(skyPixelShader, &m_skyPixelShader) != D3D_OK)
        return false;
    if (m_device->CreatePixelShader(cloudPixelShader, &m_cloudPixelShader) != D3D_OK)
        return false;
    if (m_device->CreatePixelShader(waterPixelShader, &m_waterPixelShader) != D3D_OK)
        return false;
    if (m_device->CreatePixelShader(unusedPixelShader, &m_unusedPixelShader) != D3D_OK)
        return false;
    return true;
}

void CubeShader::setAlpha(float alpha)
{
    float value[] = {alpha, 0, 0, 0};
    m_device->SetPixelShaderConstantF(m_alpha, value, 1);
}

void CubeShader::setCameraPosition(const Vector<3, float> &position)
{
    float value[] = {position[0], position[1], position[2], 0};
    m_device->SetVertexShaderConstantF(m_cameraPosition, value, 1);
}

void CubeShader::setHemMotion(const Vector<4,float> &motion)
{
    m_device->SetVertexShaderConstantF(43,&motion[0],1);
}

void CubeShader::setRainFilm(const Vector<4,float> &film)
{
    m_device->SetVertexShaderConstantF(42,&film[0],1);
}

void CubeShader::setLampGlass(const Vector<4,float> &glass)
{
    m_device->SetVertexShaderConstantF(41,&glass[0],1);
}

void CubeShader::setLampResponse(const Vector<4,float> &response)
{
    m_device->SetVertexShaderConstantF(76,&response[0],1);
}

void CubeShader::setMoonBounce(const Vector<4,float> &color)
{
    m_device->SetVertexShaderConstantF(40,&color[0],1);
}

void CubeShader::setDarknessColor(const Vector<4, float> &color)
{
    m_device->SetVertexShaderConstantF(m_darknessColor, &color[0], 1);
}

void CubeShader::setFogGradientTranslation(float distance)
// The sky gradient moves with the camera's tilt: 0 at 80 degrees, 1 at 50.
{
    float value[] = {(distance - 80.0f) / -30.0f, 0, 0, 0};
    m_device->SetVertexShaderConstantF(m_fogGradientTranslation, value, 1);
}

void CubeShader::setFogScale(float distance)
{
    if (distance > 0) {
        float value[] = {1.0f / distance, 0, 0, 0};
        m_device->SetVertexShaderConstantF(m_fogScale, value, 1);
    }
}

float CubeShader::fogReciprocal() const
{
    float value[4]{};
    return SUCCEEDED(m_device->GetVertexShaderConstantF(m_fogScale,value,1))?value[0]:-1.f;
}

void CubeShader::setLight(const Vector<4, float> &front, const Vector<4, float> &back,
                          const Vector<3, float> &direction, const Vector<4, float> &ambient)
{
    m_device->SetVertexShaderConstantF(m_lightFrontColor, &front[0], 1);
    m_device->SetVertexShaderConstantF(m_lightBackColor, &back[0], 1);
    m_device->SetVertexShaderConstantF(m_ambientColor, &ambient[0], 1);
    Vector<3, float> normalized = direction.normalized();
    float value[] = {normalized[0], normalized[1], normalized[2], 0};
    m_device->SetVertexShaderConstantF(m_lightDirection, value, 1);
}

void CubeShader::setMaterialColor(const Vector<4, float> &color)
{
    if(auto *capture=BodyVoxelPose::Capture::active)capture->material=color;
    m_device->SetVertexShaderConstantF(m_materialColor, &color[0], 1);
}

void CubeShader::setMatrices(const Matrix<float> &world, const Matrix<float> &view, const Matrix<float> &projection)
{
    if(auto *capture=BodyVoxelPose::Capture::active)capture->transform=world;
    // Patch 756 (the player: players found the game "unbelievably laggy"): every model, chunk and plant drawn
    // comes through here, some 13,000 times a frame in a town, and each Direct3D call costs more than
    // the arithmetic (the device is a multithreaded one). The three matrices sit in c20..c29 one after
    // another, so they go up in one call instead of three, and projection * view is kept while neither
    // changes (it is the same product, so the numbers are the same to the last bit).
    static const CubeShader *pvOwner = nullptr;
    static Matrix<float> pvView, pvProjection, pvProduct;
    if (pvOwner != this || std::memcmp(&view[0], &pvView[0], sizeof(float) * 16) ||
        std::memcmp(&projection[0], &pvProjection[0], sizeof(float) * 16)) {
        pvOwner = this;
        pvView = view;
        pvProjection = projection;
        pvProduct = projection * view;
    }
    Matrix<float> matrix = world;
    for (int column = 0; column < 4; ++column)
        for (int row = 0; row < 3; ++row)
            matrix[column + row * 4] = world[row + column * 4];
    Matrix<float> worldView = view * world;
    worldView.transpose();
    Matrix<float> full = pvProduct * world;
    full.transpose();
    if (m_worldViewMatrix == m_worldViewProjMatrix + 4 && m_worldMatrix == m_worldViewMatrix + 3) {
        float block[40];
        std::memcpy(block, &full[0], sizeof(float) * 16);
        std::memcpy(block + 16, &worldView[0], sizeof(float) * 12);
        std::memcpy(block + 28, &matrix[0], sizeof(float) * 12);
        m_device->SetVertexShaderConstantF(m_worldViewProjMatrix, block, 10);
    } else {
        m_device->SetVertexShaderConstantF(m_worldMatrix, &matrix[0], 3);
        m_device->SetVertexShaderConstantF(m_worldViewMatrix, &worldView[0], 3);
        m_device->SetVertexShaderConstantF(m_worldViewProjMatrix, &full[0], 4);
    }
    if (m_skyCut)
        applySkyCut(world[13], false);
}

// 2.2.12: the cut's height at an absolute row (linear between its samples, held at both ends).
static float skyCutHeight(const CubeShader::SkyCut &cut, float y)
{
    const float t = (y - float(cut.y0)) / float(CubeShader::SkyCut::Step);
    int i = int(std::floor(t));
    float f = t - float(i);
    if (i < 0) { i = 0; f = 0.f; }
    if (i > cut.count - 2) { i = cut.count - 2; f = 1.f; }
    const float h = cut.heights[i] + (cut.heights[i + 1] - cut.heights[i]) * f;
    return h > cut.floorZ ? h : cut.floorZ;
}

void CubeShader::setSkyCut(const SkyCut *cut)
{
    m_skyCut = cut && cut->heights && cut->count >= 2 ? cut : nullptr;
    m_skyCutRow = -0x7fffffff;
    if (m_skyCut)
        applySkyCut(m_skyCut->fixedY, false);
    m_device->SetRenderState(D3DRS_CLIPPLANEENABLE, m_skyCut ? D3DCLIPPLANE0 : 0);
}

void CubeShader::skyCutFixed()
{
    if (m_skyCut)
        applySkyCut(m_skyCut->fixedY, true);
}

// Keeps z <= h0 + s (y - row) over the 32-row band holding drawY: the plane n = (0, s, -1, d) in draw
// space, or n (P V)^-1 in clip space (D3D9 takes a programmable pipeline's user planes in clip space).
void CubeShader::applySkyCut(float drawY, bool fixedFunction)
{
    const SkyCut &cut = *m_skyCut;
    const float y = drawY - cut.originY;
    const int row = int(std::floor(y / float(SkyCut::Rows)));
    if (!fixedFunction && row == m_skyCutRow)
        return;
    m_skyCutRow = fixedFunction ? -0x7fffffff : row;
    const float start = float(row * SkyCut::Rows);
    const float h0 = skyCutHeight(cut, start), h1 = skyCutHeight(cut, start + float(SkyCut::Rows));
    const float slope = (h1 - h0) / float(SkyCut::Rows);
    const float n[4] = {0.f, slope, -1.f, h0 - slope * (start + cut.originY)};
    float plane[4];
    for (int j = 0; j < 4; ++j)
        plane[j] = fixedFunction ? n[j]
                                 : n[0] * cut.inverse[j * 4] + n[1] * cut.inverse[j * 4 + 1] +
                                       n[2] * cut.inverse[j * 4 + 2] + n[3] * cut.inverse[j * 4 + 3];
    m_device->SetClipPlane(0, plane);
}

void CubeShader::setPointLights(const Vector<4, float> *positions, const Vector<3, float> *colors)
{
    // Keep the original accumulation order. A zero radius ends the list,
    // so a small set following a full set never sees stale constants.
    Vector<4, float> active[PointLightSourceCount];
    ShaderColor values[PointLightSourceCount];
    int count=0;
    for(int i=0;i<PointLightSourceCount;++i) {
        if(!(positions[i][3]>0.f))continue;
        active[count]=positions[i];
        values[count++]=ShaderColor(colors[i][0], colors[i][1], colors[i][2], 0);
    }
    const bool terminated=count<PointLightSourceCount;
    if(terminated)active[count]={0.f,0.f,0.f,0.f};
    m_device->SetVertexShaderConstantF(m_pointLightPositions,&active[0][0],count+int(terminated));
    if(count)m_device->SetVertexShaderConstantF(m_pointLightColors,values[0],count);
}

void CubeShader::setShininess(float shininess)
{
    float value[] = {shininess, 0, 0, 0};
    m_device->SetPixelShaderConstantF(m_shininess, value, 1);
}

void CubeShader::setSky(const Vector<4, float> &skyGradientStartColor, const Vector<4, float> &skyGradientEndColor,
                        const Vector<4, float> &fog)
{
    m_device->SetPixelShaderConstantF(m_skyColor1, &skyGradientStartColor[0], 1);
    m_device->SetPixelShaderConstantF(m_skyColor2, &skyGradientEndColor[0], 1);
    m_device->SetPixelShaderConstantF(m_fogColor, &fog[0], 1);
}

void CubeShader::setWhite(float white)
{
    float value[] = {white, 0, 0, 0};
    m_device->SetVertexShaderConstantF(m_white, value, 1);
}
}
