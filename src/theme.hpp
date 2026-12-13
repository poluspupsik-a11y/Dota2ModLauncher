// theme.hpp - the palette, the motion, and the small formatting helpers every
// screen shares. Nothing here knows about LauncherApp; ui.cpp and app.cpp both
// include it, so a colour can never be invented twice.
#pragma once

#include <windows.h>
#include <tlhelp32.h>

#include <imgui.h>

#include "i18n.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include <string>

#include "texture.hpp"

namespace ui
{
// ---- palette -----------------------------------------------------------------
// The window is built from these four greys and one accent; every other colour is
// derived, so a different accent choice in settings repaints the whole app.
constexpr ImU32 kOnPrimary = IM_COL32(23, 16, 43, 255);
constexpr ImU32 kDeep = IM_COL32(9, 7, 15, 255);
constexpr ImU32 kBase = IM_COL32(18, 15, 29, 255);
constexpr ImU32 kSurface = IM_COL32(31, 27, 45, 255);
constexpr ImU32 kSurfaceHover = IM_COL32(40, 35, 56, 255);
constexpr ImU32 kSurfaceSolid = IM_COL32(25, 21, 38, 255);
constexpr ImU32 kSurfaceLow = IM_COL32(22, 18, 33, 255);
constexpr ImU32 kBorder = IM_COL32(255, 255, 255, 26);
constexpr ImU32 kBorderStrong = IM_COL32(255, 255, 255, 51);
constexpr ImU32 kText = IM_COL32(231, 224, 249, 255);
constexpr ImU32 kTextMuted = IM_COL32(202, 194, 220, 255);
constexpr ImU32 kTextFaint = IM_COL32(148, 141, 170, 255);
constexpr ImU32 kSuccess = IM_COL32(43, 255, 163, 255);
constexpr ImU32 kSuccessDim = IM_COL32(43, 255, 163, 36);
constexpr ImU32 kDanger = IM_COL32(255, 180, 171, 255);
constexpr ImU32 kWarning = IM_COL32(252, 211, 77, 255);
constexpr ImU32 kPlay = IM_COL32(78, 207, 124, 255);
constexpr ImU32 kPlayHover = IM_COL32(95, 226, 141, 255);

// Glass layer: the same translucent plate is used for every panel, pill and card.
constexpr ImU32 kGlass = IM_COL32(28, 23, 43, 176);
constexpr ImU32 kGlassStrong = IM_COL32(34, 28, 52, 224);
constexpr ImU32 kGlassEdge = IM_COL32(255, 255, 255, 38);
constexpr ImU32 kNeonCyan = IM_COL32(120, 244, 255, 255);
constexpr ImU32 kNeonPink = IM_COL32(255, 138, 214, 255);

// ---- colour maths --------------------------------------------------------------
inline ImU32 Fade(ImU32 colour, float alpha)
{
    const float clamped = std::clamp(alpha, 0.0f, 1.0f);
    return (colour & 0x00FFFFFFu) |
           (static_cast<ImU32>(((colour >> 24) & 0xFF) * clamped) << 24);
}

inline ImU32 Mix(ImU32 a, ImU32 b, float t)
{
    const float clamped = std::clamp(t, 0.0f, 1.0f);
    auto channel = [clamped](ImU32 x, ImU32 y, int shift) {
        const float first = static_cast<float>((x >> shift) & 0xFF);
        const float second = static_cast<float>((y >> shift) & 0xFF);
        return static_cast<ImU32>(first + (second - first) * clamped) << shift;
    };
    return channel(a, b, 0) | channel(a, b, 8) | channel(a, b, 16) | channel(a, b, 24);
}

inline ImVec4 ToVec4(ImU32 colour)
{
    return ImVec4(((colour >> 0) & 0xFF) / 255.0f, ((colour >> 8) & 0xFF) / 255.0f,
                  ((colour >> 16) & 0xFF) / 255.0f, ((colour >> 24) & 0xFF) / 255.0f);
}

inline ImU32 Accent = IM_COL32(211, 194, 255, 255);

inline ImU32 Primary() { return Accent; }
inline ImU32 PrimaryHover() { return Mix(Accent, IM_COL32(255, 255, 255, 255), 0.30f); }
inline ImU32 PrimarySoft() { return Mix(Accent, IM_COL32(255, 255, 255, 255), 0.16f); }
inline ImU32 PrimaryDim() { return Fade(Accent, 0.12f); }

inline void SetAccent(const std::string& id)
{
    if (id == "mint") Accent = IM_COL32(120, 245, 200, 255);
    else if (id == "sky") Accent = IM_COL32(140, 200, 255, 255);
    else if (id == "rose") Accent = IM_COL32(255, 170, 210, 255);
    else if (id == "amber") Accent = IM_COL32(252, 211, 130, 255);
    else Accent = IM_COL32(211, 194, 255, 255);
}

// ---- motion --------------------------------------------------------------------
// Entering is ease-out, leaving is shorter: dismissing feels immediate while
// appearing feels placed.
constexpr float kDurFast = 0.12f;
constexpr float kDurBase = 0.22f;
constexpr float kDurSlow = 0.40f;

inline float EaseOut(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    const float inverse = 1.0f - t;
    return 1.0f - inverse * inverse * inverse;
}

inline float Approach(float current, float target, float deltaTime, float duration)
{
    if (duration <= 0.0f)
        return target;
    const float step = deltaTime / duration;
    if (current < target)
        return std::min(target, current + step);
    return std::max(target, current - step);
}

// Overshoot on the way in: the small bounce is what makes a panel feel placed
// rather than merely shown.
inline float EaseOutBack(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    constexpr float c1 = 1.70158f;
    constexpr float c3 = c1 + 1.0f;
    const float p = t - 1.0f;
    return 1.0f + c3 * p * p * p + c1 * p * p;
}

// A critically-ish damped spring. Substepped so a slow frame cannot explode it.
struct Spring
{
    float value = 0.0f;
    float velocity = 0.0f;

