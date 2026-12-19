//
// FGUI - feature rich graphical user interface
//

#ifndef FGUI_WIDGETS_HH
#define FGUI_WIDGETS_HH

// includes
#include <memory>
#include <string>

// library internal includes
#include "../internal/definitions.hpp"
#include "../internal/helpers.hpp"
#include "../internal/animation.hpp"
#include "../renderer/renderer.hpp"
#include "../input/input.hpp"
#include "../internal/theme.hpp"

// external dependencies
#include <nlohmann/json.hpp>

namespace FGUI
{
  class CContainer;

  class CWidgets : public std::enable_shared_from_this<FGUI::CWidgets>
  {
    friend class FGUI::CContainer;
  public:
    CWidgets();
    // @brief: set the default position of the widget
    // @args: unsigned int x, unsigned int y = pixels coordinates (on the screen)
    // @note: this opts the widget out of auto placement
    void SetPosition(unsigned int x, unsigned int y);

    // @brief: true when SetPosition was used
    bool IsManualPosition();

    // @brief: place this widget after the previous one horizontally or vertically
    // @args: FGUI::LAYOUT_FLOW flow = orientation. Group boxes default to horizontal
    void SetFlow(FGUI::LAYOUT_FLOW flow);

    // @brief: flow set on this widget, or vertical when it was left alone
    FGUI::LAYOUT_FLOW GetFlow();

    // @brief: true when SetFlow was called on this widget
    bool HasFlow();

    // @brief: get the default position of the widget
    FGUI::POINT GetPosition();

    // @brief: get the widget's absolute position
    FGUI::POINT GetAbsolutePosition();

    // @brief: set the default size of the widget
    // @args: unsigned int width, unsigned int height = width and height of the menu in pixels
    void SetSize(unsigned int width, unsigned int height);

    // @brief: set the default size of the widget
    // @args: FGUI::DIMENSION size = width and height of the menu in pixels
    void SetSize(FGUI::DIMENSION size);

    // @brief: get the widget default size
    FGUI::DIMENSION GetSize();

    // @brief: true when SetSize was used
    bool HasSize();

    // @brief: choose which animations this widget runs. A widget uses a type only when it supports it
    // @args: FGUI::ANIMATION type = fade, scroll, slide, any of them with |, or none
    void SetAnimationType(FGUI::ANIMATION type);

    // @brief: how long animations take, in milliseconds
    // @args: int milliseconds = duration
    static void SetAnimationSpeed(int milliseconds);

    // @brief: turn the scroll and slide ease on or off
    // @args: bool enabled = false jumps straight to the target
    static void SetAnimationEase(bool enabled);

    // @brief: true when this widget supports the type and its own choice includes it
    bool UsesAnimation(FGUI::ANIMATION type);

    // @brief: mark which animations this widget can run
    void SetAnimationSupport(FGUI::ANIMATION type);

    // @brief: set the default title of the widget
    // @args: std::string title = default title of the widget
    void SetTitle(std::string title);

    // @brief: get the widget's default title
    std::string GetTitle();

    // @brief: adds a new tooltip to the widget
    // @args: std::string tooltio = widget brief description
    void SetTooltip(std::string tooltip);

    // @brief: set the widget flags
    // @args: int flags = widget default/custom flag
    void SetFlags(int flags);

    // @brief: return true if the widget has the flag we're looking for
    // @args: FGUI::WIDGET_FLAG flag = widget flag
    bool GetFlags(FGUI::WIDGET_FLAG flags);

    // @brief: current flag mask
    int GetFlagMask() const;

    // @brief: checks if the widget is unlocked (can be drawned)
    bool IsUnlocked();

    // @brief: set the widget that will behave like a medium (controller) for the parent widget
    // @args: std::shared_ptr<FGUI::CWidgets> medium = controller (element that will control the other)
    // int page = widget page
    void SetMedium(std::shared_ptr<FGUI::CWidgets> medium, int page);

    // @brief: return an instance of the current medium (controller widget)
    std::shared_ptr<FGUI::CWidgets> GetMedium();

