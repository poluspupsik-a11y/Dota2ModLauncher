// ui.cpp - every pixel of the window: backdrop, header, rail, toolbar, library grid,
// card, row, the mod window, the catalog store, the settings screen, toasts.
//
// House rules, taken from the desktop mod manager this one is modelled on:
//   * surfaces are glass - a translucent fill, a 1 px border, an inner top highlight;
//   * motion is 120-400 ms, ease-out on the way in, shorter on the way out;
//   * nothing jumps: hover lifts 4 px, the rail indicator travels, cards fade in with a
//     small stagger so a screen assembles itself instead of appearing.
#include "app.hpp"

#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cmath>

#include "i18n.hpp"
#include "theme.hpp"

using namespace ui;

namespace
{
constexpr float kHeaderHeight = 96.0f;
constexpr float kFooterHeight = 80.0f;
constexpr float kRailWidth = 236.0f;
constexpr float kToolbarHeight = 62.0f;
constexpr float kCardWidthMin = 214.0f;
constexpr float kCardGap = 16.0f;

float Saturate(float t)
{
    return std::clamp(t, 0.0f, 1.0f);
}

// A card's entrance: delayed by its place in the grid, so the eye is led left to right.
float Entrance(float time, int index)
{
    return EaseOut(Saturate((time - static_cast<float>(index % 24) * 0.012f) / kDurSlow));
}

static void DrawHeart(const ImVec2& centre, float size, ImU32 colour)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 left(centre.x, centre.y + size * 0.30f);
    const ImVec2 right(centre.x + size, centre.y + size * 0.30f);
    drawList->AddCircleFilled(ImVec2(centre.x - size * 0.26f, centre.y - size * 0.18f), size * 0.34f, colour, 16);
    drawList->AddCircleFilled(ImVec2(centre.x + size * 0.26f, centre.y - size * 0.18f), size * 0.34f, colour, 16);
    drawList->AddTriangleFilled(ImVec2(left.x - size * 0.62f, centre.y - size * 0.02f),
                                ImVec2(right.x + size * 0.62f, centre.y - size * 0.02f),
                                ImVec2(centre.x, centre.y + size), colour);
}

constexpr int kIconAdd = 0;
constexpr int kIconGrid = 1;
constexpr int kIconList = 2;
constexpr int kIconRescan = 3;
constexpr int kIconClose = 4;
constexpr int kIconTrash = 5;
constexpr int kIconExternal = 6;
constexpr int kIconRefresh = 7;
constexpr int kIconFolder = 8;
} // namespace

// ---- small widgets ---------------------------------------------------------------

void LauncherApp::DrawIconButton(const char* id, int icon, const ImVec2& position, const char* tooltip)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton(id, ImVec2(36.0f, 36.0f));
    const bool hovered = ImGui::IsItemHovered();
    if (tooltip != nullptr && *tooltip != '\0' && hovered)
        ImGui::SetTooltip("%s", tooltip);

    const ImVec2 centre(position.x + 18.0f, position.y + 18.0f);
    drawList->AddCircleFilled(centre, 18.0f, hovered ? kSurfaceHover : IM_COL32(255, 255, 255, 10), 32);
    const ImU32 colour = hovered ? Primary() : kTextMuted;

    switch (icon)
    {
    case kIconAdd:
        drawList->AddLine(ImVec2(centre.x - 6.0f, centre.y), ImVec2(centre.x + 6.0f, centre.y), colour, 1.6f);
        drawList->AddLine(ImVec2(centre.x, centre.y - 6.0f), ImVec2(centre.x, centre.y + 6.0f), colour, 1.6f);
        break;
    case kIconGrid:
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x)
                drawList->AddRectFilled(ImVec2(centre.x - 6.0f + x * 7.0f, centre.y - 6.0f + y * 7.0f),
                                        ImVec2(centre.x - 1.0f + x * 7.0f, centre.y - 1.0f + y * 7.0f), colour, 2.0f);
        break;
    case kIconList:
        for (int row = 0; row < 3; ++row)
        {
            const float y = centre.y - 5.0f + row * 5.0f;
            drawList->AddCircleFilled(ImVec2(centre.x - 6.0f, y), 1.6f, colour);
            drawList->AddLine(ImVec2(centre.x - 2.0f, y), ImVec2(centre.x + 6.0f, y), colour, 1.6f);
        }
        break;
    case kIconRescan:
    case kIconRefresh:
        drawList->PathArcTo(centre, 6.5f, 0.6f, 5.6f, 18);
        drawList->PathStroke(colour, ImDrawFlags_None, 1.6f);
        drawList->AddTriangleFilled(ImVec2(centre.x + 3.0f, centre.y - 8.5f), ImVec2(centre.x + 9.0f, centre.y - 6.0f),
                                    ImVec2(centre.x + 4.0f, centre.y - 1.0f), colour);
        break;
    case kIconFolder:
        drawList->AddRectFilled(ImVec2(centre.x - 7.0f, centre.y - 5.0f), ImVec2(centre.x + 7.0f, centre.y + 5.5f),
                                colour, 2.0f);
        drawList->AddRectFilled(ImVec2(centre.x - 7.0f, centre.y - 7.0f), ImVec2(centre.x - 1.0f, centre.y - 4.0f),
                                colour, 1.5f);
        break;
    case kIconTrash:
        drawList->AddRect(ImVec2(centre.x - 5.0f, centre.y - 4.0f), ImVec2(centre.x + 5.0f, centre.y + 7.0f), colour,
                          2.0f, 0, 1.4f);
        drawList->AddLine(ImVec2(centre.x - 7.0f, centre.y - 6.0f), ImVec2(centre.x + 7.0f, centre.y - 6.0f), colour,
                          1.4f);
        break;
    case kIconClose:
        drawList->AddLine(ImVec2(centre.x - 5.0f, centre.y - 5.0f), ImVec2(centre.x + 5.0f, centre.y + 5.0f), colour,
                          1.6f);
        drawList->AddLine(ImVec2(centre.x + 5.0f, centre.y - 5.0f), ImVec2(centre.x - 5.0f, centre.y + 5.0f), colour,
                          1.6f);
        break;
    case kIconExternal:
        drawList->AddRect(ImVec2(centre.x - 6.0f, centre.y - 3.0f), ImVec2(centre.x + 3.0f, centre.y + 6.0f), colour,
                          2.0f, 0, 1.4f);
        drawList->AddLine(ImVec2(centre.x, centre.y - 6.0f), ImVec2(centre.x + 6.0f, centre.y - 6.0f), colour, 1.4f);
        drawList->AddLine(ImVec2(centre.x + 6.0f, centre.y - 6.0f), ImVec2(centre.x + 6.0f, centre.y), colour, 1.4f);
        drawList->AddLine(ImVec2(centre.x + 6.0f, centre.y - 6.0f), ImVec2(centre.x - 1.0f, centre.y + 1.0f), colour,
                          1.4f);
        break;
    default:
        drawList->AddCircleFilled(centre, 4.0f, colour);
        break;
    }
}

void LauncherApp::DrawPill(const char* label, const ImVec2& position, const ImVec2& size, bool active, bool accent)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton(label, size);
    const bool hovered = ImGui::IsItemHovered();

    const ImU32 text = active ? kOnPrimary : (hovered ? kText : kTextMuted);
    const float rounding = size.y * 0.5f;
    const ImVec2 pillMax(position.x + size.x, position.y + size.y);
    if (active)
    {
        AddGlass(drawList, position, pillMax, rounding, Primary(), Primary(), 0.035f);
        drawList->AddRectFilled(ImVec2(position.x + 3.0f, position.y + 3.0f),
                                ImVec2(pillMax.x - 3.0f, position.y + size.y * 0.55f), Fade(IM_COL32_WHITE, 0.12f),
                                rounding, ImDrawFlags_RoundCornersTop);
    }
    else
        AddGlass(drawList, position, pillMax, rounding, hovered ? kGlassStrong : kGlass,
                 hovered ? Primary() : kGlassEdge, hovered ? 0.022f : 0.0f);
    if (accent && !active)
        drawList->AddCircleFilled(ImVec2(position.x + 12.0f, position.y + size.y * 0.5f), 3.0f, Primary());

    const ImVec2 textSize = ImGui::CalcTextSize(label);
    const float textX = position.x + (size.x - textSize.x) * 0.5f + (accent && !active ? 5.0f : 0.0f);
    drawList->AddText(ImVec2(textX, position.y + (size.y - textSize.y) * 0.5f), text, label);
}

// ---- backdrop --------------------------------------------------------------------

void LauncherApp::DrawPiece(ImVec2 centre, float size, float rotation, float alpha, ImU32 colour)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float cosine = std::cos(rotation);
    const float sine = std::sin(rotation);
    const ImVec2 corner[4] = {ImVec2(0.0f, -1.0f), ImVec2(1.0f, 0.0f), ImVec2(0.0f, 1.0f), ImVec2(-1.0f, 0.0f)};
    ImVec2 points[4];
    for (int index = 0; index < 4; ++index)
    {
        const float x = (corner[index].x * cosine - corner[index].y * sine) * size * 0.5f;
        const float y = (corner[index].x * sine + corner[index].y * cosine) * size * 0.5f;
        points[index] = ImVec2(centre.x + x, centre.y + y);
    }
    drawList->AddConvexPolyFilled(points, 4, Fade(colour, alpha));
    drawList->AddPolyline(points, 4, Fade(colour, alpha * 0.8f), ImDrawFlags_Closed, 1.2f);
}

// The brand mark: a cut crystal instead of a spinning square. It is drawn from
// facets, so it stays sharp at any DPI and picks up the chosen accent colour.
static void DrawBrandMark(ImDrawList* drawList, const ImVec2& centre, float size, ImU32 accent, float breathe)
{
    const ImVec2 top(centre.x, centre.y - size * 0.52f);
    const ImVec2 right(centre.x + size * 0.34f, centre.y - size * 0.02f);
    const ImVec2 bottom(centre.x, centre.y + size * 0.50f);
    const ImVec2 left(centre.x - size * 0.34f, centre.y - size * 0.02f);
    const ImVec2 heart(centre.x, centre.y - size * 0.02f);

    AddGlow(drawList, centre, size * 1.15f, accent, 10, 0.038f + breathe * 0.018f);

    // Four facets: lit top, saturated left, deep right, dark base.
    drawList->AddTriangleFilled(top, right, heart, Fade(Mix(accent, IM_COL32_WHITE, 0.55f), 0.96f));
    drawList->AddTriangleFilled(top, heart, left, Fade(accent, 0.94f));
    drawList->AddTriangleFilled(left, heart, bottom, Fade(Mix(accent, kDeep, 0.42f), 0.96f));
    drawList->AddTriangleFilled(heart, right, bottom, Fade(Mix(accent, kDeep, 0.18f), 0.96f));

    // A smaller cut inside the stone catches a brighter light.
    const ImVec2 innerTop(centre.x, centre.y - size * 0.27f);
    const ImVec2 innerRight(centre.x + size * 0.15f, centre.y - size * 0.02f);
    const ImVec2 innerBottom(centre.x, centre.y + size * 0.25f);
    const ImVec2 innerLeft(centre.x - size * 0.15f, centre.y - size * 0.02f);
    drawList->AddTriangleFilled(innerTop, innerRight, heart, Fade(IM_COL32_WHITE, 0.52f));
    drawList->AddTriangleFilled(innerTop, heart, innerLeft, Fade(IM_COL32_WHITE, 0.30f));
    drawList->AddTriangleFilled(innerLeft, heart, innerBottom, Fade(IM_COL32_WHITE, 0.10f));
    drawList->AddTriangleFilled(heart, innerRight, innerBottom, Fade(IM_COL32_WHITE, 0.20f));

    const ImVec2 outline[4] = {top, right, bottom, left};
    drawList->AddPolyline(outline, 4, Fade(IM_COL32_WHITE, 0.62f), ImDrawFlags_Closed, 1.3f);
    drawList->AddCircleFilled(centre, size * 0.045f, Fade(IM_COL32_WHITE, 0.92f), 12);

    // One small satellite sparkle, orbiting slowly around the stone.
    const float angle = breathe * 6.2831853f;
    const ImVec2 spark(centre.x + std::cos(angle) * size * 0.62f, centre.y + std::sin(angle) * size * 0.46f);
    AddGlow(drawList, spark, size * 0.16f, kNeonCyan, 5, 0.07f);
    drawList->AddCircleFilled(spark, 1.6f, Fade(IM_COL32_WHITE, 0.9f), 8);
}

