//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_CONTAINER_HH
#define FGUI_CONTAINER_HH

// includes
#include <functional>
#include <vector>

// library includes
#include "widgets.hpp"
#include "../internal/scroll.hpp"

namespace FGUI
{
  using CURSOR_STYLE = enum struct ESCursorStyle : int {
    NONE = 0,
    ARROW,
    HAND,
    IBEAM,
    PIPETTE,
    MOVE
  };

  class CContainer : public FGUI::CWidgets
  {
  public:
    CContainer();

    // @brief: handle container rendering
    void Render();

    // @brief: save container state into a file
    // @args: std::string file = file name/path
    void SaveToFile(std::string file);

    // @brief: load container state from a file
    // @args: std::string file = file name/path
    void LoadFromFile(std::string file);

    // @brief: toggles on or off the container
    // @args: bool state = container state (on/off)
    void SetState(bool state);

    // @brief: gets the state of the container
    bool GetState();

    // @brief: enables/disables groupbox scrollbar
    // @args: bool state = scrollbar state (on/off)
    void SetScrollBarState(bool state);

    // @brief: gets the state of the scrollbar (if it's enabled or not)
    bool GetScrollBarState();

    // @brief: get the widget scroll offset (amount of sorts)
    int GetScrollOffset();

    // @brief: horizontal scroll offset, in pixels
    int GetScrollOffsetX();

    // @brief: focus on a widget
    // @args: std::shared_ptr<FGUI::CWidgets> widget = widget to focus
    void SetFocusedWidget(std::shared_ptr<FGUI::CWidgets> widget);

    // @brief: returns the widget being focused
    std::shared_ptr<FGUI::CWidgets> GetFocusedWidget();

    // @brief: adds a function callback for the container (it will call the function when the container is visible)
    // @args: std::function<void()> callback = function instance
    void AddCallback(std::function<void()> callback);

    // @brief: sets a custom key to toggle on/off the container, this only works for the main container (window)
    // @args: unsigned int key = toggle key
    void SetKey(unsigned int key);

    // @brief: get the current toggle key of the container
    unsigned int GetKey();

    // @brief: add a new widget inside the groupbox
    // @args: std::shared_ptr<FGUI::CWidgets> widget = widget
    // bool padding = enable/disable padding
    void AddWidget(std::shared_ptr<FGUI::CWidgets> widget, bool padding);

    // @brief: default orientation for children that do not set their own. Group boxes stay horizontal
    // @args: FGUI::LAYOUT_FLOW flow = vertical stacks, horizontal wraps
    void SetChildFlow(FGUI::LAYOUT_FLOW flow);

    // @brief: place children that were not given a position
    void Arrange();

    // @brief: children or this container changed size/flow and need another layout pass
    void InvalidateLayout();

    // @brief: sets the current Cursor style
    // @args: FGUI::CURSOR_STYLE cursor = cursor style
    void SetCursor(FGUI::CURSOR_STYLE cursor);

    // @brief: cursor chosen by this container after its children were hovered
    FGUI::CURSOR_STYLE GetCursor();

    // @brief: select a tab by its title, searching this container and the groups inside it
    bool SelectTab(const std::string& title);

    // @brief: populate widget geometry (draw widget)
    // @args: FGUI::WIDGET_STATUS status = widget status (HOVERED, etc)
    void Geometry(FGUI::WIDGET_STATUS status) override;

    // @brief: handle update operations on the widget
    void Update() override;

    // @brief: handle input inside the widget
    void Input() override;

    // @brief: save the widget state
    // @args: nlohmann::json module = json module
    void Save(nlohmann::json& module) override;

    // @brief: load the widget state
    // @args: nlohmann::json module = json module
    void Load(nlohmann::json& module) override;

    // @brief: handle widget tooltips
    void Tooltip() override;

    // @brief: popup widgets call this so one click is not also handled as container scroll
    void MarkListPopupClick();

  protected:

    // @brief: handle dynamic Cursors drawing
    void Cursor();

  private:
    struct SScrollCue
    {
      int m_iX;
      int m_iY;
      int m_iWidth;
      int m_iHeight;
      bool m_bTowardEnd;
      bool m_bHorizontal;
      float m_flAmount;
    };

    int ContentEdge(bool horizontal);
    float ScrollMax(bool horizontal);
    int BuildScrollCues(SScrollCue cues[4]);
    bool FocusBlockScroll();
    bool HasOpenListPopup();
    bool CursorOnScrollCue();
    void ApplyHoverCursor(const std::shared_ptr<FGUI::CWidgets>& widget);

    int ContentOrigin(bool horizontal);
    int ContentSpan(bool horizontal);
    int MotionStep(bool horizontal);
    bool Slides();
    FGUI::LAYOUT_FLOW FlowFor(const std::shared_ptr<FGUI::CWidgets> &widget);
    float ThumbRange(bool horizontal);
    void ScrollBarMetrics(bool horizontal, FGUI::AREA &area, int &thumb, int &travel);
    bool WidgetInView(const std::shared_ptr<FGUI::CWidgets> &widget);
    void DrawScrollBars();
    void EaseCues();

    bool m_bIsOpened;
    bool m_bArranging;
    bool m_bLayoutDirty;
    FGUI::DIMENSION m_dmArrangedSize;
    int m_iNextSpawn;
    FGUI::LAYOUT_FLOW m_eChildFlow;
    int m_nCursorStyle;
    bool m_bScrollBarState;
    bool m_bDragScrollY;
    bool m_bDragScrollX;
    bool m_bListPopupHandledClick;
    bool m_bListPopupConsumeScrollUntilMouseUp;
    unsigned int m_uiKey;
    std::shared_ptr<FGUI::CWidgets> m_pFocusedWidget;
    bool m_bIsFocusingOnWidget;
    int m_iWidgetScrollOffset;
    int m_iWidgetScrollOffsetX;
    int m_iScrollStep;
    CEaseScroll m_pScroll;
    CEaseScroll m_pScrollX;
    CHoldRepeat m_pHold;
    CFade m_pCueFade[4];
    std::vector<std::shared_ptr<FGUI::CWidgets>> m_prgpWidgets;
    std::function<void()> m_fnctCallback;
  };

} // namespace FGUI

#endif // FGUI_CONTAINER_HH