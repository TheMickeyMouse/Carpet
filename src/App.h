#pragma once
#include "GraphicsDevice.h"
#include "GlassRenderer.h"
#include "TerrainRenderer.h"
#include "Elements/UIDoc.h"
#include "GUI/Canvas.h"

using namespace Quasi;

namespace Carpet {
    class App {
    public:
        inline static OptRef<App> Instance = nullptr;
    private:
        GraphicsDevice gdevice;
        Canvas canvas;
        GlassRenderer glassRenderer;
        TerrainRenderer terrainRenderer;
        Texture2D heightMap, normalMap;

        FrameTimer totalFrameTimer;

        // UIDoc uidoc;

        String titleText, savedScreenshotName;
        float anim = 1.0, bubble = 30.0f;
        fv2 bubblePos = {};
        Rotor2D light = 60.0_deg;
        Font font, fontIt;
        bool animate = true;
        bool showDebug = true;

        enum ShowStage : u32 { FINAL, BACKGROUND, BACKGROUND_BLUR, NORMALS, HEIGHTS, COUNT } shownStage = FINAL;
    public:
        App(const iv2& screenSize);
        bool Run();
        void DrawDemo();
        void DrawVisuals();

        void ShowDebug();
    };
}