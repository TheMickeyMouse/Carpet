#include "GlassRenderer.h"

#include "glp.h"
#include "GraphicsDevice.h"
#include "Fonts/Font.h"
#include "res/Shaders.h"

namespace Carpet {
    GlassRenderer::GlassRenderer(GraphicsDevice& gd)
        : canvasSize(gd.GetWindowSize()), render(gd.CreateNewRender<Vtx>()), padding(GetPadding()) {
        // stores gradient (X, Y), exp distance
        //        in        R  G   B
        distanceMap = Texture2D::New(nullptr, canvasSize, {
            .internalformat = TextureIFormat::RGB_16F, .type = TID::FLOAT,
        });

        background = Texture2D::New(nullptr, canvasSize);
        blurTexture[0] = Texture2D::New(nullptr, canvasSize);
        blurTexture[1] = Texture2D::New(nullptr, canvasSize);

        fboSDF = FrameBuffer::With(distanceMap);

        rboBackground = RenderBuffer::New(TextureIFormat::DEPTH, canvasSize);
        fboBackground[0] = FrameBuffer::New();
        fboBackground[0].Bind();
        fboBackground[0].Attach(rboBackground, AttachmentType::DEPTH);

        fboBackground[1] = FrameBuffer::With(blurTexture[1]);

        render->shader = Shader::New(Shaders::SDFCalcVert, Shaders::SDFCalcFrag);

        glassShader = Shader::NewFragment(Shaders::GlassFrag);
        glassShader.Bind();
        glassShader.SetUniformArgs({
            { "bgPlain",   background,         BACKGROUND },
            { "bgGlass",   blurTexture[0], BACKGROUND_GLASS_0 },
            { "distanceMap", distanceMap,      SDFMAP },
        });
        blurTexture[1].Activate(BACKGROUND_GLASS_1);
        GL::ActiveTexture(GL::TEXTURE0);

        gaussBlurShader = Shader::NewFragment(Shaders::GaussBlurFrag);
        gaussBlurShader.Bind();

        heightVis = Shader::NewFragment(Shaders::HeightDebugFrag);
    }

    float GlassRenderer::GetPadding() const {
        static constexpr float DISCARD_THRESHOLD = 0.03;
        // H = exp(-d / strength); we want to find when this is lower
        // than the discard threshold;

        // threshold = exp(-d / strength);
        // -strength * log(threshold) = d
        return -strength * std::log(DISCARD_THRESHOLD);
    }

    void GlassRenderer::SetSmoothing(float newStrength) {
        this->strength = newStrength;
        padding = GetPadding();
    }

    void GlassRenderer::DrawBox(const fRect2D& rect, float r) {
        auto b = mesh.NewBatch();

        const fRect2D inner = rect.Inset(r);
        const float R = r + padding;
        // ED     9A
        // FC --- 8B
        //  |     |
        // 30 --- 47
        // 21     56
        b.PushV(Vtx::Circ(inner.BottomLeft(),  {  0,  0 }, r)); // 0
        b.PushV(Vtx::Circ(inner.BottomLeft(),  {  0, -R }, r)); // 1
        b.PushV(Vtx::Circ(inner.BottomLeft(),  { -R, -R }, r)); // 2
        b.PushV(Vtx::Circ(inner.BottomLeft(),  { -R,  0 }, r)); // 3
        b.PushV(Vtx::Circ(inner.BottomRight(), {  0,  0 }, r)); // 4
        b.PushV(Vtx::Circ(inner.BottomRight(), {  0, -R }, r)); // 5
        b.PushV(Vtx::Circ(inner.BottomRight(), { +R, -R }, r)); // 6
        b.PushV(Vtx::Circ(inner.BottomRight(), { +R,  0 }, r)); // 7
        b.PushV(Vtx::Circ(inner.TopRight(),    {  0,  0 }, r)); // 8
        b.PushV(Vtx::Circ(inner.TopRight(),    {  0, +R }, r)); // 9
        b.PushV(Vtx::Circ(inner.TopRight(),    { +R, +R }, r)); // A
        b.PushV(Vtx::Circ(inner.TopRight(),    { +R,  0 }, r)); // B
        b.PushV(Vtx::Circ(inner.TopLeft(),     {  0,  0 }, r)); // C
        b.PushV(Vtx::Circ(inner.TopLeft(),     {  0, +R }, r)); // D
        b.PushV(Vtx::Circ(inner.TopLeft(),     { -R, +R }, r)); // E
        b.PushV(Vtx::Circ(inner.TopLeft(),     { -R,  0 }, r)); // F
        b.Quad( 0,  1,  2,  3); b.Quad( 0,  1,  5,  4);
        b.Quad( 4,  5,  6,  7); b.Quad( 4,  7, 11,  8);
        b.Quad( 8,  9, 10, 11); b.Quad( 8,  9, 13, 12);
        b.Quad(12, 13, 14, 15); b.Quad(12, 15,  3,  0);

        // centerpiece
        b.PushV(Vtx::Flat(inner.BottomLeft(),  -r)); // 16
        b.PushV(Vtx::Flat(inner.BottomRight(), -r));
        b.PushV(Vtx::Flat(inner.TopRight(),    -r));
        b.PushV(Vtx::Flat(inner.TopLeft(),     -r));
        b.Quad(16, 17, 18, 19);
    }