void LauncherApp::DrawBackdropPieces()
{
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 size = io.DisplaySize;
    const ImVec2 mouse = io.MousePos;
    const ImVec2 centre(size.x * 0.5f, size.y * 0.5f);
    // The whole background leans towards the pointer: a quiet parallax, never a jolt.
    const ImVec2 parallax((mouse.x - centre.x) / size.x, (mouse.y - centre.y) / size.y);
    const float time = static_cast<float>(ImGui::GetTime());
    const float breathing = static_cast<float>(std::sin(time * 1.6)) * 0.5f + 0.5f;
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    // Auroras: three slow bands of light drifting behind the interface.
    for (int band = 0; band < 3; ++band)
    {
        const float phase = time * (0.09f + static_cast<float>(band) * 0.025f) + static_cast<float>(band) * 2.2f;
        const ImVec2 glowCentre(size.x * (0.22f + 0.56f * (0.5f + 0.5f * std::sin(phase))),
                                size.y * (0.14f + static_cast<float>(band) * 0.30f));
        const ImVec2 drift90(parallax.x * 90.0f, parallax.y * 90.0f);
        AddGlow(drawList, ImVec2(glowCentre.x + drift90.x, glowCentre.y + drift90.y), size.x * 0.36f,
                band == 1 ? kNeonCyan : Primary(), 11, 0.013f);
    }

    // A halo that follows the cursor — the one piece of the background that reacts to it.
    if (mouse.x >= 0.0f && mouse.y >= 0.0f)
    {
        AddGlow(drawList, mouse, 310.0f + breathing * 36.0f, Primary(), 14, 0.022f);
        AddGlow(drawList, mouse, 118.0f, kNeonCyan, 9, 0.014f);
    }

    // Four pale polygons, turning at different speeds: the shape the reference app uses
    // for its own mark, blown up so large that only the motion is read.
    const float reference = std::max(size.x, size.y);
    struct Blob
    {
        float x, y, scale, speed, phase, alpha;
    };
    const Blob blobs[] = {
        {0.12f, 0.18f, 0.42f, 0.06f, 0.0f, 0.055f},
        {0.92f, 0.12f, 0.34f, -0.045f, 1.3f, 0.045f},
        {0.78f, 0.92f, 0.46f, 0.035f, 2.4f, 0.05f},
        {0.05f, 0.88f, 0.30f, -0.03f, 0.7f, 0.035f},
    };
    for (int index = 0; index < 4; ++index)
    {
        const Blob& blob = blobs[index];
        const float driftAmount = 24.0f + static_cast<float>(index) * 12.0f;
        const ImVec2 drift(parallax.x * driftAmount, parallax.y * driftAmount);
        DrawPiece(ImVec2(size.x * blob.x + drift.x, size.y * blob.y + drift.y), reference * blob.scale,
                  time * blob.speed + blob.phase, blob.alpha * (0.7f + breathing * 0.3f),
                  index % 2 == 0 ? Primary() : kNeonCyan);
    }

    drawList->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(size.x, 320.0f), Fade(Primary(), 0.09f),
                                      Fade(kNeonCyan, 0.04f), 0, 0);
    AddGlow(drawList, ImVec2(size.x - 150.0f, size.y - 40.0f), 100.0f + breathing * 10.0f, kPlay, 9, 0.012f);
}

void LauncherApp::DrawBackdrop()
{
    const ImVec2 size = ImGui::GetIO().DisplaySize;
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float wave = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 0.4f);
    drawList->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), size, Mix(IM_COL32(27, 21, 46, 255), Primary(), 0.07f + wave * 0.03f), Mix(IM_COL32(20, 16, 35, 255), kNeonCyan, 0.035f),
                                      IM_COL32(13, 11, 25, 255), Mix(IM_COL32(23, 18, 39, 255), Primary(), 0.05f));
    DrawBackdropPieces();
}

// ---- header ----------------------------------------------------------------------

// Russian counts need three forms; English and Chinese need one, so the same helper serves all.
static const char* ModsWord(int count)
{
    if (Language() != Lang::Ru)
        return Tr("mods");
    const int hundred = count % 100;
    if (hundred > 10 && hundred < 20)
        return "модов";
    switch (hundred % 10)
    {
    case 1:
        return "мод";
    case 2:
    case 3:
    case 4:
        return "мода";
    default:
        return "модов";
    }
}

void LauncherApp::DrawHeader()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float height = kHeaderHeight;

    drawList->AddRectFilledMultiColor(ImVec2(0.0f, 0.0f), ImVec2(io.DisplaySize.x, height), Mix(IM_COL32(30, 24, 48, 240), Primary(), 0.10f),
                                      Mix(IM_COL32(24, 19, 39, 232), kNeonCyan, 0.05f), IM_COL32(20, 16, 34, 200),
                                      IM_COL32(24, 19, 39, 226));
    drawList->AddRectFilled(ImVec2(0.0f, height - 1.0f), ImVec2(io.DisplaySize.x, height), kBorder);
    drawList->AddRectFilledMultiColor(ImVec2(0.0f, height), ImVec2(io.DisplaySize.x, height + 1.0f),
                                      Fade(Primary(), 0.32f), IM_COL32(140, 200, 255, 40), IM_COL32(140, 200, 255, 40),
                                      Fade(Primary(), 0.32f));

    // The mark: the same rhombus as the backdrop, small and turning slowly.
    const ImVec2 markCentre(50.0f, height * 0.5f);
    const float time = static_cast<float>(ImGui::GetTime());
    const float breathe = 0.5f + 0.5f * std::sin(time * 1.8f);
    DrawBrandMark(drawList, markCentre, 44.0f, Primary(), breathe);

    const float titleAlpha = EaseOut(openAnim_);
    ImGui::PushFont(io.Fonts->Fonts[4]);
    DrawSpacedText(drawList, ImVec2(84.0f, 20.0f), "Dota 2 Mod Launcher", Fade(kText, titleAlpha), 1.1f);
    ImGui::PopFont();

    const std::string status = dotaFolder_.empty() ? std::string(Tr("Dota 2 not found"))
                                                   : (gameRunning_ ? std::string(Tr("Dota 2 is running"))
                                                                    : std::string(Tr("Dota 2 is closed")));
    const std::string summary = Format("%d %s   -   %d %s   -   %s", static_cast<int>(mods_.size()),
                                       ModsWord(static_cast<int>(mods_.size())), static_cast<int>(installed_.size()),
                                       Tr("installed"), status.c_str());
    drawList->AddText(ImVec2(85.0f, 58.0f), Fade(kTextFaint, titleAlpha), summary.c_str());

    // Page switch: Library / Store / Settings.
    struct Tab
    {
        const char* label;
        Page page;
    };
    const Tab tabs[] = {
        {Tr("Library"), Page::Library},
        {Tr("Store"), Page::Store},
        {Tr("Settings"), Page::Settings},
    };

    const float tabWidth = 128.0f;
    float tabX = io.DisplaySize.x - 3.0f * (tabWidth + 8.0f) - 26.0f;
    const float tabY = height * 0.5f - 19.0f;
    for (int index = 0; index < 3; ++index)
    {
        const Tab& tab = tabs[index];
        const bool active = page_ == tab.page;
        ImGui::PushID(index + 500);
        ImGui::SetCursorScreenPos(ImVec2(tabX, tabY));
        ImGui::InvisibleButton("##tab", ImVec2(tabWidth, 38.0f));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked())
            SetPage(tab.page);
        ImGui::PopID();

        const ImVec2 min(tabX, tabY);
        const ImVec2 max(tabX + tabWidth, tabY + 38.0f);
        const ImU32 text = active ? kOnPrimary : (hovered ? kText : kTextMuted);
        if (active)
        {
            AddGlass(drawList, min, max, 19.0f, Primary(), Primary(), 0.05f);
            drawList->AddRectFilled(ImVec2(min.x + 3.0f, min.y + 3.0f), ImVec2(max.x - 3.0f, min.y + 21.0f),
                                    Fade(IM_COL32_WHITE, 0.11f), 16.0f, ImDrawFlags_RoundCornersTop);
        }
        else
            AddGlass(drawList, min, max, 19.0f, hovered ? kGlassStrong : IM_COL32(255, 255, 255, 14),
                     hovered ? Primary() : kGlassEdge, hovered ? 0.022f : 0.0f);

        const ImVec2 label = ImGui::CalcTextSize(tab.label);
        drawList->AddCircleFilled(ImVec2(min.x + 20.0f, min.y + 19.0f), 3.5f,
                                  active ? kOnPrimary : (hovered ? Primary() : kTextFaint));
        drawList->AddText(ImVec2(min.x + (tabWidth + 14.0f - label.x) * 0.5f, min.y + 19.0f - label.y * 0.5f), text,
                          tab.label);

        tabX += tabWidth + 8.0f;
    }
}

// ---- rail ------------------------------------------------------------------------

