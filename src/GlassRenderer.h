#pragma once
#include "Common.h"
#include "FrameTimer.h"
#include "Mesh.h"
#include "RenderObject.h"
#include "GLs/FrameBuffer.h"
#include "GLs/RenderBuffer.h"
#include "GLs/Texture.h"

namespace Quasi::Graphics {
    class Font;
}

namespace Carpet {
    class GlassRenderer {
        enum SDFType { RING, SDF, SDF2, MAP };
        // circle: UV;RS stores xy; r,   sdf = length(xy) - r

        // ring:   UV;RS stores xy; r+t, sdf = abs(length(xy) - r) - t
        // box:    UV;RS stores 0;  r,   sdf = r
        // sdf:    UV;RS stores xy; r+t, sdf = (max(0.5 - texture(SDF, xy), -t) - t) * r
        // map:    UV;RS stores xy; r,   sdf = texture(MAP, xy) * r
        struct Vtx {
            fv2 Position;
            fv2 UV;
            fv2 RS;
            u32 Prim = 0;
            QuasiDefineVertex$(Vtx, 2D, (Position, Position)(UV)(RS)(Prim));

            static Vtx Circ(fv2 center, fv2 uv, float r) {
                return { center + uv, uv, { 0.0f, r }, RING };
            }
            static Vtx Ring(fv2 center, fv2 uv, float radius, float thickness) {
                return { center + uv, uv, { radius, thickness }, RING };
            }
            static Vtx Flat(fv2 pos, float r) {
                return { pos, { 0, 0 }, { 0, -r }, RING };
            }
            static Vtx TexSDF(fv2 pos, fv2 uv, float r, float thickness, bool alt) {
                return { pos, uv, { r, thickness }, SDF + (u32)alt };
            }
            static Vtx TexMap(fv2 pos, fv2 uv, float r) {
                return { pos, uv, { r, 0 }, MAP };
            }
        };

        FrameBuffer fboSDF;
        Texture2D distanceMap;
        iv2 canvasSize;

        RenderObject<Vtx> render;
        Mesh<Vtx> mesh;
        Shader glassShader;
        Shader gaussBlurShader;

        Shader heightVis;

        float strength = 5.0f, padding;
    public:
        Texture2D background;
    private:
        FrameBuffer fboBackground[2];
        RenderBuffer rboBackground;
        Texture2D blurTexture[2];
    public:
        float eta = 0.667, height = 60.0f, bevelRadius = 20.0f;
        fv3 lightDirection = { 0.48f, 0.36f, 0.8f };
        fColor glassTint = { 1.0f, 1.0f, 1.0f, 0.0f };
        float abberation = 0.15f;

        float glassBrightness = 1, glassSatAdd = 0.05f, glassGlint = 0.25f;

        float dropShadowRadius = 3.0f, dropShadowPow = 0.1f;
        float mainShadowDist = 30.0f, mainShadowPow = 0.5f;
        float blurRadius = 25.0f;

        // FrameTimer blurTimer, sdfTimer;

        enum TEXTURE_SLOTS {
            BACKGROUND = 4, BACKGROUND_GLASS_0, BACKGROUND_GLASS_1, SDFMAP, FONT_SDF, FONT2_SDF, HEIGHTMAP, NORMALMAP
        };
    public:
        GlassRenderer(GraphicsDevice& gd);

        float GetPadding() const;
        void SetSmoothing(float newStrength);
        float GetSmoothingStrength() const { return strength; }

        void DrawBox(const fRect2D& rect, float r);
        void DrawCirc(const fv2& center, float r);
        void DrawRing(const fv2& center, float radius, float thickness);
        void DrawSemiCirc(const fv2& center, const fv2& direction, float r);
        void DrawSegment(const fv2& start, const fv2& end, float r);
        void DrawText(const Font& font, Str text, const fv2& pos, float size, float r, bool useAlt);
        void DrawTextureMap(const fRect2D& rect, float r);

        void BindFont(const Font& font, const Font& fontAlt);
        void BindTextureMap(const Texture2D& heightMap, const Texture2D& normalMap);

        void BeginBackground();
        void EndBackground(const GraphicsDevice& gd);

        void GenerateMetaballs();
        void GenerateBlur();

        void RenderOnlyBackground();
        void RenderOnlyBlurred();
        void RenderOnlyNormals();
        void RenderOnlyHeights();
        void Render(const GraphicsDevice& gd);
    };
} // Carpet