    void Update(float target, float deltaTime, float stiffness = 175.0f, float damping = 23.0f)
    {
        if (deltaTime <= 0.0f)
        {
            value = target;
            velocity = 0.0f;
            return;
        }
        const int steps = std::clamp(static_cast<int>(deltaTime / 0.008f) + 1, 1, 8);
        const float step = deltaTime / static_cast<float>(steps);
        for (int i = 0; i < steps; ++i)
        {
            velocity += ((target - value) * stiffness - velocity * damping) * step;
            value += velocity * step;
        }
        if (std::fabs(value - target) < 0.001f && std::fabs(velocity) < 0.001f)
        {
            value = target;
            velocity = 0.0f;
        }
    }
};

// Soft radial light, built from nested discs because ImGui has no gradient brush.
inline void AddGlow(ImDrawList* list, const ImVec2& centre, float radius, ImU32 colour, int layers = 9,
                    float strength = 0.045f)
{
    for (int layer = layers; layer > 0; --layer)
    {
        const float t = static_cast<float>(layer) / static_cast<float>(layers);
        list->AddCircleFilled(centre, radius * t, Fade(colour, strength * (1.0f - t * 0.28f)), 40);
    }
}

// The frosted plate used across the whole interface: shadow, translucent body,
// a top light catch and a hairline that picks up the current accent.
inline void AddGlass(ImDrawList* list, const ImVec2& min, const ImVec2& max, float rounding, ImU32 fill,
                     ImU32 accent, float glow = 0.0f)
{
    if (glow > 0.0f)
    {
        for (int ring = 5; ring > 0; --ring)
        {
            const float spread = static_cast<float>(ring) * 2.5f;
            list->AddRect(ImVec2(min.x - spread, min.y - spread), ImVec2(max.x + spread, max.y + spread),
                          Fade(accent, glow / static_cast<float>(ring)), rounding + spread);
        }
    }
    list->AddRectFilled(min, max, fill, rounding);
    list->AddRectFilled(min, ImVec2(max.x, min.y + std::max(1.0f, rounding * 0.55f)), Fade(IM_COL32_WHITE, 0.055f),
                        rounding, ImDrawFlags_RoundCornersTop);
    list->AddRect(min, max, kGlassEdge, rounding);
    list->AddRect(min, max, Fade(accent, 0.20f), rounding);
}

// Letter-spaced small caps: cheap, but it changes the feel of every label.
inline float DrawSpacedText(ImDrawList* list, ImVec2 position, const char* text, ImU32 colour, float spacing)
{
    const ImVec2 start = position;
    // Step by UTF-8 code point, not by byte: Cyrillic and Chinese labels must stay
    // readable instead of turning into a row of replacement marks.
    const unsigned char* cursor = reinterpret_cast<const unsigned char*>(text);
    while (*cursor != 0)
    {
        int length = 1;
        if (*cursor >= 0xF0) length = 4;
        else if (*cursor >= 0xE0) length = 3;
        else if (*cursor >= 0xC0) length = 2;
        char glyph[5] = {};
        std::memcpy(glyph, cursor, static_cast<std::size_t>(length));
        list->AddText(position, colour, glyph);
        position.x += ImGui::CalcTextSize(glyph).x + spacing;
        cursor += length;
    }
    return position.x - start.x;
}

// ---- text ----------------------------------------------------------------------
// ImDrawList::AddText takes a finished string only (its printf overload is off in
// this build), so anything with a format is formatted here first.
inline std::string Format(const char* text, ...)
{
    char buffer[1024]{};
    va_list arguments;
    va_start(arguments, text);
    vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, text, arguments);
    va_end(arguments);
    return std::string(buffer);
}