void LauncherApp::DrawRail()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float top = kHeaderHeight;
    const float height = io.DisplaySize.y - top - kFooterHeight;
    const float width = kRailWidth;
    const float pad = 14.0f;
    const float rowWidth = width - pad * 2.0f - 6.0f;
    const float rowHeight = 46.0f;

    drawList->AddRectFilledMultiColor(ImVec2(0.0f, top), ImVec2(width, top + height), IM_COL32(18, 13, 30, 200),
                                      IM_COL32(18, 13, 30, 200), IM_COL32(14, 10, 24, 190),
                                      IM_COL32(14, 10, 24, 190));
    drawList->AddLine(ImVec2(width, top), ImVec2(width, top + height), kBorder);

    // Rows are buttons drawn by hand, so the whole rail scrolls when the window is short.
    ImGui::SetCursorScreenPos(ImVec2(0.0f, top));
    ImGui::BeginChild("##rail", ImVec2(width, height - 96.0f), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar);

    float y = ImGui::GetCursorScreenPos().y + 10.0f;
    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(drawList, ImVec2(pad + 4.0f, y), Tr("LIBRARY"), Mix(kText, Primary(), 0.22f), 2.0f);
    const float sectionHeight = ImGui::GetFontSize();
    ImGui::PopFont();
    drawList->AddRectFilled(ImVec2(pad + 4.0f, y + sectionHeight + 5.0f),
                            ImVec2(pad + 48.0f, y + sectionHeight + 6.0f), Fade(Primary(), 0.7f), 1.0f);
    y += sectionHeight + 16.0f;

    struct Row
    {
        const char* label;
        std::string id;
        int count;
        bool active;
        bool toggle;
        ImU32 dot;
    };

    int installedCount = 0;
    int favoriteCount = 0;
    for (std::size_t index = 0; index < mods_.size(); ++index)
    {
        if (IsInstalled(mods_[index]))
            ++installedCount;
    }
    for (const ModEntry& mod : mods_)
        if (favorites_.count(mod.fileName) != 0)
            ++favoriteCount;

    std::vector<Row> rows;
    rows.push_back({Tr("All mods"), "all", static_cast<int>(mods_.size()),
                    categoryFilter_ == 0 && !installedOnly_ && !favoritesOnly_, false, Primary()});
    rows.push_back({Tr("Installed"), "installed", installedCount, installedOnly_, true, kSuccess});
    rows.push_back({Tr("Favourites"), "favorites", favoriteCount, favoritesOnly_, true, IM_COL32(255, 150, 190, 255)});

    for (std::size_t index = 0; index < rows.size(); ++index)
    {
        const Row& row = rows[index];
        ImGui::SetCursorScreenPos(ImVec2(0.0f, y));
        ImGui::PushID(static_cast<int>(index));
        ImGui::InvisibleButton("##row", ImVec2(width, rowHeight));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked())
        {
            if (row.id == "all")
            {
                categoryFilter_ = 0;
                installedOnly_ = false;
                favoritesOnly_ = false;
            }
            else if (row.id == "installed")
            {
                installedOnly_ = !installedOnly_;
                settings_.installedOnly = installedOnly_;
            }
            else
                favoritesOnly_ = !favoritesOnly_;
            SetPage(Page::Library);
        }
        ImGui::PopID();

        const ImVec2 min(pad, y);
        const ImVec2 max(pad + rowWidth, y + rowHeight);
        if (row.active)
            AddGlass(drawList, min, max, rowHeight * 0.5f, Fade(row.dot, 0.22f), row.dot, hovered ? 0.035f : 0.014f);
        else if (hovered)
            AddGlass(drawList, min, max, rowHeight * 0.5f, IM_COL32(255, 255, 255, 16), Primary(), 0.02f);
        AddGlow(drawList, ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 11.0f, row.dot, 5, 0.06f);
        drawList->AddCircleFilled(ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 5.0f, row.dot);

        ImGui::PushFont(io.Fonts->Fonts[2]);
        const float labelHeight = ImGui::GetFontSize();
        drawList->AddText(ImVec2(min.x + 32.0f, y + (rowHeight - labelHeight) * 0.5f),
                          row.active ? kText : kTextMuted, row.label);
        ImGui::PopFont();

        const std::string count = std::to_string(row.count);
        ImGui::PushFont(io.Fonts->Fonts[1]);
        const ImVec2 countSize = ImGui::CalcTextSize(count.c_str());
        ImGui::PopFont();
        const ImVec2 countMin(max.x - countSize.x - 24.0f, y + (rowHeight - 24.0f) * 0.5f);
        const ImVec2 countMax(max.x, countMin.y + 24.0f);
        AddGlass(drawList, countMin, countMax, 12.0f, Fade(row.dot, 0.10f), Fade(row.dot, 0.38f), 0.0f);
        ImGui::PushFont(io.Fonts->Fonts[1]);
        drawList->AddText(ImVec2(countMin.x + 12.0f, countMin.y + (24.0f - countSize.y) * 0.5f),
                          Fade(row.dot, 0.95f), count.c_str());
        ImGui::PopFont();

        if (row.active)
        {
            // One indicator that travels between rows instead of five that blink.
            if (!railIndicatorReady_)
            {
                railIndicatorY_ = y;
                railIndicatorReady_ = true;
            }
            else
            {
                railIndicatorY_ = Approach(railIndicatorY_, y, io.DeltaTime, settings_.animations ? kDurBase : 0.0f);
            }
            AddGlow(drawList, ImVec2(2.0f, railIndicatorY_ + rowHeight * 0.5f), 16.0f, row.dot, 5, 0.05f);
            drawList->AddRectFilled(ImVec2(0.0f, railIndicatorY_ + 9.0f),
                                    ImVec2(3.0f, railIndicatorY_ + rowHeight - 9.0f), row.dot, 2.0f);
        }

        y += rowHeight + 2.0f;
    }

    y += 18.0f;
    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(drawList, ImVec2(pad + 4.0f, y), Tr("CATEGORIES"), Mix(kText, Primary(), 0.22f), 2.0f);
    const float categorySectionHeight = ImGui::GetFontSize();
    ImGui::PopFont();
    drawList->AddRectFilled(ImVec2(pad + 4.0f, y + categorySectionHeight + 5.0f),
                            ImVec2(pad + 48.0f, y + categorySectionHeight + 6.0f), Fade(Primary(), 0.7f), 1.0f);
    y += categorySectionHeight + 16.0f;

    for (std::size_t index = 0; index < kCategoryCount; ++index)
    {
        const CategoryDef& def = kCategories[index];
        if (def.id == std::string("other"))
            continue;
        const auto counter = categoryCounts_.find(def.id);
        if (counter == categoryCounts_.end() || counter->second <= 0)
            continue;

        ImGui::SetCursorScreenPos(ImVec2(0.0f, y));
        ImGui::PushID(static_cast<int>(index) + 100);
        ImGui::InvisibleButton("##cat", ImVec2(width, rowHeight));
        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked())
        {
            categoryFilter_ = categoryFilter_ == static_cast<int>(index) + 1 ? 0 : static_cast<int>(index) + 1;
            SetPage(Page::Library);
        }
        ImGui::PopID();

        const bool active = categoryFilter_ == static_cast<int>(index) + 1;
        const ImVec2 min(pad, y);
        const ImVec2 max(pad + rowWidth, y + rowHeight);
        if (active)
            AddGlass(drawList, min, max, rowHeight * 0.5f, Fade(def.accent, 0.23f), def.accent, hovered ? 0.035f : 0.014f);
        else if (hovered)
            AddGlass(drawList, min, max, rowHeight * 0.5f, IM_COL32(255, 255, 255, 16), def.accent, 0.02f);
        AddGlow(drawList, ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 11.0f, def.accent, 5, 0.06f);
        drawList->AddCircleFilled(ImVec2(min.x + 16.0f, y + rowHeight * 0.5f), 5.0f, def.accent);

        ImGui::PushFont(io.Fonts->Fonts[1]);
        const float labelHeight = ImGui::GetFontSize();
        drawList->AddText(ImVec2(min.x + 32.0f, y + (rowHeight - labelHeight) * 0.5f),
                          active ? kText : kTextMuted, LabelFor(def.id));
        const std::string count = std::to_string(counter->second);
        const ImVec2 countSize = ImGui::CalcTextSize(count.c_str());
        ImGui::PopFont();
        const ImVec2 countMin(max.x - countSize.x - 24.0f, y + (rowHeight - 24.0f) * 0.5f);
        const ImVec2 countMax(max.x, countMin.y + 24.0f);
        AddGlass(drawList, countMin, countMax, 12.0f, Fade(def.accent, 0.10f), Fade(def.accent, 0.38f), 0.0f);
        ImGui::PushFont(io.Fonts->Fonts[1]);
        drawList->AddText(ImVec2(countMin.x + 12.0f, countMin.y + (24.0f - countSize.y) * 0.5f),
                          Fade(def.accent, 0.95f), count.c_str());
        ImGui::PopFont();

        if (active)
        {
            if (!railIndicatorReady_)
            {
                railIndicatorY_ = y;
                railIndicatorReady_ = true;
            }
            else
            {
                railIndicatorY_ = Approach(railIndicatorY_, y, io.DeltaTime, settings_.animations ? kDurBase : 0.0f);
            }
            AddGlow(drawList, ImVec2(2.0f, railIndicatorY_ + rowHeight * 0.5f), 16.0f, def.accent, 5, 0.05f);
            drawList->AddRectFilled(ImVec2(0.0f, railIndicatorY_ + 9.0f),
                                    ImVec2(3.0f, railIndicatorY_ + rowHeight - 9.0f), def.accent, 2.0f);
        }

        y += rowHeight + 2.0f;
    }

    ImGui::EndChild();

    // The mods folder at the foot of the rail, the way every mod manager shows the
    // folder it installs into so the user can see the target. Dota mounts the
    // language layer, not game\dota, so that is the path worth showing.
    const float cardHeight = 78.0f;
    const ImVec2 min(pad, io.DisplaySize.y - kFooterHeight - cardHeight - 12.0f);
    const ImVec2 max(width - pad, min.y + cardHeight);
    ImGui::SetCursorScreenPos(min);
    ImGui::InvisibleButton("##openfolder", ImVec2(max.x - min.x, cardHeight));
    const bool cardHovered = ImGui::IsItemHovered();
    AddGlass(drawList, min, max, 12.0f, cardHovered ? kGlassStrong : kGlass, cardHovered ? Primary() : kGlassEdge,
             cardHovered ? 0.03f : 0.0f);
    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(drawList, ImVec2(min.x + 14.0f, min.y + 11.0f), Tr("MODS FOLDER"),
                   Mix(kTextFaint, Primary(), 0.25f), 1.6f);
    ImGui::PopFont();

    std::string folder = modFolder_.empty() ? std::string(Tr("not found")) : ToUtf8(modFolder_);
    if (folder.size() > 24)
        folder = "..." + folder.substr(folder.size() - 21);
    ImGui::PushFont(io.Fonts->Fonts[1]);
    drawList->AddText(ImVec2(min.x + 14.0f, min.y + 30.0f), modFolder_.empty() ? kWarning : kTextMuted,
                      folder.c_str());
    ImGui::PopFont();

    const std::string slot = FreePakSlot();
    const std::string slotText = slot.empty() ? std::string("-") : slot;
    ImGui::PushFont(io.Fonts->Fonts[1]);
    drawList->AddText(ImVec2(min.x + 14.0f, min.y + 51.0f), kTextFaint,
                      Format("%s: %s", Tr("next slot"), slotText.c_str()).c_str());
    ImGui::PopFont();

    drawList->AddLine(ImVec2(max.x - 24.0f, min.y + cardHeight * 0.5f - 3.0f),
                      ImVec2(max.x - 20.0f, min.y + cardHeight * 0.5f + 1.0f), kTextFaint, 1.5f);
    drawList->AddLine(ImVec2(max.x - 20.0f, min.y + cardHeight * 0.5f + 1.0f),
                      ImVec2(max.x - 16.0f, min.y + cardHeight * 0.5f - 3.0f), kTextFaint, 1.5f);

    if (cardHovered)
        ImGui::SetTooltip("%s", Tr("Open mods folder"));
    if (ImGui::IsItemClicked())
        OpenFolder(modFolder_);
}
// ---- toolbar ---------------------------------------------------------------------

void LauncherApp::DrawToolbar()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float left = kRailWidth;
    const float right = io.DisplaySize.x;
    const float top = kHeaderHeight;
    drawList->AddLine(ImVec2(left, top + kToolbarHeight), ImVec2(right, top + kToolbarHeight), kBorder);

    // The search field is one pill with a drawn magnifier, so it lines up with the
    // filter chips beside it.
    const ImVec2 fieldPos(left + 22.0f, top + 14.0f);
    const float fieldWidth = std::min(340.0f, (right - left) * 0.30f);
    const float fieldHeight = 34.0f;
    AddGlass(drawList, fieldPos, ImVec2(fieldPos.x + fieldWidth, fieldPos.y + fieldHeight), fieldHeight * 0.5f,
             kGlass, Primary(), 0.012f);
    drawList->AddCircle(ImVec2(fieldPos.x + 16.0f, fieldPos.y + 16.0f), 5.0f, kTextFaint, 16, 1.5f);
    drawList->AddLine(ImVec2(fieldPos.x + 20.0f, fieldPos.y + 20.0f), ImVec2(fieldPos.x + 25.0f, fieldPos.y + 25.0f),
                      kTextFaint, 1.5f);

    ImGui::SetCursorScreenPos(ImVec2(fieldPos.x + 32.0f, fieldPos.y + 7.0f));
    ImGui::SetNextItemWidth(fieldWidth - 48.0f);
    if (focusSearch_)
    {
        ImGui::SetKeyboardFocusHere();
        focusSearch_ = false;
    }
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_NavHighlight, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 4.0f));
    if (ImGui::InputTextWithHint("##search", Tr("Search mods (Ctrl+F)"), search_, sizeof(search_)))
        railIndicatorReady_ = false;
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);

    // Filter chips.
    float chipX = fieldPos.x + fieldWidth + 14.0f;
    const float chipY = fieldPos.y;
    const char* chips[] = {Tr("All mods"), Tr("Installed"), Tr("Favourites")};
    const bool states[] = {!installedOnly_ && !favoritesOnly_, installedOnly_, favoritesOnly_};
    for (int index = 0; index < 3; ++index)
    {
        const ImVec2 labelSize = ImGui::CalcTextSize(chips[index]);
        const float chipWidth = labelSize.x + 26.0f;
        if (chipX + chipWidth < right - 380.0f)
        {
            ImGui::PushID(index + 300);
            DrawPill(chips[index], ImVec2(chipX, chipY), ImVec2(chipWidth, fieldHeight), states[index], false);
            if (ImGui::IsItemClicked())
            {
                installedOnly_ = index == 1 ? !installedOnly_ : false;
                favoritesOnly_ = index == 2 ? !favoritesOnly_ : false;
                settings_.installedOnly = installedOnly_;
                railIndicatorReady_ = false;
            }
            ImGui::PopID();
        }
        chipX += chipWidth + 8.0f;
    }

    // Sort, grid/list, add, rescan: right to left.
    const float rowY = top + 14.0f;
    DrawIconButton("##add", kIconAdd, ImVec2(right - 26.0f - 36.0f, rowY), Tr("Add files"));
    if (ImGui::IsItemClicked())
        ImportFromFile();
    DrawIconButton("##rescan", kIconRescan, ImVec2(right - 26.0f - 36.0f * 2.0f - 16.0f, rowY), Tr("Rescan mods"));
    if (ImGui::IsItemClicked())
        ReloadEverything();

    const float viewX = right - 26.0f - 36.0f * 2.0f - 16.0f - 182.0f;
    DrawPill(Tr("Grid"), ImVec2(viewX, rowY), ImVec2(86.0f, 36.0f), gridView_, false);
    if (ImGui::IsItemClicked())
    {
        gridView_ = true;
        settings_.gridView = true;
    }
    DrawPill(Tr("List"), ImVec2(viewX + 92.0f, rowY), ImVec2(86.0f, 36.0f), !gridView_, false);
    if (ImGui::IsItemClicked())
    {
        gridView_ = false;
        settings_.gridView = false;
    }

    // The sort control: a combo kept on the dark pill so it never looks like a form field.
    ImGui::SetCursorScreenPos(ImVec2(viewX - 200.0f, rowY + 2.0f));
    ImGui::SetNextItemWidth(188.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 1.0f, 1.0f, 0.05f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(1.0f, 1.0f, 1.0f, 0.09f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(1.0f, 1.0f, 1.0f, 0.11f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 17.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f, 7.0f));
    const char* sorts[] = {Tr("Name A-Z"), Tr("Newest first"), Tr("Largest first"), Tr("Most installed")};
    if (ImGui::BeginCombo("##sort", sorts[std::clamp(sortMode_, 0, 3)]))
    {
        for (int index = 0; index < 4; ++index)
        {
            if (ImGui::Selectable(sorts[index], sortMode_ == index))
            {
                sortMode_ = index;
                settings_.sortMode = index;
            }
        }
        ImGui::EndCombo();
    }
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
}

// ---- library ---------------------------------------------------------------------

