// Don't modify, generated file from fonte/data/widgets/font_popup.xml

#pragma once

#include "app/find_widget.h"
#include "app/load_widget.h"
#include "ui/ui.h"

namespace app {
namespace gen {

  class FontPopup : public ui::VBox {
  public:
    FontPopup() {
      app::load_widget("font_popup.xml", "font_popup", this);
      app::finder(this)
        >> "view" >> m_view
        >> "load_font" >> m_loadFont
      ;
    }

    ui::View* view() const { return m_view; }
    ui::Button* loadFont() const { return m_loadFont; }

  private:
    ui::View* m_view;
    ui::Button* m_loadFont;
  };

} // namespace gen
} // namespace app
