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

  auto pWindow = std::make_shared<FGUI::CContainer>();
  auto pEnabled = std::make_shared<FGUI::CCheckBox>();
  auto pAmount = std::make_shared<FGUI::CSlider>();
  auto pColor = std::make_shared<FGUI::CColorPicker>();
  auto pChoice = std::make_shared<FGUI::CComboBox>();
  auto pName = std::make_shared<FGUI::CTextBox>();
  auto pKey = std::make_shared<FGUI::CKeyBinder>();
  auto pApply = std::make_shared<FGUI::CButton>();
  auto pGeneral = std::make_shared<FGUI::CContainer>();
  auto pPlayer = std::make_shared<FGUI::CContainer>();
  auto pLists = std::make_shared<FGUI::CContainer>();
  auto pMore = std::make_shared<FGUI::CContainer>();
  auto pTabs = std::make_shared<FGUI::CTabPanel>();
  auto pFlags = std::make_shared<FGUI::CMultiBox>();
  auto pWeapon = std::make_shared<FGUI::CItemSelector>();
  auto pTeam = std::make_shared<FGUI::CCheckBox>();
  auto pFov = std::make_shared<FGUI::CSlider>();
  auto pClan = std::make_shared<FGUI::CTextBox>();
  auto pMenuKey = std::make_shared<FGUI::CKeyBinder>();
  auto pSave = std::make_shared<FGUI::CButton>();
  auto pAccent = std::make_shared<FGUI::CColorPicker>();
  auto pProfile = std::make_shared<FGUI::CComboBox>();
  auto pSilent = std::make_shared<FGUI::CCheckBox>();
  auto pSmooth = std::make_shared<FGUI::CSlider>();
  auto pTag = std::make_shared<FGUI::CTextBox>();
  auto pPlayers = std::make_shared<FGUI::CListBox>();
  auto pNote = std::make_shared<FGUI::CLabel>();
  auto pColored = std::make_shared<FGUI::CLabel>();
  auto pSeparator = std::make_shared<FGUI::CLabel>();
  auto pLink = std::make_shared<FGUI::CLabel>();
  auto pSite = std::make_shared<FGUI::CLabel>();
  auto pWideMode = std::make_shared<FGUI::CComboBox>();
  auto pWideName = std::make_shared<FGUI::CTextBox>();
  auto pWideScale = std::make_shared<FGUI::CSlider>();
  auto pWideApply = std::make_shared<FGUI::CButton>();
  auto pWideCheck = std::make_shared<FGUI::CCheckBox>();
  auto pWideKey = std::make_shared<FGUI::CKeyBinder>();
  auto pWideItem = std::make_shared<FGUI::CItemSelector>();
  auto pParked = std::make_shared<FGUI::CButton>();
  auto pHidden = std::make_shared<FGUI::CButton>();
  auto pStuck = std::make_shared<FGUI::CButton>();

  FGUI::CBuilder ui;
  ui.Widget(pWindow).Title("FGUI").Font("Tahoma", 12, false).Size(900, 560).Position(30, 40).Key(0x2D).State(true);
  ui.Widget(pGeneral).Title("General").Font("Tahoma", 12, true).SpawnIn(pWindow, false);
  ui.Widget(pPlayer).Title("Player").Font("Tahoma", 12, true).SpawnIn(pWindow, false);
  ui.Widget(pLists).Title("Lists").Font("Tahoma", 12, true).Animation(FGUI::ANIMATION::SLIDE).SpawnIn(pWindow, false);
  ui.Widget(pMore).Title("More").Font("Tahoma", 12, true).Flow(FGUI::LAYOUT_FLOW::HORIZONTAL).ScrollBar(true).SpawnIn(pWindow, false);

  ui.Widget(pEnabled).Title("Enabled").Font("Tahoma", 12, false).Size(16, 16).State(true).SpawnIn(pGeneral, false);
  ui.Widget(pAmount).Title("Amount").Font("Tahoma", 12, false).Size(220, 2).Range(0.f, 100.f).Value(35.f).Prefix("%").SpawnIn(pGeneral, false);
  ui.Widget(pColor).Title("Accent").Font("Tahoma", 12, false).Color(106, 160, 246).Pixelation(2).SpawnIn(pGeneral, false);
  ui.Widget(pChoice).Title("Mode").Font("Tahoma", 12, true).Size(280, 20).Entry("Solid").Entry("Gradient").Entry("Outline").Entry("Glass").Entry("Shimmer").Entry("Quiet").Entry("Field").Entry("Raised").Entry("Track").Entry("Shadow").Entry("Hairline").Entry("Muted").Index(0).SpawnIn(pGeneral, false);
  ui.Widget(pName).Title("Name").Font("Tahoma", 12, true).Size(280, 20).Text("player").Length(24).SpawnIn(pGeneral, false);
  ui.Widget(pKey).Title("Toggle").Font("Tahoma", 12, true).Size(280, 20).Key(0x2D).Style(FGUI::KEY_BINDER_STYLE::TOGGLE).SpawnIn(pGeneral, false);
  ui.Widget(pApply).Title("Apply").Font("Tahoma", 12, true).SpawnIn(pGeneral, false);

  ui.Widget(pFlags).Title("Flags").Font("Tahoma", 12, true).Size(240, 20).Entry("Aim", 1).Entry("Visuals").Entry("Misc").Entry("Radar").Entry("Sound").Entry("Logs").Entry("Clan").Entry("Team").Entry("Weapon").Entry("Health").Entry("Money").Entry("Armor").SpawnIn(pPlayer, false);
  ui.Widget(pWeapon).Title("Weapon").Font("Tahoma", 12, true).Size(240, 20).Entry("Rifle").Entry("Pistol").Entry("Knife").Index(0).SpawnIn(pPlayer, false);
  ui.Widget(pTeam).Title("Team check").Font("Tahoma", 12, false).Size(16, 16).State(true).SpawnIn(pPlayer, false);
  ui.Widget(pFov).Title("Field of view").Font("Tahoma", 12, false).Size(240, 2).Range(0.f, 180.f).Value(90.f).Prefix("deg").SpawnIn(pPlayer, false);
  ui.Widget(pProfile).Title("Profile").Font("Tahoma", 12, true).Size(230, 20).Entry("Default").Entry("Legit").Entry("Rage").Entry("HvH").Index(0).SpawnIn(pPlayer, false);
  ui.Widget(pSilent).Title("Silent").Font("Tahoma", 12, false).Size(16, 16).SpawnIn(pPlayer, false);
  ui.Widget(pSmooth).Title("Smooth").Font("Tahoma", 12, false).Size(230, 2).Range(0.f, 20.f).Value(4.f).Prefix("x").SpawnIn(pPlayer, false);
  ui.Widget(pTag).Title("Tag").Font("Tahoma", 12, true).Size(230, 20).Text("player").Length(16).SpawnIn(pPlayer, false);
  ui.Widget(pClan).Title("Clan").Font("Tahoma", 12, true).Size(240, 20).Text("fgui").Length(16).SpawnIn(pPlayer, false);
  ui.Widget(pMenuKey).Title("Menu key").Font("Tahoma", 12, true).Size(240, 20).Key(0x2D).Style(FGUI::KEY_BINDER_STYLE::TOGGLE).SpawnIn(pPlayer, false);
  ui.Widget(pSave).Title("Save").Font("Tahoma", 12, true).SpawnIn(pPlayer, false);

  ui.Widget(pTabs).Font("Tahoma", 12, true).Size(140, 28).Tab("Players").Tab("Labels").Index(0).Style(FGUI::TAB_STYLE::HORIZONTAL).SpawnIn(pLists, false);
  ui.Widget(pPlayers).Title("Players").Font("Tahoma", 12, false).Size(280, 120).Entry("alpha").Entry("bravo").Entry("charlie").Entry("delta").Entry("echo").Entry("foxtrot").Entry("golf").Entry("hotel").Entry("india").Entry("juliet").Entry("kilo").Entry("lima").Entry("mike").Entry("november").Index(0).Medium(pTabs, 0).SpawnIn(pLists, false);
  ui.Widget(pNote).Title("A normal label").Font("Tahoma", 12, false).Style(FGUI::LABEL_STYLE::NORMAL).Medium(pTabs, 1).SpawnIn(pLists, false);
  ui.Widget(pColored).Title("Colored label").Font("Tahoma", 12, false).Style(FGUI::LABEL_STYLE::COLORED).Medium(pTabs, 1).SpawnIn(pLists, false);
  ui.Widget(pSeparator).Title("Section").Font("Tahoma", 12, false).Style(FGUI::LABEL_STYLE::SEPARATOR).Medium(pTabs, 1).SpawnIn(pLists, false);
  ui.Widget(pLink).Title("Go to Players").Font("Tahoma", 12, false).Style(FGUI::LABEL_STYLE::LINK).HREF("Players").Medium(pTabs, 1).SpawnIn(pLists, false);
  ui.Widget(pSite).Title("Open example.com").Font("Tahoma", 12, false).Style(FGUI::LABEL_STYLE::LINK).HREF("https://example.com").Medium(pTabs, 1).SpawnIn(pLists, false);
  ui.Widget(pParked).Title("Outside").Font("Tahoma", 12, true).Position(400, 280).Size(140, 26).SpawnIn(pLists, false);
  ui.Widget(pHidden).Title("Hidden tab").Font("Tahoma", 12, true).Position(560, 420).Size(140, 26).Medium(pTabs, 1).SpawnIn(pLists, false);

  ui.Widget(pWideMode).Title("Spread").Font("Tahoma", 12, true).Size(160, 20).Entry("Near").Entry("Mid").Entry("Far").Index(0).SpawnIn(pMore, false);
  ui.Widget(pWideName).Title("Alias").Font("Tahoma", 12, true).Size(160, 20).Text("wide").Length(16).SpawnIn(pMore, false);
  ui.Widget(pWideScale).Title("Scale").Font("Tahoma", 12, false).Size(160, 2).Range(0.f, 10.f).Value(2.f).Prefix("x").SpawnIn(pMore, false);
  ui.Widget(pWideApply).Title("Apply").Font("Tahoma", 12, true).Size(100, 26).SpawnIn(pMore, false);
  ui.Widget(pWideCheck).Title("Unlocked").Font("Tahoma", 12, false).Size(16, 16).State(true).SpawnIn(pMore, false);
  ui.Widget(pWideKey).Title("Hotkey").Font("Tahoma", 12, true).Size(160, 20).Key(0x2D).Style(FGUI::KEY_BINDER_STYLE::TOGGLE).SpawnIn(pMore, false);
  ui.Widget(pWideItem).Title("Side").Font("Tahoma", 12, true).Size(160, 20).Entry("Left").Entry("Right").Index(0).SpawnIn(pMore, false);
  ui.Widget(pStuck).Title("Stuck").Font("Tahoma", 12, true).Position(460, 300).Size(140, 26).SpawnIn(pMore, false);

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
    FGUI::CONFIG.m_clrAccent = pColor->GetColor();
    FGUI::RENDER.BeginFrame(FGUI::CONFIG.m_clrBackground);
    pWindow->Render();
    FGUI::RENDER.EndFrame();
  }

  ::DestroyWindow(backdrop);

  FGUI::RENDER.Shutdown();
  return 0;
}