std::vector<std::size_t> LauncherApp::VisibleMods() const
{
    const std::string needle = Lowercase(search_);
    std::vector<std::size_t> visible;
    for (std::size_t index = 0; index < mods_.size(); ++index)
    {
        const ModEntry& mod = mods_[index];
        if (installedOnly_ && !IsInstalled(mod))
            continue;
        if (favoritesOnly_ && !IsFavorite(index))
            continue;
        if (categoryFilter_ > 0 && static_cast<std::size_t>(categoryFilter_ - 1) < kCategoryCount)
        {
            if (mod.categoryId != kCategories[categoryFilter_ - 1].id)
                continue;
        }
        if (!needle.empty())
        {
            const std::string haystack = Lowercase(mod.title + " " + mod.fileName + " " + mod.author + " " +
                                                  LabelFor(mod.categoryId));
            if (haystack.find(needle) == std::string::npos)
                continue;
        }
        visible.push_back(index);
    }

    const int mode = settings_.sortMode;
    std::stable_sort(visible.begin(), visible.end(), [&](std::size_t a, std::size_t b) {
        const ModEntry& left = mods_[a];
        const ModEntry& right = mods_[b];
        switch (mode)
        {
        case 1:
            // File times are 100 ns ticks, so a real number compares correctly across
            // month and year boundaries ("31.12.2025" vs "01.01.2026").
            return left.modifiedStamp > right.modifiedStamp;
        case 2:
            return left.size > right.size;
        case 3:
            return IsInstalled(left) && !IsInstalled(right);
        default:
            return Lowercase(left.title) < Lowercase(right.title);
        }
    });
    return visible;
}

std::size_t LauncherApp::CountVisible() const
{
    return VisibleMods().size();
}

void LauncherApp::DrawEmptyState(const ImVec2& origin, float width, float height)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 centre(origin.x + width * 0.5f, origin.y + height * 0.42f);
    DrawPiece(centre, 90.0f, static_cast<float>(ImGui::GetTime()) * 0.6f, 0.12f, Primary());
    drawList->AddCircle(centre, 34.0f, Fade(Primary(), 0.45f), 48, 1.5f);
    const char* title = Tr("Nothing here yet");
    const ImVec2 titleSize = ImGui::CalcTextSize(title);
    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[3]);
    drawList->AddText(ImVec2(centre.x - titleSize.x * 0.62f, centre.y + 60.0f), kTextMuted, title);
    ImGui::PopFont();
    const char* hint = installedOnly_ ? Tr("Install a mod and it lands here")
                         : favoritesOnly_ ? Tr("Press the heart on a card to keep it")
                                          : Tr("Drop .vpk files onto this window, or add them with the plus");
    const ImVec2 hintSize = ImGui::CalcTextSize(hint);
    drawList->AddText(ImVec2(centre.x - hintSize.x * 0.5f, centre.y + 96.0f), kTextFaint, hint);
}

void LauncherApp::DrawGrid(float viewportHeight, float viewportWidth)
{
    ImGui::BeginChild("##grid", ImVec2(viewportWidth, viewportHeight), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const std::vector<std::size_t> visible = VisibleMods();
    const float width = viewportWidth;
    if (visible.empty())
    {
        DrawEmptyState(origin, width, viewportHeight);
        ImGui::EndChild();
        return;
    }

    // Cards are a fixed height and the columns flow to whatever width the window has,
    // so seven fit at 1920 and five at 1366 without a breakpoint.
    const int columns = std::max(1, static_cast<int>((width + kCardGap) / (kCardWidthMin + kCardGap)));
    const float cardWidth = (width - kCardGap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
    const float cardHeight = cardWidth / 1.6f + 82.0f;

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(kCardGap, kCardGap));
    // Only the rows the viewport can show are drawn, so a big library scrolls smoothly.
    const int rows = (static_cast<int>(visible.size()) + columns - 1) / columns;
    const float rowHeight = cardHeight + kCardGap;
    const float scroll = ImGui::GetScrollY();
    const float viewHeight = ImGui::GetWindowHeight();
    const int firstRow = std::max(0, static_cast<int>(scroll / rowHeight) - 1);
    const int lastRow = std::min(rows - 1, firstRow + static_cast<int>(viewHeight / rowHeight) + 2);
    // Card positions are computed from the grid origin. Letting ImGui's cursor and
    // SameLine place them makes every row after the first wrap back to x=0, which
    // slid the cards under the rail.
    if (firstRow > 0)
        ImGui::Dummy(ImVec2(1.0f, static_cast<float>(firstRow) * rowHeight));
    for (int row = firstRow; row <= lastRow; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            const std::size_t index = static_cast<std::size_t>(row) * columns + column;
            if (index >= visible.size())
                break;
            const ImVec2 position(origin.x + static_cast<float>(column) * (cardWidth + kCardGap),
                                  origin.y + static_cast<float>(row) * rowHeight);
            DrawCard(mods_[visible[index]], index, position, cardWidth, cardHeight);
        }
    }
    ImGui::Dummy(ImVec2(1.0f, static_cast<float>(rows - lastRow) * rowHeight));
    ImGui::PopStyleVar();
    ImGui::Dummy(ImVec2(width, 12.0f));
    ImGui::EndChild();
    (void)drawList;
}

void LauncherApp::DrawCard(const ModEntry& mod, std::size_t index, const ImVec2& position, float cardWidth,
                           float cardHeight)
{
    const std::size_t slotIndex = index < cards_.size() ? index : 0;
    CardState& state = cards_[slotIndex];

    ImGui::PushID(static_cast<int>(index));
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton("##card", ImVec2(cardWidth, cardHeight));
    const bool hovered = ImGui::IsItemHovered();
    const bool installed = IsInstalled(mod);

    state.hoverSpring.Update(hovered ? 1.0f : 0.0f, settings_.animations ? ImGui::GetIO().DeltaTime : 0.0f);
    state.hover = state.hoverSpring.value;
    const float lift = state.hover * 6.0f;
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 min(position.x, position.y - lift);
    const ImVec2 max(position.x + cardWidth, position.y + cardHeight - lift);

    // Frosted plate with an accent that wakes up on hover, plus a slow light sweep.
    AddGlass(drawList, min, max, 16.0f, kGlass, Mix(kGlassEdge, Primary(), state.hover * 0.85f), state.hover * 0.05f);
    if (state.hover > 0.01f)
    {
        const float sweep = std::fmod(ImGui::GetTime() * 0.55f, 1.0f);
        const float sweepX = min.x + sweep * cardWidth;
        drawList->PushClipRect(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, max.y - 2.0f), true);
        drawList->AddRectFilled(ImVec2(sweepX - 34.0f, min.y), ImVec2(sweepX + 34.0f, max.y),
                                Fade(IM_COL32_WHITE, 0.04f * state.hover), 16.0f);
        drawList->PopClipRect();
    }

    // Media: 16:10, cropped by the card's own rounding.
    const float mediaHeight = cardWidth / 1.6f;
    const ImVec2 mediaMin = ImVec2(min.x, min.y);
    const ImVec2 mediaMax = ImVec2(max.x, min.y + mediaHeight);
    drawList->PushClipRect(mediaMin, mediaMax, true);
    const ImU32 tint = Mix(kSurfaceSolid, IM_COL32(40, 32, 60, 255), 0.4f);
    drawList->AddRectFilled(mediaMin, mediaMax, tint, 14.0f, ImDrawFlags_RoundCornersTop);
    if (mod.thumbnail.view != nullptr)
    {
        const float scale = state.hover > 0.0f ? 1.0f + state.hover * 0.03f : 1.0f;
        const ImVec2 centre((mediaMin.x + mediaMax.x) * 0.5f, (mediaMin.y + mediaMax.y) * 0.5f);
        const ImVec2 half(cardWidth * 0.5f * scale, mediaHeight * 0.5f * scale);
        // The picture must stay inside its own media area (top of the card), never over
        // the title below it, so clamp the image rect to mediaMin..mediaMax.
        ImVec2 imageMin(centre.x - half.x, centre.y - half.y);
        ImVec2 imageMax(centre.x + half.x, centre.y + half.y);
        if (imageMin.x < mediaMin.x) imageMin.x = mediaMin.x;
        if (imageMin.y < mediaMin.y) imageMin.y = mediaMin.y;
        if (imageMax.x > mediaMax.x) imageMax.x = mediaMax.x;
        if (imageMax.y > mediaMax.y) imageMax.y = mediaMax.y;
        drawList->AddImage(reinterpret_cast<ImTextureID>(mod.thumbnail.view), imageMin, imageMax);
    }
    else
    {
        MissingPicture(mediaMin, mediaMax, PrettyName(mod.title).c_str());
    }
    // Without a downloaded preview, two hints of what the mod is.
    const std::string badgeText = LabelFor(mod.categoryId);
    const float badgeWidth = ImGui::CalcTextSize(badgeText.c_str()).x + 20.0f;
    AddGlass(drawList, ImVec2(mediaMin.x + 10.0f, mediaMin.y + 10.0f),
             ImVec2(mediaMin.x + 10.0f + badgeWidth, mediaMin.y + 32.0f), 11.0f,
             Mix(kDeep, AccentFor(mod.categoryId), 0.22f), AccentFor(mod.categoryId), 0.014f);
    drawList->AddText(ImVec2(mediaMin.x + 20.0f, mediaMin.y + 15.0f), kText, badgeText.c_str());

    if (IsFavorite(index))
    {
        const ImVec2 heart(max.x - 24.0f, mediaMin.y + 21.0f);
        drawList->AddCircleFilled(heart, 14.0f, IM_COL32(12, 8, 20, 200), 24);
        DrawHeart(heart, 8.0f, IM_COL32(255, 150, 190, 255));
    }
    drawList->AddRectFilledMultiColor(ImVec2(mediaMin.x, mediaMax.y - 48.0f), mediaMax, 0, 0,
                                      Fade(kDeep, 0.62f), Fade(kDeep, 0.62f));
    drawList->PopClipRect();
    drawList->AddLine(ImVec2(mediaMin.x, mediaMax.y), ImVec2(mediaMax.x, mediaMax.y), kBorder);

    // Title, one line, ellipsised by the card.
    const std::string title = PrettyName(mod.title);
    drawList->PushClipRect(ImVec2(min.x + 14.0f, mediaMax.y + 10.0f), ImVec2(max.x - 14.0f, mediaMax.y + 34.0f), true);
    drawList->AddText(ImVec2(min.x + 14.0f, mediaMax.y + 12.0f), kText, title.c_str());
    drawList->PopClipRect();

    const std::string meta = FormatSize(mod.size) + "  -  " + mod.modified;
    drawList->AddText(ImVec2(min.x + 14.0f, mediaMax.y + 36.0f), kTextFaint, meta.c_str());

    // Action: one pill, the whole width of the card's padding.
    const ImVec2 actionMin(min.x + 14.0f, max.y - 44.0f);
    const ImVec2 actionMax(max.x - 14.0f, max.y - 12.0f);
    const char* label = installed ? Tr("Installed") : (state.status == "fail" ? Tr("Retry") : Tr("Install"));
    const ImU32 fill = installed ? Fade(kSuccess, 0.16f) : (state.status == "fail" ? Fade(kDanger, 0.22f)
                                                                                : Mix(kSurfaceHover, PrimarySoft(), 0.3f));
    const ImVec2 actionCentre((actionMin.x + actionMax.x) * 0.5f, (actionMin.y + actionMax.y) * 0.5f);
    if (state.hover > 0.01f && !installed)
        AddGlow(drawList, actionCentre, 42.0f, Primary(), 6, 0.032f * state.hover);
    drawList->AddRectFilled(actionMin, actionMax, fill, 16.0f);
    drawList->AddRectFilled(actionMin, ImVec2(actionMax.x, actionCentre.y), Fade(IM_COL32_WHITE, 0.09f), 16.0f,
                            ImDrawFlags_RoundCornersTop);
    drawList->AddRect(actionMin, actionMax, installed ? Fade(kSuccess, 0.5f)
                                                      : Fade(Primary(), 0.18f + state.hover * 0.45f), 16.0f);
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    drawList->AddText(ImVec2((actionMin.x + actionMax.x - labelSize.x) * 0.5f, (actionMin.y + actionMax.y - labelSize.y) * 0.5f),
                      installed ? kSuccess : kText, label);

    if (ImGui::IsItemClicked())
    {
        detailsMod_ = static_cast<int>(index);
        detailsOpen_ = true;
    }
    ImGui::PopID();
}
void LauncherApp::DrawCards(float viewportHeight, float viewportWidth)
{
    ImGui::BeginChild("##rows", ImVec2(viewportWidth, viewportHeight), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
    const float width = viewportWidth - 26.0f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const std::vector<std::size_t> visible = VisibleMods();
    if (visible.empty())
    {
        DrawEmptyState(origin, width, viewportHeight);
    }
    else
    {
        const float rowHeight = 76.0f;
        for (std::size_t index = 0; index < visible.size(); ++index)
        {
            const ImVec2 position = ImGui::GetCursorScreenPos();
            const float entrance = Entrance(static_cast<float>(ImGui::GetTime()) + openAnim_ * 0.5f,
                                             static_cast<int>(index));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, entrance);
            DrawRow(mods_[visible[index]], visible[index], position, width, rowHeight);
            ImGui::PopStyleVar();
            ImGui::Dummy(ImVec2(width, 8.0f));
        }
    }
    ImGui::EndChild();
}

