#define FGUI_IMPLEMENTATION
#include "FGUI/FGUI.hpp"

#include <algorithm>
#include <memory>

namespace
{
  void PaintMovingSquare(HWND window, HDC dc)
  {
    RECT client = {};
    ::GetClientRect(window, &client);
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    if (width <= 0 || height <= 0)
    {
      return;
    }

    HBRUSH background = ::CreateSolidBrush(RGB(28, 46, 58));
    ::FillRect(dc, &client, background);
    ::DeleteObject(background);

    const int size = 150;
    const int travel = std::max(1, width - size);
    const int phase = static_cast<int>((::GetTickCount64() / 6) % static_cast<unsigned long long>(travel * 2));
    const int x = phase <= travel ? phase : (travel * 2) - phase;
    const int y = (height - size) / 2;
    RECT square = {x, y, x + size, y + size};
    HBRUSH mark = ::CreateSolidBrush(RGB(255, 176, 32));
    ::FillRect(dc, &square, mark);
    ::DeleteObject(mark);
  }

  void PlaceBackdrop(HWND backdrop)
  {
    HWND menu = FGUI::RENDER.Window();
    if (!menu || !backdrop)
    {
      return;
    }

    POINT origin = {0, 0};
    ::ClientToScreen(menu, &origin);
    RECT client = {};
    ::GetClientRect(menu, &client);
    ::SetWindowPos(backdrop, menu, origin.x, origin.y, client.right - client.left, client.bottom - client.top, SWP_NOACTIVATE | SWP_SHOWWINDOW);
  }

  LRESULT CALLBACK BackdropProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
  {
    if (message == WM_ERASEBKGND)
    {
      return 1;
    }

    if (message == WM_PAINT || message == WM_PRINTCLIENT)
    {
      PAINTSTRUCT paint = {};
      HDC dc = message == WM_PRINTCLIENT ? reinterpret_cast<HDC>(wparam) : ::BeginPaint(window, &paint);
      PaintMovingSquare(window, dc);
      if (message == WM_PAINT)
      {
        ::EndPaint(window, &paint);
      }
      return 0;
    }

    return ::DefWindowProcW(window, message, wparam, lparam);
  }
}