    void GlassRenderer::DrawCirc(const fv2& center, float r) {
        // by rendering an octogon, we waste very little area with low polygons
        // circle:   true area = π = 3.14159..., area waste = 1 - π/area

        // triangle: mesh area = 3√3 = 5.1962..., waste = 39.54%;
        // square:   mesh area = 4,               waste = 21.46%;
        // hexagon:  mesh area = 2√3 = 3.4641..., waste =  9.31%;
        // octagon:     area = 8√2-8 = 3.3137..., waste =  5.19%;
        auto b = mesh.NewBatch();
        const float R = r + padding, S = R * (ROOT_2 - 1.0f);
        b.PushV(Vtx::Circ(center, { -S, +R }, r));
        b.PushV(Vtx::Circ(center, { +S, +R }, r));
        b.PushV(Vtx::Circ(center, { +R, +S }, r));
        b.PushV(Vtx::Circ(center, { +R, -S }, r));
        b.PushV(Vtx::Circ(center, { +S, -R }, r));
        b.PushV(Vtx::Circ(center, { -S, -R }, r));
        b.PushV(Vtx::Circ(center, { -R, -S }, r));
        b.PushV(Vtx::Circ(center, { -R, +S }, r));
        b.TriFan(Span<const u32> {{ 0, 1, 2, 3, 4, 5, 6, 7 }});
    }

    void GlassRenderer::DrawRing(const fv2& center, float radius, float thickness) {
        auto b = mesh.NewBatch();
        static constexpr float U = (ROOT_2 - 1.0f);
        const float R = radius + thickness + padding, S = R * U;
        b.PushV(Vtx::Ring(center, { -S, +R }, radius, thickness));
        b.PushV(Vtx::Ring(center, { +S, +R }, radius, thickness));
        b.PushV(Vtx::Ring(center, { +R, +S }, radius, thickness));
        b.PushV(Vtx::Ring(center, { +R, -S }, radius, thickness));
        b.PushV(Vtx::Ring(center, { +S, -R }, radius, thickness));
        b.PushV(Vtx::Ring(center, { -S, -R }, radius, thickness));
        b.PushV(Vtx::Ring(center, { -R, -S }, radius, thickness));
        b.PushV(Vtx::Ring(center, { -R, +S }, radius, thickness));
        b.TriFan(Span<const u32> {{ 0, 1, 2, 3, 4, 5, 6, 7 }});
    }

    void GlassRenderer::DrawSemiCirc(const fv2& center, const fv2& direction, float r) {
        auto b = mesh.NewBatch();
        static constexpr float U = ROOT_2 - 1.0f;

        const fv2 d = direction * (r + padding);
        for (const fComplex z : { 1.0_i, U + 1.0_i, 1.0f + U * 1.0_i }) {
            const fv2 P = d.ComplexMul(z), Q = d.ComplexMul(z.Conj());
            b.PushV(Vtx::Circ(center, P, r));
            b.PushV(Vtx::Circ(center, Q, r));
        }
        b.TriFan(Span<const u32> {{ 0, 2, 4, 5, 3, 1 }});
    }

