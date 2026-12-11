#pragma once
#include <d3d9.h>
#include "plasma/Vector.h"
#include "plasma/Matrix.h"

namespace cube {

// D3D9 handles and constant registers, named by the embedded CTAB records.
class CubeShader {
public:
    explicit CubeShader(IDirect3DDevice9 *device);
    virtual ~CubeShader();
    void apply();
    void applyInterfaceModel();
    void applyCloud();
    void applySky();
    void applyWater();
    bool initialize();
    void setAlpha(float alpha);
    void setCameraPosition(const plasma::Vector<3, float> &position);
    void setHemMotion(const plasma::Vector<4,float> &motion);
    void setRainFilm(const plasma::Vector<4,float> &film);
    void setLampGlass(const plasma::Vector<4,float> &glass);
    void setMoonBounce(const plasma::Vector<4, float> &color);
    // 2.2.11 (LampGlow.h): point-light glow share and extra cap; zero is Alpha's light.
    void setLampResponse(const plasma::Vector<4, float> &response);
    void setDarknessColor(const plasma::Vector<4, float> &color);
    void setFogGradientTranslation(float distance);
    void setFogScale(float distance);
    float fogReciprocal() const;
    void setLight(const plasma::Vector<4, float> &front, const plasma::Vector<4, float> &back,
                  const plasma::Vector<3, float> &direction, const plasma::Vector<4, float> &ambient);
    void setMaterialColor(const plasma::Vector<4, float> &color);
    void setMatrices(const plasma::Matrix<float> &world, const plasma::Matrix<float> &view,
                     const plasma::Matrix<float> &projection);
    void setPointLights(const plasma::Vector<4, float> *positions, const plasma::Vector<3, float> *colors);
    void setShininess(float shininess);
    void setSky(const plasma::Vector<4, float> &skyGradientStartColor,
                const plasma::Vector<4, float> &skyGradientEndColor, const plasma::Vector<4, float> &fog);
    void setWhite(float white);
    // 2.2.12 (FloorSky.inl): a themed town floor under its own sky draws nothing above its sky line
    // (render only; the blocks and collision stay). While a cut is set, each setMatrices clips the draw
    // to the cut's chord over the 32 rows (one chunk's band) holding the model's origin, as a user clip
    // plane in clip space; skyCutFixed sets the camera row's chord in draw space for the fixed-function
    // passes (shadows, the shore film). setSkyCut(nullptr) turns it off; the cut must outlive its use.
    struct SkyCut {
        enum { Step = 8, Rows = 32 };
        const float *heights = nullptr;   // the cut's absolute z every Step rows from y0
        int y0 = 0, count = 0;
        float originY = 0.f;              // draw y = absolute y + originY
        float floorZ = -1e9f;             // the cut never falls below this (the eye's margin)
        float fixedY = 0.f;               // draw y of the row the fixed-function passes use
        float inverse[16] = {};           // (projection * view)^-1, plasma's column-major order
    };
    void setSkyCut(const SkyCut *cut);
    void skyCutFixed();
    // The device the shader draws with.
    IDirect3DDevice9 *getDevice() { return m_device; }

private:
    IDirect3DVertexShader9 *m_vertexShader;
    IDirect3DPixelShader9 *m_pixelShader;
    IDirect3DPixelShader9 *m_skyPixelShader;
    IDirect3DPixelShader9 *m_cloudPixelShader;
    IDirect3DPixelShader9 *m_waterPixelShader;
    IDirect3DPixelShader9 *m_unusedPixelShader;
    IDirect3DDevice9 *m_device; // borrowed
    IDirect3DVertexDeclaration9 *m_vertexDeclaration;
    unsigned m_worldMatrix;
    unsigned m_worldViewMatrix;
    unsigned m_worldViewProjMatrix;
    unsigned m_materialColor;
    unsigned m_darknessColor;
    unsigned m_lightDirection;
    unsigned m_lightFrontColor;
    unsigned m_lightBackColor;
    unsigned m_ambientColor;
    unsigned m_white;
    unsigned m_skyColor1;
    unsigned m_skyColor2;
    unsigned m_fogColor;
    unsigned m_shininess;
    unsigned m_alpha;
    unsigned m_fogScale;
    unsigned m_fogGradientTranslation;
    unsigned m_pointLightPositions;
    unsigned m_pointLightColors;
    unsigned m_cameraPosition;
    const SkyCut *m_skyCut = nullptr;
    int m_skyCutRow = -0x7fffffff;
    void applySkyCut(float drawY, bool fixedFunction);
};
// CPU source capacity; setPointLights uploads all sixteen entries (2.2.11; Alpha uploaded ten).
enum {
    PointLightSourceCount = 16
};

}