void LauncherApp::DrawRow(const ModEntry& mod, std::size_t index, const ImVec2& position, float width, float height)
{
    const std::size_t slotIndex = index < cards_.size() ? index : 0;
    CardState& state = cards_[slotIndex];

    ImGui::PushID(static_cast<int>(index) + 1000);
    ImGui::SetCursorScreenPos(position);
    ImGui::InvisibleButton("##row", ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    state.hoverSpring.Update(hovered ? 1.0f : 0.0f, settings_.animations ? ImGui::GetIO().DeltaTime : 0.0f);
    state.hover = state.hoverSpring.value;

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 min(position.x + state.hover * 3.0f, position.y);
    const ImVec2 max(position.x + width - state.hover * 3.0f, position.y + height);
    AddGlass(drawList, min, max, 14.0f, kGlass, Mix(kGlassEdge, Primary(), state.hover * 0.9f), state.hover * 0.03f);

    const ImVec2 thumbMin(min.x + 8.0f, min.y + 8.0f);
    const ImVec2 thumbMax(min.x + 104.0f, max.y - 8.0f);
    if (mod.thumbnail.view != nullptr)
    {
        drawList->PushClipRect(thumbMin, thumbMax, true);
        drawList->AddImageRounded(reinterpret_cast<ImTextureID>(mod.thumbnail.view), thumbMin, thumbMax,
                                  ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, 8.0f);
        drawList->PopClipRect();
    }
    else
    {
        drawList->AddRectFilled(thumbMin, thumbMax, kSurfaceSolid, 8.0f);
    }

    const std::string title = PrettyName(mod.title);
    drawList->PushClipRect(ImVec2(min.x + 120.0f, min.y), ImVec2(max.x - 300.0f, max.y), true);
    drawList->AddText(ImVec2(min.x + 120.0f, min.y + 18.0f), kText, title.c_str());
    drawList->PopClipRect();
    const std::string meta = std::string(LabelFor(mod.categoryId)) + "   -   " + FormatSize(mod.size) + "   -   " +
                             mod.modified + (mod.author.empty() ? "" : "   -   " + mod.author);
    drawList->AddText(ImVec2(min.x + 120.0f, min.y + 42.0f), kTextFaint, meta.c_str());

    // Actions right-aligned, same pills as the cards.
    const float pillHeight = 32.0f;
    const float pillY = min.y + (height - pillHeight) * 0.5f;
    const char* label = IsInstalled(mod) ? Tr("Installed") : Tr("Install");
    const float pillWidth = 118.0f;
    const ImVec2 pillMin(max.x - 20.0f - pillWidth, pillY);
    const ImVec2 pillMax(max.x - 20.0f, pillY + pillHeight);
    drawList->AddRectFilled(pillMin, pillMax,
                            IsInstalled(mod) ? Fade(kSuccess, 0.16f) : Mix(kSurfaceHover, PrimarySoft(), 0.3f), 16.0f);
    drawList->AddRect(pillMin, pillMax, IsInstalled(mod) ? Fade(kSuccess, 0.45f) : kBorder, 16.0f);
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    drawList->AddText(ImVec2((pillMin.x + pillMax.x - labelSize.x) * 0.5f,
                             (pillMin.y + pillMax.y - labelSize.y) * 0.5f),
                      IsInstalled(mod) ? kSuccess : kText, label);

    if (IsFavorite(index))
        DrawHeart(ImVec2(max.x - 160.0f, min.y + height * 0.5f), 8.0f, IM_COL32(255, 150, 190, 255));

    if (ImGui::IsItemClicked())
    {
        // The heart has its own hit box; anything else opens the mod.
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        if (IsFavorite(index) && std::fabs(mouse.x - (max.x - 160.0f)) < 18.0f)
            ToggleFavorite(index);
        else
        {
            detailsMod_ = static_cast<int>(index);
            detailsOpen_ = true;
        }
    }
    ImGui::PopID();
}
// ---- footer ----------------------------------------------------------------------

void LauncherApp::DrawFooter()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float top = io.DisplaySize.y - kFooterHeight;
    drawList->AddRectFilledMultiColor(ImVec2(0.0f, top), ImVec2(io.DisplaySize.x, io.DisplaySize.y),
                                      IM_COL32(22, 17, 36, 235), IM_COL32(22, 17, 36, 235), IM_COL32(16, 12, 26, 245),
                                      IM_COL32(16, 12, 26, 245));
    drawList->AddLine(ImVec2(0.0f, top), ImVec2(io.DisplaySize.x, top), kBorder);

    const std::string count = Format("%d %s %d %s", static_cast<int>(CountVisible()),
                                      Tr("of"), static_cast<int>(mods_.size()), Tr("mods"));
    drawList->AddText(ImVec2(24.0f, top + 20.0f), kTextFaint, count.c_str());
    const std::string installedText = Format("%d %s", static_cast<int>(installed_.size()), Tr("installed"));
    drawList->AddText(ImVec2(24.0f, top + 42.0f), kTextMuted, installedText.c_str());

    DrawIconButton("##trash", kIconTrash, ImVec2(200.0f, top + 22.0f), Tr("Remove all installed mods"));
    if (ImGui::IsItemClicked())
        RemoveAll();

    const std::string hint = std::string(Tr("Launched through Steam")) + ": " + settings_.launchOptions;
    const ImVec2 hintSize = ImGui::CalcTextSize(hint.c_str());
    drawList->AddText(ImVec2((io.DisplaySize.x - hintSize.x) * 0.5f, top + 30.0f), kTextFaint, hint.c_str());

    // PLAY: the one saturated control on the screen, with the pulse of the reference app.
    const float width = 216.0f;
    const float height = 48.0f;
    const ImVec2 min(io.DisplaySize.x - width - 24.0f, top + (kFooterHeight - height) * 0.5f);
    const ImVec2 max(min.x + width, min.y + height);
    ImGui::SetCursorScreenPos(min);
    ImGui::InvisibleButton("##play", ImVec2(width, height));
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();
    const float time = static_cast<float>(ImGui::GetTime());
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(time * 2.2));
    static ui::Spring playSpring;
    playSpring.Update(hovered || held ? 1.0f : 0.0f, settings_.animations ? io.DeltaTime : 0.0f);
    const ImVec2 centre((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    const ImVec2 half(width * 0.5f * (1.0f + playSpring.value * 0.045f),
                      height * 0.5f * (1.0f + playSpring.value * 0.045f));
    const ImVec2 playMin(centre.x - half.x, centre.y - half.y);
    const ImVec2 playMax(centre.x + half.x, centre.y + half.y);
    const ImU32 fill = held ? kPlayHover : Mix(kPlay, IM_COL32(180, 255, 210, 255), 0.10f + pulse * 0.06f);

    if (!gameRunning_)
    {
        AddGlow(drawList, centre, 110.0f + pulse * 12.0f, kPlay, 9, 0.018f);
        for (int ring = 4; ring > 0; --ring)
            drawList->AddRectFilled(ImVec2(playMin.x - ring * 2.0f, playMin.y - ring * 2.0f),
                                    ImVec2(playMax.x + ring * 2.0f, playMax.y + ring * 2.0f),
                                    Fade(kPlay, 0.025f + pulse * 0.02f / static_cast<float>(ring)), height * 0.5f + 8.0f);
    }
    if (hovered)
        AddGlow(drawList, centre, 72.0f, kPlay, 7, 0.035f);
    drawList->AddRectFilled(ImVec2(playMin.x, playMin.y + 3.0f), ImVec2(playMax.x, playMax.y + 3.0f), IM_COL32(0, 0, 0, 100),
                            height * 0.5f);
    drawList->AddRectFilled(playMin, playMax, fill, height * 0.5f);
    drawList->AddRectFilled(playMin, ImVec2(playMax.x, centre.y), Fade(IM_COL32_WHITE, 0.18f), height * 0.5f,
                            ImDrawFlags_RoundCornersTop);

    const char* label = gameRunning_ ? Tr("Dota 2 is running") : Tr("PLAY");
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    // A drawn triangle, then the word.
    const ImVec2 tip(min.x + 46.0f + (hovered ? 2.0f : 0.0f), min.y + height * 0.5f);
    drawList->AddTriangleFilled(ImVec2(tip.x - 6.0f, tip.y - 8.0f), ImVec2(tip.x - 6.0f, tip.y + 8.0f),
                                ImVec2(tip.x + 8.0f, tip.y), IM_COL32(12, 22, 16, 235));
    drawList->AddText(ImVec2(tip.x + 22.0f, tip.y - labelSize.y * 0.5f), IM_COL32(12, 22, 16, 235), label);

    if (ImGui::IsItemClicked() && !gameRunning_)
        Play();
}

// ---- the mod window ---------------------------------------------------------------

void LauncherApp::DrawDetails()
{
    if (detailsMod_ < 0 || detailsMod_ >= static_cast<int>(mods_.size()))
        return;

    const ModEntry& mod = mods_[static_cast<std::size_t>(detailsMod_)];
    const ImGuiIO& io = ImGui::GetIO();
    const float t = EaseOutBack(Saturate(detailsAnim_));
    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    const ImVec2 mouse = io.MousePos;
    const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    // The sheet arrives from ninety-five percent behind a dimming, and is painted on the
    // foreground list, so it is always over the grid, never under it.
    drawList->AddRectFilled(ImVec2(0.0f, 0.0f), io.DisplaySize, IM_COL32(3, 3, 6, static_cast<int>(190.0f * t)));

    const ImVec2 size(std::min(840.0f, io.DisplaySize.x - 120.0f), std::min(620.0f, io.DisplaySize.y - 120.0f));
    const float scale = 0.94f + 0.06f * t;
    const ImVec2 centre(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    const ImVec2 paneMin(centre.x - size.x * 0.5f * scale, centre.y - size.y * 0.5f * scale);
    const ImVec2 paneMax(centre.x + size.x * 0.5f * scale, centre.y + size.y * 0.5f * scale);
    const float width = paneMax.x - paneMin.x;
    const float height = paneMax.y - paneMin.y;

    // A click on the dimming closes it, but only once the sheet has settled, so the click
    // that opened it cannot immediately close it again.
    const bool inside = mouse.x > paneMin.x && mouse.x < paneMax.x && mouse.y > paneMin.y && mouse.y < paneMax.y;
    if (detailsAnim_ > 0.5f && clicked && !inside)
    {
        detailsOpen_ = false;
        detailsMod_ = -1;
        return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        detailsOpen_ = false;
        detailsMod_ = -1;
        return;
    }

    AddGlow(drawList, ImVec2((paneMin.x + paneMax.x) * 0.5f, (paneMin.y + paneMax.y) * 0.5f),
            std::min(paneMax.x - paneMin.x, paneMax.y - paneMin.y) * 0.72f, Primary(), 12, 0.014f * t);
    drawList->AddRectFilled(ImVec2(paneMin.x + 4.0f, paneMin.y + 10.0f), ImVec2(paneMax.x + 4.0f, paneMax.y + 14.0f),
                            IM_COL32(0, 0, 0, 120), 24.0f);
    AddGlass(drawList, paneMin, paneMax, 22.0f, kGlassStrong, Primary(), 0.045f * t);

    // The picture takes the top half and is cropped to fill, never squeezed.
    const ImVec2 mediaMin(paneMin.x, paneMin.y);
    const ImVec2 mediaMax(paneMin.x + width, paneMin.y + height * 0.5f);
    drawList->PushClipRect(mediaMin, mediaMax, true);
    if (mod.thumbnail.view != nullptr)
        AddCoveredImage(drawList, reinterpret_cast<ImTextureID>(mod.thumbnail.view), mod.thumbnail, mediaMin, mediaMax,
                        20.0f);
    else
        MissingPicture(mediaMin, mediaMax, PrettyName(mod.title).c_str());
    drawList->AddRectFilledMultiColor(ImVec2(mediaMin.x, mediaMax.y - 210.0f), mediaMax, IM_COL32(12, 10, 20, 0),
                                      IM_COL32(12, 10, 20, 0), IM_COL32(12, 10, 20, 250), IM_COL32(12, 10, 20, 250));
    drawList->PopClipRect();


    // Title and facts sit on the sheet beneath the picture, where a bright screenshot can never
    // fight them for contrast; the picture keeps its own foot fade only for polish.
    const ImFont* titleFont = io.Fonts->Fonts.Size > 5 ? io.Fonts->Fonts[5] : ImGui::GetFont();
    ImGui::PushFont(const_cast<ImFont*>(titleFont));
    drawList->PushClipRect(ImVec2(paneMin.x + 28.0f, mediaMax.y), ImVec2(paneMax.x - 28.0f, paneMax.y), true);
    drawList->AddText(ImVec2(paneMin.x + 28.0f, mediaMax.y + 16.0f), kText, PrettyName(mod.title).c_str());
    drawList->PopClipRect();
    ImGui::PopFont();

    float rowY = mediaMax.y + 62.0f;
    drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), AccentFor(mod.categoryId), LabelFor(mod.categoryId));
    rowY += ImGui::GetFontSize() + 14.0f;

    drawList->PushClipRect(ImVec2(paneMin.x + 28.0f, rowY), ImVec2(paneMax.x - 28.0f, paneMax.y), true);
    drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kTextMuted,
                      Format("%s   -   %s   -   %s", mod.fileName.c_str(), FormatSize(mod.size).c_str(),
                             mod.modified.c_str())
                          .c_str());
    rowY += ImGui::GetFontSize() + 8.0f;
    if (IsInstalled(mod))
        drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kSuccess,
                          Format("%s: %s", Tr("Installed as"), SlotOf(mod).c_str()).c_str());
    else
        drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kTextFaint, Tr("Not installed yet"));
    rowY += ImGui::GetFontSize() + 10.0f;
    if (!mod.author.empty())
    {
        drawList->AddText(ImVec2(paneMin.x + 28.0f, rowY), kTextFaint, mod.author.c_str());
        rowY += ImGui::GetFontSize() + 10.0f;
    }
    drawList->PopClipRect();

    drawList->AddLine(ImVec2(paneMin.x + 28.0f, rowY), ImVec2(paneMax.x - 28.0f, rowY), kBorder);
    rowY += 18.0f;

    // The description wraps by hand: the sheet is painted, so it cannot lean on ImGui text layout.
    {
        const std::string description = mod.description.empty()
                                            ? std::string(Tr("A cosmetic mod for Dota 2")) + ": " + PrettyName(mod.title)
                                            : mod.description;
        const float wrapWidth = paneMax.x - paneMin.x - 56.0f;
        const float descriptionBottom = paneMax.y - 96.0f;
        float lineY = rowY;
        std::string line;
        std::size_t start = 0;
        while (start < description.size() && lineY + ImGui::GetFontSize() < descriptionBottom)
        {
            const std::size_t space = description.find(' ', start);
            const std::string word = description.substr(start, space == std::string::npos ? std::string::npos : space - start);
            const std::string candidate = line.empty() ? word : line + " " + word;
            if (ImGui::CalcTextSize(candidate.c_str()).x > wrapWidth && !line.empty())
            {
                drawList->AddText(ImVec2(paneMin.x + 28.0f, lineY), kTextMuted, line.c_str());
                lineY += ImGui::GetFontSize() + 6.0f;
                line = word;
            }
            else
            {
                line = candidate;
            }
            if (space == std::string::npos)
                break;
            start = space + 1;
        }
        if (!line.empty() && lineY + ImGui::GetFontSize() < descriptionBottom)
            drawList->AddText(ImVec2(paneMin.x + 28.0f, lineY), kTextMuted, line.c_str());
    }

    drawList->AddRect(paneMin, paneMax, Fade(kBorderStrong, 0.6f + 0.4f * t), 20.0f);

    // Actions along the bottom edge, hit-tested by hand: the sheet is painted, not composed
    // from widgets, so it can never fall behind the grid it dims.
    auto pill = [&](const ImVec2& min, const ImVec2& pillSize, const char* label, ImU32 fill, ImU32 ink,
                    ImU32 border) {
        const ImVec2 max(min.x + pillSize.x, min.y + pillSize.y);
        const bool hovered = mouse.x >= min.x && mouse.x <= max.x && mouse.y >= min.y && mouse.y <= max.y;
        const float rounding = pillSize.y * 0.5f;
        drawList->AddRectFilled(min, max, hovered ? Mix(fill, IM_COL32(255, 255, 255, 255), 0.15f) : fill, rounding);
        if (border != 0)
            drawList->AddRect(min, max, border, rounding);
        const ImVec2 textSize = ImGui::CalcTextSize(label);
        drawList->AddText(ImVec2(min.x + (pillSize.x - textSize.x) * 0.5f, min.y + (pillSize.y - textSize.y) * 0.5f),
                          ink, label);
        return hovered && clicked;
    };

    const ImVec2 primarySize(210.0f, 38.0f);
    const ImVec2 primaryMin(paneMin.x + 28.0f, paneMax.y - 66.0f);
    const std::size_t index = static_cast<std::size_t>(detailsMod_);
    if (IsInstalled(mod))
    {
        if (pill(primaryMin, primarySize, Tr("Remove from the game"), IM_COL32(255, 255, 255, 12), kDanger,
                 Fade(kDanger, 0.6f)))
            ToggleInstalled(index);
    }
    else if (pill(primaryMin, primarySize, Tr("Install into the game"), Primary(), kOnPrimary, 0))
    {
        ToggleInstalled(index);
    }

    const ImVec2 favouriteMin(primaryMin.x + primarySize.x + 12.0f, primaryMin.y);
    if (pill(favouriteMin, ImVec2(170.0f, primarySize.y),
             IsFavorite(index) ? Tr("In favourites") : Tr("Add to favourites"), IM_COL32(255, 255, 255, 12), kTextMuted,
             kBorder))
        ToggleFavorite(index);

    const ImVec2 closeSize(96.0f, primarySize.y);
    const ImVec2 closeMin(paneMax.x - 28.0f - closeSize.x, primaryMin.y);
    if (pill(closeMin, closeSize, Tr("Close"), IM_COL32(255, 255, 255, 12), kTextMuted, kBorder))
    {
        detailsOpen_ = false;
        detailsMod_ = -1;
    }
}