    void GlassRenderer::DrawSegment(const fv2& start, const fv2& end, float r) {
        const fv2 N = (end - start).Norm(), T = N.Perpend() * (r + padding);

        DrawSemiCirc(start, -N, r);
        DrawSemiCirc(end,    N, r);
        auto b = mesh.NewBatch();
        b.PushV(Vtx::Circ(start,  T, r));
        b.PushV(Vtx::Circ(end,    T, r));
        b.PushV(Vtx::Circ(end,   -T, r));
        b.PushV(Vtx::Circ(start, -T, r));
        b.Quad(0, 1, 2, 3);
    }

    void GlassRenderer::DrawText(const Font& font, Str text, const fv2& pos, float size, float r, bool useAlt) {
        const float pointScale = size / (float)font.FontSize();
        const float relativeFontSize = pointScale * 64.0f;
        const float w = font.CalcTextWidth(text) * relativeFontSize;

        const Texture2D& fontAtlas = font.GetTexture();
        auto batch = mesh.NewBatch();

        // from freetype
        const float R = 2 * (FontDevice::SPREAD) * relativeFontSize;
        const float thickness = r * 0.5f / R;

        // idk why but this makes the glass look better. help.
        // you might have to change this depending on the font.
        static constexpr float H_SCALE = 1.8f;

        fv2 pen = pos - fv2 { w / 2.0f, (float)font.GetMetric().descend * pointScale };
        for (const char c : text) {
            if (Chr::IsWhitespace(c)) {
                pen.x += font.GetGlyphRect(' ').advance.x * relativeFontSize;
                continue;
            }
            const Glyph& glyph = font.GetGlyphRect(c);
            const fv2 rsize  = glyph.rect.Size() * (fv2)fontAtlas.Size(); // real-scale size of the quad
            const fRect2D uv = glyph.rect;
            const fv2 start = (fv2)glyph.offset * relativeFontSize + pen,
                      dim   = rsize * relativeFontSize;

            batch.PushV(Vtx::TexSDF(start,                      uv.BottomLeft(),  R * H_SCALE, thickness, useAlt));
            batch.PushV(Vtx::TexSDF(start + fv2(dim.x, 0),      uv.BottomRight(), R * H_SCALE, thickness, useAlt));
            batch.PushV(Vtx::TexSDF(start + fv2(dim.x, -dim.y), uv.TopRight(),    R * H_SCALE, thickness, useAlt));
            batch.PushV(Vtx::TexSDF(start + fv2(0,     -dim.y), uv.TopLeft(),     R * H_SCALE, thickness, useAlt));
            batch.Quad(0, 1, 2, 3);
            batch.Reload();

            pen.x += (float)glyph.advance.x * relativeFontSize;
        }
    }

    void GlassRenderer::DrawTextureMap(const fRect2D& rect, float r) {
        auto b = mesh.NewBatch();
        b.PushV(Vtx::TexMap(rect.TopLeft(),     { 0, 0 }, r));
        b.PushV(Vtx::TexMap(rect.TopRight(),    { 1, 0 }, r));
        b.PushV(Vtx::TexMap(rect.BottomRight(), { 1, 1 }, r));
        b.PushV(Vtx::TexMap(rect.BottomLeft(),  { 0, 1 }, r));
        b.Quad(0, 1, 2, 3);
    }

    void GlassRenderer::BindFont(const Font& font, const Font& fontAlt) {
        render->shader.Bind();
        render->shader.SetUniformTex("fontSDF",  font.GetTexture(), FONT_SDF);
        render->shader.SetUniformTex("font2SDF", fontAlt.GetTexture(), FONT2_SDF);
    }

    void GlassRenderer::BindTextureMap(const Texture2D& heightMap, const Texture2D& normalMap) {
        render->shader.Bind();
        render->shader.SetUniformTex("heightMap", heightMap, HEIGHTMAP);
        render->shader.SetUniformTex("normalMap", normalMap, NORMALMAP);
    }