int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
  if (!FGUI::RENDER.Initialize(960, 640, L"FGUI"))
  {
    return 1;
  }

  auto window = std::make_shared<FGUI::CContainer>();
  auto enabled = std::make_shared<FGUI::CCheckBox>();
  auto amount = std::make_shared<FGUI::CSlider>();
  auto color = std::make_shared<FGUI::CColorPicker>();
  auto choice = std::make_shared<FGUI::CComboBox>();
  auto name = std::make_shared<FGUI::CTextBox>();
  auto key = std::make_shared<FGUI::CKeyBinder>();
  auto apply = std::make_shared<FGUI::CButton>();
  auto group = std::make_shared<FGUI::CContainer>();
  auto tabs = std::make_shared<FGUI::CTabPanel>();
  auto flags = std::make_shared<FGUI::CMultiBox>();
  auto weapon = std::make_shared<FGUI::CItemSelector>();
  auto team = std::make_shared<FGUI::CCheckBox>();
  auto fov = std::make_shared<FGUI::CSlider>();
  auto clan = std::make_shared<FGUI::CTextBox>();
  auto menuKey = std::make_shared<FGUI::CKeyBinder>();
  auto save = std::make_shared<FGUI::CButton>();
  auto accent = std::make_shared<FGUI::CColorPicker>();
  auto profile = std::make_shared<FGUI::CComboBox>();
  auto silent = std::make_shared<FGUI::CCheckBox>();
  auto smooth = std::make_shared<FGUI::CSlider>();
  auto tag = std::make_shared<FGUI::CTextBox>();
  auto players = std::make_shared<FGUI::CListBox>();
  auto note = std::make_shared<FGUI::CLabel>();
  auto colored = std::make_shared<FGUI::CLabel>();
  auto separator = std::make_shared<FGUI::CLabel>();
  auto link = std::make_shared<FGUI::CLabel>();
  auto site = std::make_shared<FGUI::CLabel>();
  auto wideMode = std::make_shared<FGUI::CComboBox>();
  auto wideName = std::make_shared<FGUI::CTextBox>();
  auto wideScale = std::make_shared<FGUI::CSlider>();
  auto wideApply = std::make_shared<FGUI::CButton>();
  auto wideCheck = std::make_shared<FGUI::CCheckBox>();
  auto wideKey = std::make_shared<FGUI::CKeyBinder>();
  auto wideItem = std::make_shared<FGUI::CItemSelector>();

  FGUI::CBuilder ui;
  ui.Widget(window).Title("FGUI").Font("Tahoma", 12, false).Size(900, 520).Position(30, 40).Key(0x2D).State(true);
  ui.Widget(enabled).Title("Enabled").Font("Tahoma", 12, false).Position(20, 24).Size(16, 16).State(true).SpawnIn(window, false);
  ui.Widget(amount).Title("Amount").Font("Tahoma", 12, false).Position(20, 78).Size(220, 2).Range(0.f, 100.f).Value(35.f).Prefix("%").SpawnIn(window, false);
  ui.Widget(color).Title("Accent").Font("Tahoma", 12, false).Position(20, 136).Color(106, 160, 246).Pixelation(2).SpawnIn(window, false);
  ui.Widget(choice).Title("Mode").Font("Tahoma", 12, true).Position(20, 196).Size(280, 20).Entry("Solid").Entry("Gradient").Entry("Outline").Entry("Glass").Entry("Shimmer").Entry("Quiet").Entry("Field").Entry("Raised").Entry("Track").Entry("Shadow").Entry("Hairline").Entry("Muted").Index(0).SpawnIn(window, false);
  ui.Widget(name).Title("Name").Font("Tahoma", 12, true).Position(20, 258).Size(280, 20).Text("player").Length(24).SpawnIn(window, false);
  ui.Widget(key).Title("Toggle").Font("Tahoma", 12, true).Position(20, 320).Size(280, 20).Key(0x2D).Style(FGUI::KEY_BINDER_STYLE::TOGGLE).SpawnIn(window, false);
  ui.Widget(apply).Title("Apply").Font("Tahoma", 12, true).Position(20, 372).Size(120, 26).SpawnIn(window, false);

  ui.Widget(group).Title("Group").Font("Tahoma", 12, true).Position(340, 16).Size(540, 250).SpawnIn(window, false);
  ui.Widget(tabs).Font("Tahoma", 12, true).Position(16, 28).Size(140, 28).Tab("General").Tab("Lists").Tab("Labels").Tab("Extra").Tab("More").Index(0).Style(FGUI::TAB_STYLE::HORIZONTAL).SpawnIn(group, false);
  ui.Widget(flags).Title("Flags").Font("Tahoma", 12, true).Position(16, 90).Size(240, 20).Entry("Aim", 1).Entry("Visuals").Entry("Misc").Entry("Radar").Entry("Sound").Entry("Logs").Entry("Clan").Entry("Team").Entry("Weapon").Entry("Health").Entry("Money").Entry("Armor").Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(weapon).Title("Weapon").Font("Tahoma", 12, true).Position(16, 160).Size(240, 20).Entry("Rifle").Entry("Pistol").Entry("Knife").Index(0).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(team).Title("Team check").Font("Tahoma", 12, false).Position(16, 220).Size(16, 16).State(true).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(fov).Title("Field of view").Font("Tahoma", 12, false).Position(16, 280).Size(240, 2).Range(0.f, 180.f).Value(90.f).Prefix("deg").Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(clan).Title("Clan").Font("Tahoma", 12, true).Position(16, 340).Size(240, 20).Text("fgui").Length(16).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(menuKey).Title("Menu key").Font("Tahoma", 12, true).Position(16, 410).Size(240, 20).Key(0x2D).Style(FGUI::KEY_BINDER_STYLE::TOGGLE).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(save).Title("Save").Font("Tahoma", 12, true).Position(16, 470).Size(120, 26).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(accent).Title("Secondary").Font("Tahoma", 12, false).Position(280, 90).Color(94, 168, 247).Pixelation(2).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(profile).Title("Profile").Font("Tahoma", 12, true).Position(280, 160).Size(230, 20).Entry("Default").Entry("Legit").Entry("Rage").Entry("HvH").Index(0).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(silent).Title("Silent").Font("Tahoma", 12, false).Position(280, 220).Size(16, 16).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(smooth).Title("Smooth").Font("Tahoma", 12, false).Position(280, 280).Size(230, 2).Range(0.f, 20.f).Value(4.f).Prefix("x").Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(tag).Title("Tag").Font("Tahoma", 12, true).Position(280, 340).Size(230, 20).Text("player").Length(16).Medium(tabs, 0).SpawnIn(group, false);
  ui.Widget(players).Title("Players").Font("Tahoma", 12, false).Position(16, 90).Size(280, 180).Entry("alpha").Entry("bravo").Entry("charlie").Entry("delta").Entry("echo").Entry("foxtrot").Entry("golf").Entry("hotel").Entry("india").Entry("juliet").Entry("kilo").Entry("lima").Entry("mike").Entry("november").Index(0).Medium(tabs, 1).SpawnIn(group, false);
  ui.Widget(note).Title("A normal label").Font("Tahoma", 12, false).Position(16, 90).Style(FGUI::LABEL_STYLE::NORMAL).Medium(tabs, 2).SpawnIn(group, false);
  ui.Widget(colored).Title("Colored label").Font("Tahoma", 12, false).Position(16, 120).Style(FGUI::LABEL_STYLE::COLORED).Medium(tabs, 2).SpawnIn(group, false);
  ui.Widget(separator).Title("Section").Font("Tahoma", 12, false).Position(16, 156).Style(FGUI::LABEL_STYLE::SEPARATOR).Medium(tabs, 2).SpawnIn(group, false);
  ui.Widget(link).Title("Go to Lists").Font("Tahoma", 12, false).Position(16, 190).Style(FGUI::LABEL_STYLE::LINK).HREF("Lists").Medium(tabs, 2).SpawnIn(group, false);
  ui.Widget(site).Title("Open example.com").Font("Tahoma", 12, false).Position(16, 220).Style(FGUI::LABEL_STYLE::LINK).HREF("https://example.com").Medium(tabs, 2).SpawnIn(group, false);
  ui.Widget(wideMode).Title("Spread").Font("Tahoma", 12, true).Position(16, 90).Size(220, 20).Entry("Near").Entry("Mid").Entry("Far").Index(0).Medium(tabs, 4).SpawnIn(group, false);
  ui.Widget(wideName).Title("Alias").Font("Tahoma", 12, true).Position(260, 90).Size(220, 20).Text("wide").Length(16).Medium(tabs, 4).SpawnIn(group, false);
  ui.Widget(wideScale).Title("Scale").Font("Tahoma", 12, false).Position(500, 90).Size(220, 2).Range(0.f, 10.f).Value(2.f).Prefix("x").Medium(tabs, 4).SpawnIn(group, false);
  ui.Widget(wideApply).Title("Apply").Font("Tahoma", 12, true).Position(750, 90).Size(120, 26).Medium(tabs, 4).SpawnIn(group, false);
  ui.Widget(wideCheck).Title("Unlocked").Font("Tahoma", 12, false).Position(16, 170).Size(16, 16).State(true).Medium(tabs, 4).SpawnIn(group, false);
  ui.Widget(wideKey).Title("Hotkey").Font("Tahoma", 12, true).Position(500, 170).Size(220, 20).Key(0x2D).Style(FGUI::KEY_BINDER_STYLE::TOGGLE).Medium(tabs, 4).SpawnIn(group, false);
  ui.Widget(wideItem).Title("Side").Font("Tahoma", 12, true).Position(750, 170).Size(200, 20).Entry("Left").Entry("Right").Index(0).Medium(tabs, 4).SpawnIn(group, false);

  WNDCLASSEXW backdropClass = {};
  backdropClass.cbSize = sizeof(backdropClass);
  backdropClass.lpfnWndProc = BackdropProc;
  backdropClass.hInstance = ::GetModuleHandleW(nullptr);
  backdropClass.lpszClassName = L"FGUI_BACKDROP";
  ::RegisterClassExW(&backdropClass);
  HWND backdrop = ::CreateWindowExW(WS_EX_TOOLWINDOW, backdropClass.lpszClassName, L"", WS_POPUP | WS_VISIBLE, 0, 0, 100, 100, nullptr, nullptr, backdropClass.hInstance, nullptr);

  while (FGUI::RENDER.PumpMessages())
  {
    PlaceBackdrop(backdrop);
    FGUI::STYLE.SetAccent(color->GetColor());
    FGUI::RENDER.BeginFrame(FGUI::STYLE.Background());
    window->Render();
    FGUI::RENDER.EndFrame();
  }

  ::DestroyWindow(backdrop);

  FGUI::RENDER.Shutdown();
  return 0;
}