struct CatalogChip
{
    std::string id;
    int count;
};

// ---- store -----------------------------------------------------------------------

void LauncherApp::DrawStore()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float left = kRailWidth;
    const float width = io.DisplaySize.x - left;
    const float top = kHeaderHeight;

    // Search and category chips on one line across the top, like the catalog site.
    const ImVec2 fieldPos(left + 22.0f, top + 16.0f);
    const float fieldWidth = std::min(300.0f, width * 0.26f);
    const float fieldHeight = 34.0f;
    AddGlass(drawList, fieldPos, ImVec2(fieldPos.x + fieldWidth, fieldPos.y + fieldHeight), fieldHeight * 0.5f,
             kGlass, Primary(), 0.012f);
    drawList->AddCircle(ImVec2(fieldPos.x + 16.0f, fieldPos.y + 16.0f), 5.0f, kTextFaint, 16, 1.5f);
    drawList->AddLine(ImVec2(fieldPos.x + 20.0f, fieldPos.y + 20.0f), ImVec2(fieldPos.x + 25.0f, fieldPos.y + 25.0f),
                      kTextFaint, 1.5f);
    ImGui::SetCursorScreenPos(ImVec2(fieldPos.x + 32.0f, fieldPos.y + 7.0f));
    ImGui::SetNextItemWidth(fieldWidth - 48.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 4.0f));
    ImGui::InputTextWithHint("##storesearch", Tr("Search the catalog"), storeSearch_, sizeof(storeSearch_));
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);

    // The first chip is the whole catalog; the rest are its categories in catalog order.
    std::vector<CatalogChip> chipsList;
    chipsList.push_back({std::string(), static_cast<int>(store_.Entries().size())});
    {
        for (const StoreEntry& entry : store_.Entries())
        {
            auto found = std::find_if(chipsList.begin() + 1, chipsList.end(),
                                      [&](const CatalogChip& chip) { return chip.id == entry.catalogCategory; });
            if (found == chipsList.end())
                chipsList.push_back({entry.catalogCategory, 1});
            else
                ++found->count;
        }
    }

    float chipX = fieldPos.x + fieldWidth + 12.0f;
    const float chipY = fieldPos.y;
    for (std::size_t index = 0; index < chipsList.size(); ++index)
    {
        const std::string label = index == 0 ? std::string(Tr("All")) : std::string(CatalogLabel(chipsList[index].id));
        const std::string text = Format("%s %d", label.c_str(), chipsList[index].count);
        const float chipWidth = ImGui::CalcTextSize(text.c_str()).x + 26.0f;
        if (chipX + chipWidth > io.DisplaySize.x - 180.0f)
            break;
        ImGui::PushID(static_cast<int>(index) + 2000);
        DrawPill(text.c_str(), ImVec2(chipX, chipY), ImVec2(chipWidth, fieldHeight),
                 storeCategory_ == static_cast<int>(index), false);
        if (ImGui::IsItemClicked())
        {
            storeCategory_ = static_cast<int>(index);
            storeScroll_ = 0.0f;
        }
        ImGui::PopID();
        chipX += chipWidth + 7.0f;
    }

    const std::string totalText = Format("%d %s", static_cast<int>(store_.Entries().size()), Tr("in the catalog"));
    const float totalWidth = ImGui::CalcTextSize(totalText.c_str()).x;
    drawList->AddText(ImVec2(io.DisplaySize.x - totalWidth - 26.0f, fieldPos.y + 10.0f), kTextFaint, totalText.c_str());

    // Cards, lazily: only the rows the viewport can show are visited.
    const float listTop = top + kToolbarHeight + 8.0f;
    const float listHeight = io.DisplaySize.y - listTop - kFooterHeight - 8.0f;
    ImGui::SetCursorScreenPos(ImVec2(left + 22.0f, listTop));
    ImGui::BeginChild("##store", ImVec2(width - 26.0f, listHeight), false,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);
    const float contentWidth = width - 52.0f;

    std::vector<std::size_t> visible;
    {
        const std::string needle = Lowercase(storeSearch_);
        for (std::size_t index = 0; index < store_.Entries().size(); ++index)
        {
            const StoreEntry& entry = store_.Entries()[index];
            if (storeCategory_ > 0 && static_cast<std::size_t>(storeCategory_) < chipsList.size() &&
                entry.catalogCategory != chipsList[storeCategory_].id)
                continue;
            if (!needle.empty() && Lowercase(entry.title + " " + entry.catalogCategory).find(needle) == std::string::npos)
                continue;
            visible.push_back(index);
        }
    }

    if (!storeLoaded_)
    {
        DrawEmptyState(ImGui::GetCursorScreenPos(), contentWidth, listHeight);
    }
    else if (visible.empty())
    {
        DrawEmptyState(ImGui::GetCursorScreenPos(), contentWidth, listHeight);
    }
    else
    {
        // Cards are placed by hand: a same-line row inside a scrolled child does not keep its
        // columns, so every card knows its own origin.
        const int columns = std::max(1, static_cast<int>((contentWidth + kCardGap) / (kCardWidthMin + kCardGap)));
        const float cardWidth = (contentWidth - kCardGap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
        const float cardHeight = cardWidth / 1.6f + 92.0f;
        const float rowHeight = cardHeight + kCardGap;
        const int rows = (static_cast<int>(visible.size()) + columns - 1) / columns;
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float scroll = ImGui::GetScrollY();
        const float viewHeight = ImGui::GetWindowHeight();
        const int firstRow = std::max(0, static_cast<int>(scroll / rowHeight) - 1);
        const int lastRow = std::min(rows - 1, firstRow + static_cast<int>(viewHeight / rowHeight) + 2);
        for (int row = firstRow; row <= lastRow; ++row)
        {
            for (int column = 0; column < columns; ++column)
            {
                const std::size_t index = static_cast<std::size_t>(row) * columns + column;
                if (index >= visible.size())
                    break;
                const ImVec2 position(origin.x + static_cast<float>(column) * (cardWidth + kCardGap),
                                      origin.y + static_cast<float>(row) * rowHeight);
                DrawStoreCard(store_.Entries()[visible[index]], visible[index], position, cardWidth, cardHeight);
            }
        }
        ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + static_cast<float>(rows) * rowHeight));
        ImGui::Dummy(ImVec2(contentWidth, 12.0f));
    }
    ImGui::EndChild();

    // The spinner in the corner while anything downloads.
    if (store_.Busy())
    {
        const float time = static_cast<float>(ImGui::GetTime());
        ImGui::PushFont(io.Fonts->Fonts[1]);
        drawList->AddText(ImVec2(left + 24.0f, io.DisplaySize.y - kFooterHeight + 24.0f), Primary(),
                          Format("%s...", Tr("Downloading")).c_str());
        ImGui::PopFont();
        const ImVec2 centre(io.DisplaySize.x - 260.0f, io.DisplaySize.y - kFooterHeight + 34.0f);
        for (int step = 0; step < 6; ++step)
        {
            const float angle = time * 3.0f + static_cast<float>(step) * 1.05f;
            drawList->AddCircleFilled(ImVec2(centre.x + std::cos(angle) * 12.0f, centre.y + std::sin(angle) * 12.0f),
                                      2.5f, Fade(Primary(), 0.35f + 0.65f * (1.0f - static_cast<float>(step) / 6.0f)));
        }
    }
}