    void GlassRenderer::Render(const GraphicsDevice& gd) {
        GenerateBlur();
        GenerateMetaballs();

        glassShader.Bind();
        glassShader.SetUniformArgs({
            { "lightSource", lightDirection },
            { "screenSize",  (fv2)canvasSize },
            { "eta",         eta },
            { "glassHeight", height },
            { "bevelRadius", bevelRadius },
            { "smoothing",   strength },
            { "glassTint",   glassTint },
            { "abberation",  abberation },
            { "glassBr",     glassBrightness },
            { "glassSat",    glassSatAdd },
            { "glassGl",     glassGlint },
            { "dropShadowRadius", dropShadowRadius },
            { "dropShadowPow",    dropShadowPow },
            { "mainShadowDist",   mainShadowDist },
            { "mainShadowPow",    mainShadowPow }
        });
        Render::DrawScreenQuad(glassShader);
    }

    void GlassRenderer::BeginBackground() {
        mesh.Clear();

        fboBackground[0].Bind();
        fboBackground[0].Attach(background);
    }

    void GlassRenderer::EndBackground(const GraphicsDevice& gd) {
        // nothing here yet; still exists just in case we need to do something _after_ the background
    }

    void GlassRenderer::GenerateMetaballs() {
        // use additive rendering for heightmap; no need for alpha blending
        Render::UseBlendFunc(BlendFactor::ONE, BlendFactor::ONE);

        fboSDF.BindDrawDest();
        Render::SetClearColor({ 0, 0 });
        Render::Clear();

        render.Draw(Spans::Only(mesh), {
            .arguments = {
                { "screenSize", fv2 { 1920, 1080 } },
                { "strength",   strength },
                { "bevelRadius", bevelRadius }
            },
            .useDefaultArguments = false
        });

        Render::DisableBlend();
        FrameBuffer::UnbindDrawDest();

        Render::EnableBlend();
        Render::UseBlendFunc(BlendFactor::ONE, BlendFactor::INVERT_SRC_ALPHA);
        Render::EnableDepth();
    }

    void GlassRenderer::GenerateBlur() {
        Render::DisableDepth();

        // blurTimer.Start(gd.GetFrameTimeNow().count());
        {
            const float b5 = blurRadius / 5.0f, b25 = blurRadius / 25.0f;
            fboBackground[1].Bind();
            gaussBlurShader.Bind();
            gaussBlurShader.SetUniformInt("image", BACKGROUND);
            gaussBlurShader.SetUniformFv2("offsetDir", { b25, 0 });
            Render::DrawScreenQuad(gaussBlurShader);

            fboBackground[0].Bind();
            fboBackground[0].Attach(blurTexture[0]);
            gaussBlurShader.SetUniformInt("image", BACKGROUND_GLASS_1);
            gaussBlurShader.SetUniformFv2("offsetDir", { 0, b25 });
            Render::DrawScreenQuad(gaussBlurShader);

            fboBackground[1].Bind();
            gaussBlurShader.SetUniformInt("image", BACKGROUND_GLASS_0);
            gaussBlurShader.SetUniformFv2("offsetDir", { b5, 0 });
            Render::DrawScreenQuad(gaussBlurShader);

            fboBackground[0].Bind();
            gaussBlurShader.SetUniformInt("image", BACKGROUND_GLASS_1);
            gaussBlurShader.SetUniformFv2("offsetDir", { 0, b5 });
            Render::DrawScreenQuad(gaussBlurShader);
        }

        Render::EnableDepth();
    }

    void GlassRenderer::RenderOnlyBackground() {
        fboBackground[0].BlitToScreen({ 0, canvasSize }, { 0, canvasSize }, false);
    }

    void GlassRenderer::RenderOnlyBlurred() {
        GenerateBlur();
        fboBackground[0].BlitToScreen({ 0, canvasSize }, { 0, canvasSize }, false);
    }

    void GlassRenderer::RenderOnlyNormals() {
        GenerateMetaballs();
        heightVis.Bind();
        heightVis.SetUniformArgs({
            { "distanceMap",      SDFMAP },
            { "bevelRadius",      bevelRadius },
            { "smoothing",        strength },
            { "showActualHeight", false }
        });
        Render::DrawScreenQuad(heightVis);
    }

    void GlassRenderer::RenderOnlyHeights() {
        GenerateMetaballs();
        heightVis.Bind();
        heightVis.SetUniformArgs({
            { "distanceMap",      SDFMAP },
            { "bevelRadius",      bevelRadius },
            { "smoothing",        strength },
            { "showActualHeight", true }
        });
        Render::DrawScreenQuad(heightVis);
    }
} // Carpet