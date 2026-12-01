#include "UI/Theme.hpp"
#include "Core/State.hpp"
#include <imgui.h>

namespace mh::ui {

namespace {
ImVec4 rgb(int r, int g, int b, float a = 1.f) {
    return {r / 255.f, g / 255.f, b / 255.f, a};
}
}

void applyTheme() {
    ImGuiStyle& s = ImGui::GetStyle();
    s = ImGuiStyle();

    s.WindowRounding = 2.f;
    s.ChildRounding = 0.f;
    s.FrameRounding = 2.f;
    s.GrabRounding = 2.f;
    s.PopupRounding = 2.f;
    s.WindowBorderSize = 1.f;
    s.ChildBorderSize = 0.f;
    s.FrameBorderSize = 0.f;
    s.WindowPadding = {0.f, 0.f};
    s.FramePadding = {6.f, 4.f};
    s.ItemSpacing = {0.f, 1.f};
    s.ItemInnerSpacing = {6.f, 0.f};
    s.WindowTitleAlign = {0.5f, 0.5f};
    s.WindowMenuButtonPosition = ImGuiDir_Left; // collapse triangle on the left
    s.ScrollbarSize = 8.f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text]                 = rgb(235, 235, 240);
    c[ImGuiCol_TextDisabled]         = rgb(160, 160, 171);
    c[ImGuiCol_WindowBg]             = rgb(20, 20, 23, 0.94f);   // #141417
    c[ImGuiCol_ChildBg]              = rgb(23, 23, 27);
    c[ImGuiCol_PopupBg]              = rgb(24, 24, 28, 0.98f);
    c[ImGuiCol_Border]               = rgb(42, 42, 50);           // #2A2A32
    c[ImGuiCol_TitleBg]              = rgb(30, 30, 36);           // #1E1E24
    c[ImGuiCol_TitleBgCollapsed]     = rgb(30, 30, 36);
    c[ImGuiCol_FrameBg]              = rgb(28, 28, 33);           // #1C1C21
    c[ImGuiCol_FrameBgHovered]       = rgb(38, 38, 46);
    c[ImGuiCol_FrameBgActive]        = rgb(46, 46, 56);
    c[ImGuiCol_Button]               = rgb(34, 34, 42);
    c[ImGuiCol_ButtonHovered]        = rgb(46, 46, 58);
    c[ImGuiCol_ScrollbarBg]          = rgb(0, 0, 0, 0.f);
    c[ImGuiCol_ScrollbarGrab]        = rgb(60, 60, 70);
    c[ImGuiCol_Separator]            = rgb(42, 42, 50);

    refreshAccent();
}

void refreshAccent() {
    ImVec4* c = ImGui::GetStyle().Colors;
    ImVec4 a(accent[0], accent[1], accent[2], 1.f);
    ImVec4 aSoft(accent[0], accent[1], accent[2], 0.35f);
    ImVec4 aDark(accent[0] * 0.8f, accent[1] * 0.8f, accent[2] * 0.8f, 1.f);

    c[ImGuiCol_TitleBgActive]    = a;     // active window title bar
    c[ImGuiCol_SliderGrab]       = a;
    c[ImGuiCol_SliderGrabActive] = aDark;
    c[ImGuiCol_CheckMark]        = a;
    c[ImGuiCol_ButtonActive]     = aDark;
    c[ImGuiCol_Header]           = aSoft;
    c[ImGuiCol_HeaderHovered]    = ImVec4(accent[0], accent[1], accent[2], 0.5f);
    c[ImGuiCol_HeaderActive]     = aDark;
    c[ImGuiCol_TextSelectedBg]   = aSoft;
}

} // namespace mh::ui