void LauncherApp::DrawStoreCard(StoreEntry& entry, std::size_t index, const ImVec2& min, float width, float height)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImGuiIO& io = ImGui::GetIO();
    const ImVec2 mouse = io.MousePos;
    const ImVec2 max(min.x + width, min.y + height);
    const bool hovered = mouse.x >= min.x && mouse.x <= max.x && mouse.y >= min.y && mouse.y <= max.y;
    AddGlass(drawList, min, max, 16.0f, hovered ? kGlassStrong : kGlass, hovered ? Primary() : kGlassEdge,
             hovered ? 0.035f : 0.008f);

    // Thumbnail, cropped to the sixteen-by-ten frame at the top of the card.
    const ImVec2 thumbMin(min.x + 10.0f, min.y + 10.0f);
    const ImVec2 thumbMax(max.x - 10.0f, thumbMin.y + (width - 20.0f) * 0.56f);
    drawList->AddRectFilled(thumbMin, thumbMax, kSurfaceLow, 10.0f);
    if (entry.thumbnail.view != nullptr)
    {
        drawList->PushClipRect(thumbMin, thumbMax, true);
        AddCoveredImage(drawList, reinterpret_cast<ImTextureID>(entry.thumbnail.view), entry.thumbnail, thumbMin,
                        thumbMax, 10.0f);
        drawList->PopClipRect();
    }
    else
    {
        MissingPicture(thumbMin, thumbMax, PrettyName(entry.title).c_str());
    }

    // Category badge over the picture's top-left corner.
    const char* category = ui::CatalogLabel(entry.catalogCategory);
    const ImVec2 badgeSize = ImGui::CalcTextSize(category);
    const ImVec2 badgeMin(thumbMin.x + 10.0f, thumbMin.y + 10.0f);
    drawList->AddRectFilled(badgeMin, ImVec2(badgeMin.x + badgeSize.x + 18.0f, badgeMin.y + badgeSize.y + 10.0f),
                            IM_COL32(10, 9, 16, 190), (badgeSize.y + 10.0f) * 0.5f);
    drawList->AddText(ImVec2(badgeMin.x + 9.0f, badgeMin.y + 5.0f), ui::AccentFor(entry.categoryId), category);

    // Title under the picture.
    ImGui::PushClipRect(thumbMin, ImVec2(thumbMax.x, thumbMax.y + 40.0f), false);
    drawList->AddText(ImVec2(min.x + 16.0f, thumbMax.y + 12.0f), kText, PrettyName(entry.title).c_str());
    ImGui::PopClipRect();

    // State button at the foot.
    const ImVec2 buttonMin(min.x + 16.0f, max.y - 46.0f);
    const ImVec2 buttonMax(max.x - 16.0f, max.y - 12.0f);
    const ImVec2 buttonCentre((buttonMin.x + buttonMax.x) * 0.5f, (buttonMin.y + buttonMax.y) * 0.5f);
    const ImU32 buttonFill = entry.state == 2 ? (hovered ? IM_COL32(38, 150, 100, 255) : IM_COL32(30, 120, 82, 255))
                                              : (hovered ? PrimaryHover() : kSurfaceSolid);
    if (hovered && entry.state != 2)
        AddGlow(drawList, buttonCentre, 46.0f, Primary(), 6, 0.03f);
    drawList->AddRectFilled(buttonMin, buttonMax, buttonFill, (buttonMax.y - buttonMin.y) * 0.5f);
    drawList->AddRectFilled(buttonMin, ImVec2(buttonMax.x, buttonCentre.y), Fade(IM_COL32_WHITE, 0.09f),
                            (buttonMax.y - buttonMin.y) * 0.5f, ImDrawFlags_RoundCornersTop);
    drawList->AddRect(buttonMin, buttonMax, Fade(entry.state == 2 ? kSuccess : Primary(), 0.22f),
                      (buttonMax.y - buttonMin.y) * 0.5f);

    const char* label = entry.state == 1   ? Tr("Downloading")
                        : entry.state == 2 ? Tr("Installed")
                        : entry.state == 3 ? Tr("Retry")
                                           : Tr("Download");
    const ImVec2 labelSize = ImGui::CalcTextSize(label);
    const float labelX = buttonCentre.x - labelSize.x * 0.5f;
    if (entry.state == 1)
    {
        const float radius = 7.0f;
        const float spin = static_cast<float>(ImGui::GetTime()) * 4.0f;
        for (int arc = 0; arc < 3; ++arc)
        {
            const float from = spin + arc * 2.094f;
            drawList->PathArcTo(ImVec2(buttonCentre.x - labelSize.x * 0.5f - 14.0f, buttonCentre.y), radius, from,
                                from + 0.7f, 12);
            drawList->PathStroke(Primary(), 0, 2.5f);
        }
    }
    drawList->AddText(ImVec2(labelX, buttonCentre.y - labelSize.y * 0.5f),
                      entry.state == 2 ? kText : (entry.state == 3 ? kDanger : kText), label);

    if (entry.state == 1)
    {
        const double progress = std::min(std::max(static_cast<double>(entry.progress) / 100.0, 0.0), 1.0);
        drawList->AddRectFilled(buttonMin, ImVec2(buttonMin.x + (buttonMax.x - buttonMin.x) * static_cast<float>(progress), buttonMax.y),
                                Fade(Primary(), 0.25f), (buttonMax.y - buttonMin.y) * 0.5f);
    }

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && (entry.state == 0 || entry.state == 3))
        DownloadCatalog(index);
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        Notification(PrettyName(entry.title).c_str());
}

void LauncherApp::DrawSettings()
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float left = kRailWidth;
    const float top = kHeaderHeight;

    // A narrow, centred column: settings are read, not scanned.
    const float width = std::min(660.0f, io.DisplaySize.x - left - 140.0f);
    const float x = left + (io.DisplaySize.x - left - width) * 0.5f;
    const ImVec2 mouse = io.MousePos;
    const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    ImGui::SetCursorScreenPos(ImVec2(x, top + 24.0f));
    ImGui::BeginChild("##settings", ImVec2(width + 24.0f, io.DisplaySize.y - top - kFooterHeight - 20.0f), false,
                      ImGuiWindowFlags_NoBackground);

    float y = ImGui::GetCursorScreenPos().y;
    AddGlass(drawList, ImVec2(x - 22.0f, top + 8.0f),
             ImVec2(x + width + 22.0f, io.DisplaySize.y - kFooterHeight - 12.0f), 22.0f, kGlass, kGlassEdge, 0.006f);
    auto heading = [&](const char* label) {
        DrawSpacedText(drawList, ImVec2(x, y), label, kTextFaint, 1.35f);
        drawList->AddRectFilled(ImVec2(x, y + ImGui::GetFontSize() + 5.0f),
                                ImVec2(x + 36.0f, y + ImGui::GetFontSize() + 6.0f), Fade(Primary(), 0.6f), 1.0f);
        y += ImGui::GetFontSize() + 12.0f;
    };
    auto action = [&](const ImVec2& min, const ImVec2& size, const char* label, bool primary) {
        const ImVec2 max(min.x + size.x, min.y + size.y);
        const bool hovered = mouse.x >= min.x && mouse.x <= max.x && mouse.y >= min.y && mouse.y <= max.y;
        const ImU32 fill = primary ? (hovered ? PrimaryHover() : Primary())
                                   : (hovered ? kSurfaceHover : IM_COL32(255, 255, 255, 12));
        drawList->AddRectFilled(min, max, fill, size.y * 0.5f);
        if (!primary)
            drawList->AddRect(min, max, kBorder, size.y * 0.5f);
        const ImVec2 textSize = ImGui::CalcTextSize(label);
        drawList->AddText(ImVec2((min.x + max.x - textSize.x) * 0.5f, (min.y + max.y - textSize.y) * 0.5f),
                          primary ? kOnPrimary : kText, label);
        return hovered && clicked;
    };

    // ---- title
    ImGui::PushFont(io.Fonts->Fonts[4]);
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::TextUnformatted(Tr("Settings and language"));
    ImGui::PopFont();
    y = ImGui::GetItemRectMax().y + 4.0f;
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kTextFaint));
    ImGui::TextUnformatted(Tr("Saved to launcher.ini"));
    ImGui::PopStyleColor();
    y = ImGui::GetItemRectMax().y + 26.0f;

    // ---- language
    heading(Tr("Language"));
    float pillX = x;
    const Lang languages[] = {Lang::En, Lang::Ru, Lang::Zh};
    for (int index = 0; index < 3; ++index)
    {
        const Lang lang = languages[index];
        const bool active = settings_.language == LanguageCode(lang);
        const char* name = LanguageName(lang);
        const float pillWidth = ImGui::CalcTextSize(name).x + 48.0f;
        if (action(ImVec2(pillX, y), ImVec2(pillWidth, 38.0f), name, active))
        {
            settings_.language = LanguageCode(lang);
            SetLanguage(lang);
            SaveSettingsNow();
        }
        pillX += pillWidth + 10.0f;
    }
    y += 56.0f;

    // ---- appearance
    heading(Tr("Accent colour"));
    const char* accents[] = {"lavender", "mint", "sky", "rose", "amber"};
    for (int index = 0; index < 5; ++index)
    {
        const ImVec2 centre(x + 18.0f + static_cast<float>(index) * 44.0f, y + 16.0f);
        const bool hovered = std::fabs(mouse.x - centre.x) < 18.0f && std::fabs(mouse.y - centre.y) < 18.0f;
        const std::string previous = settings_.accent;
        ui::SetAccent(accents[index]);
        drawList->AddCircleFilled(centre, hovered ? 15.0f : 13.0f, ui::Primary(), 32);
        ui::SetAccent(previous);
        if (settings_.accent == accents[index])
            drawList->AddCircle(centre, 19.0f, kText, 32, 1.5f);
        if (hovered && clicked)
        {
            settings_.accent = accents[index];
            ui::SetAccent(settings_.accent);
            SaveSettingsNow();
        }
    }
    y += 44.0f;

    if (action(ImVec2(x, y), ImVec2(178.0f, 34.0f),
               settings_.animations ? Tr("Animations: on") : Tr("Animations: off"), settings_.animations))
    {
        settings_.animations = !settings_.animations;
        SaveSettingsNow();
    }
    if (action(ImVec2(x + 188.0f, y), ImVec2(150.0f, 34.0f), gridView_ ? Tr("Grid view") : Tr("List view"), gridView_))
    {
        gridView_ = !gridView_;
        settings_.gridView = gridView_;
        SaveSettingsNow();
    }
    y += 46.0f;

    // ---- launch options
    heading(Tr("Steam launch options"));
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::SetNextItemWidth(width);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 1.0f, 1.0f, 0.05f));
    if (ImGui::InputText("##launch", launchOptionsBuf_, sizeof(launchOptionsBuf_)))
        settings_.launchOptions = launchOptionsBuf_;
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    y = ImGui::GetItemRectMax().y + 6.0f;
    drawList->AddText(ImVec2(x, y), kTextFaint, Format("%s: -novid -console -high", Tr("Example")).c_str());
    y += ImGui::GetFontSize() + 20.0f;

    // ---- game folder
    heading(Tr("GAME FOLDER"));
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::SetNextItemWidth(width - 118.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.0f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 1.0f, 1.0f, 0.05f));
    ImGui::InputText("##gamefolder", gameFolderBuf_, sizeof(gameFolderBuf_));
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    // Typing a folder is as valid as browsing to it: commit on Enter or when the field
    // loses focus, then resolve the detected Dota folder again.
    if (ImGui::IsItemDeactivatedAfterEdit())
    {
        settings_.gameFolder = gameFolderBuf_;
        ResolveGameFolders();
        SaveSettingsNow();
    }
    if (action(ImVec2(x + width - 108.0f, y - 1.0f), ImVec2(108.0f, 32.0f), Tr("Browse"), false))
    {
        wchar_t picked[MAX_PATH]{};
        BROWSEINFOW info{};
        info.hwndOwner = window_;
        info.lpszTitle = L"Choose the Dota 2 folder";
        info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        LPITEMIDLIST id = SHBrowseForFolderW(&info);
        if (id != nullptr)
        {
            if (SHGetPathFromIDListW(id, picked))
            {
                const std::string chosen = ToUtf8(picked);
                strncpy_s(gameFolderBuf_, chosen.c_str(), _TRUNCATE);
                settings_.gameFolder = chosen;
                ResolveGameFolders();
                SaveSettingsNow();
            }
            CoTaskMemFree(id);
        }
    }
    y += 48.0f;

    // Where the launcher actually writes: Dota mounts the language layer in front of
    // game\dota, so this is the path that matters.
    ImGui::PushFont(io.Fonts->Fonts[1]);
    std::string modsFolderText = modFolder_.empty() ? std::string(Tr("not found")) : ToUtf8(modFolder_);
    if (modsFolderText.size() > 74)
        modsFolderText = "..." + modsFolderText.substr(modsFolderText.size() - 71);
    drawList->AddText(ImVec2(x, y), kTextMuted,
                      Format("%s: %s", Tr("Mods are installed to"), modsFolderText.c_str()).c_str());
    y += ImGui::GetFontSize() + 4.0f;
    if (modAudioSwitched_)
    {
        drawList->AddText(ImVec2(x, y), kTextFaint,
                          Format("%s %s %s", Tr("Voice language set to"), modSuffix_.c_str(),
                                 Tr("so the game mounts the mods folder."))
                              .c_str());
        y += ImGui::GetFontSize() + 4.0f;
    }
    if (modAudioBlocked_)
    {
        drawList->AddText(ImVec2(x, y), kWarning,
                          Tr("Remove -language from Steam launch options - it replaces the audio language."));
        y += ImGui::GetFontSize() + 4.0f;
    }
    if (modAudioWriteFailed_)
    {
        drawList->AddText(ImVec2(x, y), kWarning,
                          Tr("Could not update boot.vcfg - check write access to the game folder."));
        y += ImGui::GetFontSize() + 4.0f;
    }
    ImGui::PopFont();
    y += 12.0f;

    // ---- maintenance
    heading(Tr("Maintenance"));
    if (action(ImVec2(x, y), ImVec2(150.0f, 34.0f), Tr("Rescan mods"), false))
    {
        ReloadEverything();
        Notification(Tr("Mods rescanned"));
    }
    if (action(ImVec2(x + 160.0f, y), ImVec2(140.0f, 34.0f), Tr("Open folder"), false))
        OpenFolder(modFolder_);
    if (action(ImVec2(x + 310.0f, y), ImVec2(230.0f, 34.0f), Tr("Remove all installed mods"), false))
        RemoveAll();
    y += 52.0f;

    // ---- about
    heading(Tr("About"));
    drawList->AddText(ImVec2(x, y), kTextMuted,
                      Format("Dota 2 Mod Launcher %s  -  Dear ImGui + Direct3D 11", updater::kVersion).c_str());
    y += 22.0f;
    drawList->AddText(ImVec2(x, y), kTextFaint,
                      Format("%d %s  -  %d %s", static_cast<int>(mods_.size()),
                             ModsWord(static_cast<int>(mods_.size())), static_cast<int>(store_.Entries().size()),
                             Tr("in the catalog"))
                          .c_str());
    y += 34.0f;

    // ---- done / reset, at the foot of the column
    if (action(ImVec2(x, y), ImVec2(140.0f, 40.0f), Tr("Done"), true))
    {
        SaveSettingsNow();
        SetPage(Page::Library);
        Notification(Tr("Settings saved"));
    }
    if (action(ImVec2(x + 152.0f, y), ImVec2(160.0f, 40.0f), Tr("Reset settings"), false))
    {
        const std::string language = settings_.language;
        settings_ = AppSettings{};
        settings_.language = language;
        SetLanguage(LanguageFromCode(language));
        ui::SetAccent(settings_.accent);
        gridView_ = settings_.gridView;
        sortMode_ = settings_.sortMode;
        installedOnly_ = settings_.installedOnly;
        favoritesOnly_ = false;
        categoryFilter_ = 0;
        gameFolderBuf_[0] = '\0';
        strncpy_s(launchOptionsBuf_, settings_.launchOptions.c_str(), _TRUNCATE);
        ResolveGameFolders();
        SaveSettingsNow();
        Notification(Tr("Settings reset"));
    }

    ImGui::EndChild();
}