    // @brief: return the widget type (family)
    int GetType();

    // @brief: set the default font of the widget (bold only)
    void SetFont(std::string family, unsigned int size, bool bold);

    // @brief: set the default font of the widget
    void SetFont(std::string family, unsigned int size, int flags = static_cast<int>(FONT_FLAG::NONE), bool bold = false);

    // @brief: set the default font of the widget
    // @args: FGUI::WIDGET_FONT font = widget font struct
    void SetFont(FGUI::WIDGET_FONT font);

    // @brief: get the widget's default font
    FGUI::FONT GetFont();

    // @brief: get the container behaving like a window
    std::shared_ptr<FGUI::CWidgets> GetWindowContainer();

    // @brief: set the parent widget of the current widget
    // @args: std::shared_ptr<FGUI::CWidgets> parent = parent widget
    void SetParentWidget(std::shared_ptr<FGUI::CWidgets> parent);

    // @brief: get the current parent widget
    std::shared_ptr<FGUI::CWidgets> GetParentWidget();

    // @brief: parent when it is a container, otherwise null
    std::shared_ptr<FGUI::CContainer> GetParentContainer();
    std::shared_ptr<FGUI::CContainer> GetParentContainer() const;

    // @brief: area that should block clicks to widgets underneath while this widget is focused
    virtual FGUI::AREA InteractiveArea();

    // @brief: keep container focus after Input (open dropdowns, active text field, etc.)
    virtual bool RetainsFocus() const;

    // @brief: popup is open (combo/multibox list, color picker panel); blocks container scroll in ancestors
    virtual bool HasOpenDropdown() const;

    // @brief: container moved focus away from this widget
    virtual void OnFocusLost();

    // @brief: mark the parent container so it lays children out again
    void InvalidateLayout();

    // @brief: auto placement writes the position without opting out of layout
    void Place(int x, int y);

    // @brief: auto placement writes the size without replacing the size the user asked for
    void Resize(unsigned int width, unsigned int height);

    // @brief: size captured from the constructor or from SetSize
    FGUI::DIMENSION PreferredSize();

  protected:
    // Bold variant of the widget font when m_bFontBold is false (titles, captions).
    FONT GetAlternativeFont();


    // @brief: populate widget geometry (draw widget)
    // @args: FGUI::WIDGET_STATUS status = widget status (HOVERED, etc)
    virtual void Geometry(FGUI::WIDGET_STATUS status) = 0;

    // @brief: handle update operations on the widget
    virtual void Update() = 0;

    // @brief: handle input inside the widget
    virtual void Input() = 0;

    // @brief: save the widget state
    // @args: nlohmann::json module = json module
    virtual void Save(nlohmann::json& module) = 0;

    // @brief: load the widget state
    // @args: nlohmann::json module = json module
    virtual void Load(nlohmann::json& module) = 0;

    // @brief: handle widget tooltips
    virtual void Tooltip();

    std::string ConfigKey() const;
    static std::string ConfigKey(std::string name);

    int m_nFlags;
    int m_nType;
    int m_iPage;
    int m_iSpawnOrder;
    bool m_bManualPosition;
    bool m_bManualSize;
    bool m_bFlowSet;
    bool m_bHasPreferred;
    int m_nAnimationSupport;
    int m_nAnimation;
    FGUI::LAYOUT_FLOW m_eFlow;
    FGUI::DIMENSION m_dmPreferred;
    std::shared_ptr<FGUI::CWidgets> m_pParentWidget;
    std::shared_ptr<FGUI::CWidgets> m_pMediumWidget;
    std::string m_strTooltip;
    std::string m_strTitle;
    FGUI::FONT m_anyFont;
    FGUI::FONT m_anyAlternativeFont;
    std::string m_strFontFamily;
    unsigned int m_uiFontSize;
    bool m_bFontBold;
    int m_iFontFlags;
    FGUI::DIMENSION m_dmSize;
    FGUI::POINT m_ptPosition;
  };

} // namespace FGUI

#endif // FGUI_WIDGETS_HH