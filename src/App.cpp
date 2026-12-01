#include "Sys.h"
#include "App.h"

#include "glp.h"
#include "GUI/ImGuiExt.h"

namespace Carpet {
    App::App(const iv2& screenSize)
        : gdevice(GraphicsDevice::Initialize(screenSize, {
            .resizable = false,
            .decorated = false,
            // .initalFocused = false,
            .floating = false,
            .transparent = true, .focusOnShow = false
        })), canvas(gdevice), glassRenderer(gdevice), terrainRenderer(gdevice, 8, 10) {
#ifdef CARPET_SET_BACKGROUND_BY_DEFAULT
        Sys::PrepareBgWindow(gdevice);
#endif
        Instance = *this;

        canvas.SetViewport({ 0, { 1920, 1080 } });
        // canvas.FlipYDirection();

        glassRenderer.bevelRadius = 25;
        glassRenderer.height = 80.0f;
        glassRenderer.lightDirection = fv3 { 4, 7, 10 };

        heightMap = Texture2D::LoadPNG("../src/res/depth.png", {
            .format = TextureFormat::RGBA, .internalformat = TextureIFormat::R_8
        }, false);
        normalMap = Texture2D::LoadPNG("../src/res/normal.png", {
            .format = TextureFormat::RGBA, .internalformat = TextureIFormat::RGB_8
        }, false);

        font = Font::LoadFile("C:/Users/User/AppData/Local/Microsoft/Windows/Fonts/JetbrainsMono-Bold.ttf", 64);
        fontIt = Font::LoadFile("C:/Users/User/AppData/Local/Microsoft/Windows/Fonts/JetbrainsMono-BoldItalic.ttf", 32);
        glassRenderer.BindFont(font, fontIt);
        glassRenderer.BindTextureMap(heightMap, normalMap);
        canvas.SetFont(font);

        // uidoc.Compile(Text::ReadFile("../test2.txt").Assert(), Debug::Logger::GetInternalLog());
        // uidoc.ComputeLayouts();
    }

    bool App::Run() {
        gdevice.Begin();
        gdevice.PollEvents();
        Render::Clear();
        canvas.BeginFrame();

        // canvas.DrawText(debug, 64, { 960, 1000 });

#ifndef CARPET_SET_BACKGROUND_BY_DEFAULT
        if (gdevice.GetIO()['D'].OnPress()) {
            Sys::PrepareBgWindow(gdevice);
        }
#endif

        // DrawVisuals();
        DrawDemo();
        switch (shownStage) {
            case FINAL:           glassRenderer.Render(gdevice);        break;
            case BACKGROUND:      glassRenderer.RenderOnlyBackground(); break;
            case BACKGROUND_BLUR: glassRenderer.RenderOnlyBlurred();    break;
            case NORMALS:         glassRenderer.RenderOnlyNormals();    break;
            case HEIGHTS:         glassRenderer.RenderOnlyHeights();    break;
            default:;
        }

        showDebug ^= gdevice.GetIO()['H'].OnPress();
        if (showDebug) {
            ShowDebug();
        }

        totalFrameTimer.End(gdevice.GetGPUFrameTime().count());

        gdevice.End();
        return gdevice.WindowIsOpen();
    }

    void App::DrawDemo() {
        {
            glassRenderer.BeginBackground();
            Render::Clear();
            terrainRenderer.Render(gdevice);
            glassRenderer.EndBackground(gdevice);
        }

        // glassRenderer.DrawBox(fRect2D { { 730, 90 }, { 1190, 550 } } + posBottom, 30);
        // glassRenderer.DrawBox(fRect2D { { 1450, 120 }, { 1890, 1050 } } + posRight, 30);
        // glassRenderer.DrawSegment(posRight + fv2 { 1510, 60 }, posRight + fv2 { 1830, 60 }, 30);

        // metaball circ
        glassRenderer.DrawCirc({ 500, 750 }, 80.0f);
        glassRenderer.DrawCirc({ 590, 720 }, 50.0f);

        // metaball boxes
        glassRenderer.DrawBox({ { 1200, 640 }, { 1400, 800 } }, 20.0f);
        glassRenderer.DrawBox({ { 1260, 700 }, { 1460, 860 } }, 20.0f);

        // double link
        glassRenderer.DrawRing({ 860, 800 }, 80, 20);
        glassRenderer.DrawRing({ 940, 800 }, 80, 20);

        // center title
        glassRenderer.DrawText(font, "Carpet", { 960, 350 }, 240, 10.0f, false);
        glassRenderer.DrawSegment({  550, 395 }, {  952, 395 }, 10.0f);
        glassRenderer.DrawSegment({ 1035, 395 }, { 1370, 395 }, 10.0f);
        glassRenderer.DrawText(fontIt, "Liquid Glass Rendering", { 960, 280 }, 70, 3.0f, true);
        // glassRenderer.DrawText(font, "Welcome back!", posMid + fv2 { 960, 650 }, 64, 5.0f);

        // suzanne
        glassRenderer.DrawTextureMap(fRect2D { { 60, 280 }, { 460, 680 } }, 15);

        // triangle + ring thing
        glassRenderer.DrawSegment({ 1570, 400 }, { 1670, 573 }, 20.0f);
        glassRenderer.DrawSegment({ 1670, 573 }, { 1770, 400 }, 20.0f);
        glassRenderer.DrawSegment({ 1770, 400 }, { 1570, 400 }, 20.0f);
        glassRenderer.DrawRing({ 1670, 458 }, 70.0f, 20.0f);

        // glassRenderer.DrawSegment({ 1300, 200 }, { 1320, 150 }, 5.0f);
        // glassRenderer.DrawSegment({ 1320, 180 }, { 1370, 130 }, 5.0f);
        // glassRenderer.DrawSegment({ 1300, 200 }, { 1350, 180 }, 5.0f);
        // glassRenderer.DrawSegment({ 1320, 150 }, { 1350, 180 }, 5.0f);
    }