void LauncherApp::DrawToastIcon(const ImVec2& min, float size, bool error, float alpha)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 centre(min.x + size * 0.5f, min.y + size * 0.5f);
    drawList->AddCircleFilled(centre, size * 0.5f, Fade(error ? kDanger : kSuccess, 0.20f * alpha), 24);
    if (error)
    {
        drawList->AddLine(ImVec2(centre.x - 5.0f, centre.y - 5.0f), ImVec2(centre.x + 5.0f, centre.y + 5.0f),
                          Fade(kDanger, alpha), 2.0f);
        drawList->AddLine(ImVec2(centre.x + 5.0f, centre.y - 5.0f), ImVec2(centre.x - 5.0f, centre.y + 5.0f),
                          Fade(kDanger, alpha), 2.0f);
    }
    else
    {
        drawList->AddLine(ImVec2(centre.x - 5.0f, centre.y), ImVec2(centre.x - 1.0f, centre.y + 4.0f),
                          Fade(kSuccess, alpha), 2.0f);
        drawList->AddLine(ImVec2(centre.x - 1.0f, centre.y + 4.0f), ImVec2(centre.x + 6.0f, centre.y - 4.0f),
                          Fade(kSuccess, alpha), 2.0f);
    }
}

void LauncherApp::DrawUpdatePrompt()
{
    if (!updatePrompt_)
        return;

    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* list = ImGui::GetForegroundDrawList();
    updatePromptAnim_ = Approach(updatePromptAnim_, 1.0f, settings_.animations ? io.DeltaTime : 0.0f, kDurBase);
    const float t = EaseOutBack(Saturate(updatePromptAnim_));
    const ImVec2 size(470.0f * (0.94f + 0.06f * t), 222.0f * (0.94f + 0.06f * t));
    const ImVec2 centre(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    const ImVec2 min(centre.x - size.x * 0.5f, centre.y - size.y * 0.5f);
    const ImVec2 max(centre.x + size.x * 0.5f, centre.y + size.y * 0.5f);
    const ImVec2 mouse = io.MousePos;

    list->AddRectFilled(ImVec2(0.0f, 0.0f), io.DisplaySize, Fade(kDeep, 0.68f * t));
    AddGlow(list, centre, size.x * 0.85f, Primary(), 12, 0.020f * t);
    AddGlass(list, min, max, 20.0f, kGlassStrong, Primary(), 0.06f * t);

    ImGui::PushFont(io.Fonts->Fonts[2]);
    DrawSpacedText(list, ImVec2(min.x + 26.0f, min.y + 22.0f), Tr("UPDATE AVAILABLE"), Primary(), 1.8f);
    ImGui::PopFont();

    ImGui::PushFont(io.Fonts->Fonts[3]);
    list->AddText(ImVec2(min.x + 26.0f, min.y + 52.0f), kText,
                  Format(Tr("Version %s is ready"), updateVersion_.c_str()).c_str());
    ImGui::PopFont();
    list->AddText(ImVec2(min.x + 26.0f, min.y + 92.0f), kTextMuted,
                  Tr("The new build will replace this one automatically after restart."));

    if (updateDownloading_)
    {
        const float progress = std::clamp(static_cast<float>(updater_.Progress()) / 100.0f, 0.0f, 1.0f);
        list->AddRectFilled(ImVec2(min.x + 26.0f, min.y + 124.0f), ImVec2(max.x - 26.0f, min.y + 132.0f),
                            Fade(Primary(), 0.18f), 4.0f);
        list->AddRectFilled(ImVec2(min.x + 26.0f, min.y + 124.0f),
                            ImVec2(min.x + 26.0f + (max.x - min.x - 52.0f) * progress, min.y + 132.0f), Primary(), 4.0f);
    }

    const ImVec2 updateMin(min.x + 26.0f, max.y - 60.0f);
    const ImVec2 updateMax(min.x + (max.x - min.x) * 0.62f, max.y - 20.0f);
    const ImVec2 laterMin(ImVec2(updateMax.x + 12.0f, updateMin.y));
    const ImVec2 laterMax(max.x - 26.0f, updateMax.y);
    const bool hoverUpdate = mouse.x >= updateMin.x && mouse.x <= updateMax.x && mouse.y >= updateMin.y && mouse.y <= updateMax.y;
    const bool hoverLater = mouse.x >= laterMin.x && mouse.x <= laterMax.x && mouse.y >= laterMin.y && mouse.y <= laterMax.y;
    const bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    if (hoverUpdate)
        AddGlow(list, ImVec2((updateMin.x + updateMax.x) * 0.5f, (updateMin.y + updateMax.y) * 0.5f), 60.0f, Primary(), 6, 0.03f);
    AddGlass(list, updateMin, updateMax, 18.0f, hoverUpdate ? PrimaryHover() : Primary(), Primary(), hoverUpdate ? 0.04f : 0.0f);
    AddGlass(list, laterMin, laterMax, 18.0f, kGlass, kGlassEdge, hoverLater ? 0.02f : 0.0f);

    const char* updateLabel = updateDownloading_ ? Tr("Downloading...") : Tr("Update now");
    const ImVec2 updateSize = ImGui::CalcTextSize(updateLabel);
    list->AddText(ImVec2((updateMin.x + updateMax.x - updateSize.x) * 0.5f,
                         (updateMin.y + updateMax.y - updateSize.y) * 0.5f), kOnPrimary, updateLabel);
    const ImVec2 laterSize = ImGui::CalcTextSize(Tr("Later"));
    list->AddText(ImVec2((laterMin.x + laterMax.x - laterSize.x) * 0.5f,
                         (laterMin.y + laterMax.y - laterSize.y) * 0.5f), kTextMuted, Tr("Later"));

    // Enter accepts the update, Escape postpones it. Keyboard parity keeps the
    // prompt usable when the mouse is busy or the window is unfocused.
    const bool acceptKey =
        ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
    const bool laterKey = ImGui::IsKeyPressed(ImGuiKey_Escape, false);

    if (!updateDownloading_ && (acceptKey || (clicked && hoverUpdate)))
    {
        updateDownloading_ = true;
        updater_.Download();
    }
    if (!updateDownloading_ && (laterKey || (clicked && hoverLater)))
        updatePrompt_ = false;
}

void LauncherApp::DrawToasts(float deltaTime)
{
    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    float y = io.DisplaySize.y - kFooterHeight - 18.0f;
    for (int index = 3; index >= 0; --index)
    {
        if (toastTimer_[index] <= 0.0f)
            continue;
        toastTimer_[index] -= deltaTime;
        if (toastTimer_[index] <= 0.0f)
            continue;

        const float life = std::clamp(toastTimer_[index] / 3.6f, 0.0f, 1.0f);
        const float alpha = EaseOut(std::min(1.0f, (1.0f - life) * 6.0f));
        const std::string& text = toastText_[index];
        const float width = ImGui::CalcTextSize(text.c_str()).x + 84.0f;
        const float height = 46.0f;
        const ImVec2 slide((1.0f - alpha) * 26.0f, 0.0f);
        const ImVec2 min(io.DisplaySize.x - width - 26.0f + slide.x, y - height);
        const ImVec2 max(min.x + width, y);

        const ImU32 tone = toastError_[index] ? kDanger : kSuccess;
        AddGlass(drawList, min, max, 13.0f, Mix(kGlassStrong, kDeep, 0.25f), tone, 0.03f * alpha);
        drawList->AddRectFilled(min, ImVec2(min.x + 3.0f, max.y), Fade(tone, 0.85f * alpha), 2.0f);
        DrawToastIcon(ImVec2(min.x + 10.0f, min.y + 10.0f), 26.0f, toastError_[index], alpha);
        drawList->AddText(ImVec2(min.x + 48.0f, min.y + (height - ImGui::GetFontSize()) * 0.5f), Fade(kText, alpha),
                          text.c_str());

        // The timer bar drains as the toast fades, so it never vanishes unannounced.
        const float barWidth = (width - 24.0f) * life;
        drawList->AddRectFilled(ImVec2(min.x + 12.0f, max.y - 4.0f), ImVec2(min.x + 12.0f + barWidth, max.y - 2.0f),
                                Fade(toastError_[index] ? kDanger : kSuccess, 0.8f * alpha), 1.0f);
        y -= height + 10.0f;
    }
}

// ---- frame -----------------------------------------------------------------------

void LauncherApp::Draw()
{
    const ImGuiIO& io = ImGui::GetIO();
    const float deltaTime = io.DeltaTime;
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##root", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                     ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings);

    openAnim_ = Approach(openAnim_, 1.0f, deltaTime, kDurSlow);
    pageAnim_ = Approach(pageAnim_, page_ == Page::Library ? 1.0f : 0.0f, deltaTime, kDurBase);
    detailsAnim_ = Approach(detailsAnim_, detailsOpen_ ? 1.0f : 0.0f, deltaTime, settings_.animations ? kDurBase : 0.0f);

    DrawBackdrop();

    // The update prompt is modal: while it is up nothing underneath is drawn,
    // so a click on "Update now" can never also activate a card or a button.
    if (updatePrompt_)
    {
        DrawToasts(deltaTime);
        DrawUpdatePrompt();
        ImGui::End();
        ImGui::PopStyleVar();
        return;
    }

    const bool locked = detailsOpen_ && detailsAnim_ > 0.01f;
    if (locked)
    {
        ImGui::BeginDisabled();
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.7f);
    }

    DrawHeader();
    DrawRail();

    const float listTop = kHeaderHeight + kToolbarHeight + 16.0f;
    const float listX = kRailWidth + 22.0f;
    const float listWidth = io.DisplaySize.x - listX - 22.0f;
    const float listHeight = io.DisplaySize.y - listTop - kFooterHeight - 10.0f;

    if (page_ == Page::Library)
    {
        DrawToolbar();
        ImGui::SetCursorScreenPos(ImVec2(listX, listTop));
        if (gridView_)
            DrawGrid(listHeight, listWidth);
        else
            DrawCards(listHeight, listWidth);
    }
    else if (page_ == Page::Store)
    {
        DrawStore();
    }
    else
    {
        DrawSettings();
    }

    ImGui::SetCursorScreenPos(ImVec2(0.0f, io.DisplaySize.y - kFooterHeight));
    DrawFooter();

    if (locked)
    {
        ImGui::PopStyleVar();
        ImGui::EndDisabled();
    }

    if (detailsAnim_ > 0.001f && detailsMod_ >= 0)
        DrawDetails();

    DrawToasts(deltaTime);

    ImGui::End();
    ImGui::PopStyleVar();
}