inline std::string Lowercase(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(::tolower(c)); });
    return text;
}

inline std::string ToUtf8(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, result.data(), length, nullptr, nullptr);
    result.resize(static_cast<std::size_t>(length) - 1);
    return result;
}

inline std::wstring ToWide(const std::string& text)
{
    if (text.empty())
        return {};
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, result.data(), length);
    result.resize(static_cast<std::size_t>(length) - 1);
    return result;
}

inline std::string FormatSize(std::uint64_t bytes)
{
    char buffer[64]{};
    if (bytes >= 1024ull * 1024ull * 1024ull)
        sprintf_s(buffer, "%.2f GB", static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
    else if (bytes >= 1024ull * 1024ull)
        sprintf_s(buffer, "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    else
        sprintf_s(buffer, "%.0f KB", static_cast<double>(bytes) / 1024.0);
    return buffer;
}

inline std::string PrettyName(const std::string& raw)
{
    std::string name = raw;
    std::replace(name.begin(), name.end(), '.', ' ');
    std::replace(name.begin(), name.end(), '_', ' ');
    bool upper = true;
    for (char& c : name)
    {
        if (upper && c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 32);
        upper = (c == ' ');
    }
    return name;
}

// ---- categories ----------------------------------------------------------------
// One list of categories for the rail, the chips and the store, with one accent hue
// each: the reference catalog tints a card's chip by the section it came from.
struct CategoryDef
{
    const char* id;
    const char* label;
    ImU32 accent;
};

inline const CategoryDef kCategories[] = {
    {"hud", "HUD", IM_COL32(140, 200, 255, 255)},
    {"terrain", "Terrain", IM_COL32(150, 235, 170, 255)},
    {"menu", "Menu", IM_COL32(255, 190, 140, 255)},
    {"cursor", "Cursor", IM_COL32(255, 170, 210, 255)},
    {"font", "Font", IM_COL32(190, 175, 255, 255)},
    {"optimization", "Optimization", IM_COL32(252, 211, 77, 255)},
    {"trees", "Trees", IM_COL32(150, 235, 170, 255)},
    {"river", "River", IM_COL32(120, 210, 255, 255)},
    {"effects", "Effects", IM_COL32(255, 160, 160, 255)},
    {"megakill", "Mega-kill", IM_COL32(255, 140, 200, 255)},
    {"courier", "Couriers", IM_COL32(255, 210, 140, 255)},
    {"ward", "Wards", IM_COL32(170, 255, 190, 255)},
    {"emblem", "Emblems", IM_COL32(200, 175, 255, 255)},
    {"versus", "Versus screens", IM_COL32(160, 200, 255, 255)},
    {"pedestal", "Pedestals", IM_COL32(255, 190, 160, 255)},
    {"ranks", "Ranks", IM_COL32(255, 230, 150, 255)},
    {"shaders", "Shaders", IM_COL32(180, 220, 255, 255)},
    {"announcer", "Announcers", IM_COL32(255, 170, 170, 255)},
    {"music", "Music", IM_COL32(190, 190, 255, 255)},
    {"creeps", "Creeps", IM_COL32(180, 225, 160, 255)},
    {"towers", "Towers", IM_COL32(210, 210, 230, 255)},
    {"roshan", "Roshan", IM_COL32(240, 160, 160, 255)},
    {"other", "Other", IM_COL32(200, 200, 220, 255)},
};

inline const std::size_t kCategoryCount = sizeof(kCategories) / sizeof(kCategories[0]);

inline ImU32 AccentFor(const std::string& categoryId)
{
    for (const CategoryDef& def : kCategories)
        if (categoryId == def.id)
            return def.accent;
    return IM_COL32(200, 200, 220, 255);
}

// The label the screen shows: the table above, translated when the app is in Russian or
// Chinese. The English label stays the key, so a category never loses its identity.
inline const char* LabelFor(const std::string& categoryId)
{
    for (const CategoryDef& def : kCategories)
        if (categoryId == def.id)
            return ::Tr(def.label);
    return ::Tr("Other");
}

// The catalog's own category names, folded into the shorter set above.
inline std::string CategoryFromCatalog(const std::string& catalogCategory)
{
    if (catalogCategory == "huds") return "hud";
    if (catalogCategory == "terrains") return "terrain";
    if (catalogCategory == "backgrounds") return "menu";
    if (catalogCategory == "cursors") return "cursor";
    if (catalogCategory == "fonts") return "font";
    if (catalogCategory == "trees") return "trees";
    if (catalogCategory == "river") return "river";
    if (catalogCategory == "item-effects" || catalogCategory == "herofx") return "effects";
    if (catalogCategory == "optimization") return "optimization";
    if (catalogCategory == "mega-kill") return "megakill";
    if (catalogCategory == "couriers") return "courier";
    if (catalogCategory == "wards") return "ward";
    if (catalogCategory == "emblems") return "emblem";
    if (catalogCategory == "versus-screens") return "versus";
    if (catalogCategory == "pedestal") return "pedestal";
    if (catalogCategory == "ranks") return "ranks";
    if (catalogCategory == "shaders") return "shaders";
    if (catalogCategory == "announcers") return "announcer";
    if (catalogCategory == "music") return "music";
    if (catalogCategory == "creeps") return "creeps";
    if (catalogCategory == "towers") return "towers";
    if (catalogCategory == "roshan") return "roshan";
    if (catalogCategory == "ranged-attack") return "effects";
    return "other";
}

// The catalog's own names spelled for the reader: the store prints one under every card,
// and "huds" beside a big HUD chip reads like a database dumping a column.
inline const char* CatalogLabel(const std::string& catalogCategory)
{
    return LabelFor(CategoryFromCatalog(catalogCategory));
}

// A category guessed from a file name when the sidecar is missing.
inline std::string CategoryFromName(const std::string& name)
{
    const std::string lower = Lowercase(name);
    if (lower.find("terrain") != std::string::npos || lower.find("map") != std::string::npos)
        return "Terrain";
    if (lower.find("hud") != std::string::npos)
        return "HUD";
    if (lower.find("background") != std::string::npos || lower.find("menu") != std::string::npos)
        return "Menu";
    if (lower.find("cursor") != std::string::npos)
        return "Cursor";
    if (lower.find("font") != std::string::npos)
        return "Font";
    if (lower.find("tree") != std::string::npos)
        return "Trees";
    if (lower.find("river") != std::string::npos)
        return "River";
    if (lower.find("optimization") != std::string::npos || lower.find("effects") != std::string::npos)
        return "Optimization";
    if (lower.find("dagon") != std::string::npos || lower.find("ranged") != std::string::npos)
        return "Effects";
    if (lower.find("mega") != std::string::npos || lower.find("kill") != std::string::npos)
        return "Mega-kill";
    if (lower.find("ward") != std::string::npos)
        return "Wards";
    if (lower.find("courier") != std::string::npos)
        return "Couriers";
    if (lower.find("emblem") != std::string::npos)
        return "Emblems";
    if (lower.find("rank") != std::string::npos || lower.find("medal") != std::string::npos)
        return "Ranks";
    if (lower.find("announcer") != std::string::npos)
        return "Announcers";
    if (lower.find("music") != std::string::npos)
        return "Music";
    if (lower.find("creep") != std::string::npos)
        return "Creeps";
    if (lower.find("tower") != std::string::npos)
        return "Towers";
    if (lower.find("roshan") != std::string::npos)
        return "Roshan";
    if (lower.find("versus") != std::string::npos)
        return "Versus screens";
    if (lower.find("pedestal") != std::string::npos)
        return "Pedestals";
    return "Other";
}

inline std::string CategoryIdOf(const std::string& label)
{
    const std::string lower = Lowercase(label);
    for (const CategoryDef& def : kCategories)
        if (lower == Lowercase(def.label))
            return def.id;
    // sidecars written by hand may hold an id already
    for (const CategoryDef& def : kCategories)
        if (lower == def.id)
            return def.id;
    // Older sidecars (and the catalog's own category names) keep the plural or
    // dashed spelling: "huds", "backgrounds", "item-effects", "mega-kill",
    // "ranged-attack", "terrains". Fold those through the same table the store uses.
    const std::string mapped = CategoryFromCatalog(lower);
    if (mapped != "other")
        return mapped;
    return "other";
}

// ---- drawing -------------------------------------------------------------------
// A heading in the shape the reference app uses for a section: a rule running to the
// right edge, and the count on its far end.
inline void SectionHeading(const char* label, ImU32 colour)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float width = ImGui::GetContentRegionAvail().x;
    drawList->AddText(pos, colour, label);
    const float textWidth = ImGui::CalcTextSize(label).x;
    const float lineY = pos.y + ImGui::GetFontSize() * 0.5f;
    drawList->AddLine(ImVec2(pos.x + textWidth + 10.0f, lineY), ImVec2(pos.x + width, lineY), kBorder);
    ImGui::Dummy(ImVec2(width, ImGui::GetFontSize() + 6.0f));
}

// The stand-in for a missing picture: a soft glow with a glyph, never an empty box.
inline void MissingPicture(const ImVec2& min, const ImVec2& max, const char* glyph)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 centre((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    const float radius = std::min(max.x - min.x, max.y - min.y) * 0.5f;
    drawList->AddCircleFilled(centre, radius * 0.95f, Fade(Primary(), 0.08f), 48);
    const ImVec2 size = ImGui::CalcTextSize(glyph);
    drawList->AddText(ImVec2(centre.x - size.x * 0.5f, centre.y - size.y * 0.5f), kTextFaint, glyph);
}

// The picture, fitted inside the slot rather than stretched.
inline void AddCoveredImage(ImDrawList* drawList, ImTextureID texture, const Texture& source, const ImVec2& min,
                            const ImVec2& max, float rounding)
{
    if (texture == 0 || source.width <= 0 || source.height <= 0)
        return;
    const float textureWidth = static_cast<float>(source.width);
    const float textureHeight = static_cast<float>(source.height);
    const float boxWidth = max.x - min.x;
    const float boxHeight = max.y - min.y;
    const float scale = std::max(boxWidth / textureWidth, boxHeight / textureHeight);
    const ImVec2 uvSize(boxWidth / (textureWidth * scale), boxHeight / (textureHeight * scale));
    const ImVec2 uv0((1.0f - uvSize.x) * 0.5f, (1.0f - uvSize.y) * 0.5f);
    if (rounding > 0.0f)
        drawList->AddImageRounded(texture, min, max, uv0, ImVec2(uv0.x + uvSize.x, uv0.y + uvSize.y),
                                  IM_COL32_WHITE, rounding);
    else
        drawList->AddImage(texture, min, max, uv0, ImVec2(uv0.x + uvSize.x, uv0.y + uvSize.y));
}

// True while the named executable (without ".exe"; "dota2" when empty) runs.
inline bool IsProcessRunning(const std::wstring& processName)
{
    const std::wstring wanted = (processName.empty() ? std::wstring(L"dota2") : processName) + L".exe";
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool running = false;
    if (Process32FirstW(snapshot, &entry))
    {
        do
        {
            if (_wcsicmp(entry.szExeFile, wanted.c_str()) == 0)
            {
                running = true;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return running;
}
} // namespace ui