    void App::DrawVisuals() {
        if (animate) {
            anim = std::lerp(anim, gdevice.GetIO().GetMousePos().IsIn({ { 30, 30 }, { 1890, 1050 }}) ? 0.0f : 1.0f, 0.13f);
        } else anim = 0;

        const fv2 posBottom = anim * fv2 { 0, -600 },
                  posRight  = anim * fv2 { 700, 0 },
                  posMid    = anim * fv2 { 0, -160 };

        glassRenderer.BeginBackground();
        Render::Clear();
        terrainRenderer.Render(gdevice);

        canvas.Stroke(0x2c313c_rgb);
        {
            [[maybe_unused]] const auto shadow = canvas.BeginShadow(fv2 { 0, -3 }, 5, fColor { 0, 0.3f });
            canvas.DrawText("Apps", 64, fv2 { 1670, 1000 } + posRight);
        }

        {
            [[maybe_unused]] const auto shadow = canvas.BeginShadow(fv2 { 0, -3 }, 7, fColor { 0, 0.3f });
            canvas.DrawText("Welcome back!", 64, fv2 { 960, 700 } + posMid);
        }

        canvas.EndFrame();

        glassRenderer.EndBackground(gdevice);

        glassRenderer.DrawBox(fRect2D { { 730, 90 }, { 1190, 550 } } + posBottom, 30);
        glassRenderer.DrawBox(fRect2D { { 1450, 120 }, { 1890, 1050 } } + posRight, 30);
        glassRenderer.DrawSegment(posRight + fv2 { 1510, 60 }, posRight + fv2 { 1830, 60 }, 30);

        if (animate) {
            Debug::DateTime time = Debug::Timer::Now();
            time += std::chrono::hours(8); // utc offset
            titleText = Text::Format("{:%H:%m:%s}", time);
        }

        glassRenderer.DrawText(font, titleText, posMid + fv2 { 960, 700 }, 180, 10.0f, false);
        // glassRenderer.DrawText(font, "Welcome back!", posMid + fv2 { 960, 650 }, 64, 5.0f);
        glassRenderer.DrawTextureMap(fRect2D { { 200, 300 }, { 600, 700 } }, 15);

        fv2 mouse = gdevice.GetIO().GetMousePos();
        mouse *= fv2 { 1920, 1080 } / (fv2)gdevice.GetWindowSize();
        mouse.y = 1080 - mouse.y;
        bubblePos.LerpToward(mouse + fv2 { 6, -6 }, 0.2f); // offset to center at cursor
        bubble = std::lerp(bubble, gdevice.GetIO().LeftMouse().Pressed() ? 50.0f : 30.0f, 0.12f);

        // mimic an ellipse with 3 differently sized circles
        fv2 delta = gdevice.GetIO().GetMousePosDelta().FlipY();
        const auto [nd, speed] = !delta.IsZero() ? delta.NormAndLen() : Tuple { fv2(0), 0.0f };
        const float ecc = std::min(0.15f, 0.02f * speed);
        const float off = std::min(speed, bubble * 0.4f);
        glassRenderer.DrawCirc(bubblePos + nd * off, bubble * (0.6f + ecc));
        glassRenderer.DrawCirc(bubblePos - nd * off, bubble * (0.6f + ecc));
        glassRenderer.DrawCirc(bubblePos, bubble * (1 - ecc));

        glassRenderer.Render(gdevice);
    }

    void App::ShowDebug() {
        const auto& io = gdevice.GetIO();

        ImGui::Text("Average Frame Time: %fms", totalFrameTimer.AvgMs());
        // ImGui::Text("Background: %fms", terrainRenderer.renderTimer.AvgMs());
        // ImGui::Text("SDF:        %fms", glassRenderer.sdfTimer.AvgMs());
        // ImGui::Text("Blur:       %fms", glassRenderer.blurTimer.AvgMs());
        ImGui::NewLine();

        if (ImGui::Button("Kill [K]") || io['K'].OnPress()) return gdevice.Quit();

        if (ImGui::Button(animate ? "Pause Animations [P]" : "Unpase Animations [P]") || io['P'].OnPress()) {
            animate ^= true;
            terrainRenderer.pauseTime ^= true;
        }

        if (ImGui::Button("Take Screenshot [F2]") || io[IO::Key::F2].OnPress()) {
            savedScreenshotName = Text::Format("{:%M%d-%h%m%s}.png", Debug::DateTime::clock::now());
            GL::BindFramebuffer(GL::READ_FRAMEBUFFER, 0);
            Image::CaptureScreen(true).ExportPNG(savedScreenshotName.IntoCStr());
        }
        if (savedScreenshotName) {
            ImGui::SameLine();
            ImGui::Text("Saved to %*s", (int)savedScreenshotName.Length(), savedScreenshotName.Data());
        }

        showDebug ^= ImGui::Button("Hide Debug [H]");

        ImGui::Separator();

        ImGui::Text("Showing"); ImGui::SameLine();
        ImGui::SetNextItemWidth(100.0f);
        ImGui::Combo("Step", (int*)&shownStage,
            "Final\0Background\0BG Blurred\0Normals\0Heights\0", COUNT);
        ImGui::NewLine();

        float s = glassRenderer.GetSmoothingStrength();
        ImGui::EditScalar("Metaball Smoothing", s, 0.01, fRange { 1, 10 });
        if (s != glassRenderer.GetSmoothingStrength()) glassRenderer.SetSmoothing(s);

        ImGui::EditRotation2D("Light Direction", light);
        glassRenderer.lightDirection = fv3::FromSpheric(1.0, light, 60.0_deg)["xzy"];

        ImGui::EditColor("Glass Tint", glassRenderer.glassTint);
        ImGui::EditScalar("Glass Abberation", glassRenderer.abberation, 0.01, fRange { -1, 1 });
        ImGui::NewLine();

        ImGui::EditScalar("Eta (IOR)",    glassRenderer.eta,              0.01, fRange { 0, 1 });
        ImGui::EditScalar("Blur Radius",  glassRenderer.blurRadius, 0.5, fRange { 0, 25 });
        ImGui::EditScalar("Bevel Radius", glassRenderer.bevelRadius, 1, fRange { 0, 100 });
        ImGui::NewLine();

        ImGui::EditScalar("Glass Brightness", glassRenderer.glassBrightness, 0.02,   fRange { 0, 3 });
        ImGui::EditScalar("Glass Sat. Add",   glassRenderer.glassSatAdd,     0.005,  fRange { 0, 1 });
        ImGui::EditScalar("Glass Glint",      glassRenderer.glassGlint,      0.02,   fRange { 0, 3 });
        ImGui::NewLine();

        ImGui::EditScalar("Drop Radius", glassRenderer.dropShadowRadius, 0.2,  fRange { 0, 10 });
        ImGui::EditScalar("Drop Pow",    glassRenderer.dropShadowPow,    0.05, fRange { 0, 1 });
        ImGui::EditScalar("Main Dist",   glassRenderer.mainShadowDist,   0.4,  fRange { 0, 50 });
        ImGui::EditScalar("Main Pow",    glassRenderer.mainShadowPow,    0.05, fRange { 0, 1 });

        ImGui::Separator();

        ImGui::EditScalar("Fog Falloff", terrainRenderer.fogFalloff, 0.03, fRange { 0, 3 });
        ImGui::EditColor("Fog Blue", terrainRenderer.fogBlue);
        ImGui::EditColor("Fog Yellow", terrainRenderer.fogYellow);
        ImGui::EditVector("Light Source", terrainRenderer.lightSource, 0.05);
        ImGui::EditVector("Camera", terrainRenderer.cameraSource, 0.05);
        ImGui::EditScalar("Z Offset", terrainRenderer.zOffset, 0.001);
        ImGui::EditScalar("X Offset", terrainRenderer.xOffset, 0.001);
        ImGui::EditScalar("Y Offset", terrainRenderer.yOffset, 0.001);
        ImGui::EditScalar("Steepness", terrainRenderer.steepness, 0.001);
        ImGui::EditScalar("Slope Z",   terrainRenderer.slopeZ,    0.001);

        gdevice.DebugMenu();
    }
}
