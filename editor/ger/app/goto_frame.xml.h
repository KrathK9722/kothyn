// Don't modify, generated file from fonte/data/widgets/goto_frame.xml

#pragma once

#include "app/find_widget.h"
#include "app/load_widget.h"
#include "ui/ui.h"

namespace app {
namespace gen {

  class GotoFrame : public ui::Window {
  public:
    GotoFrame() : ui::Window(ui::Window::WithTitleBar) {
      app::load_widget("goto_frame.xml", "goto_frame", this);
      app::finder(this)
        >> "frame" >> m_frame
        >> "ok" >> m_ok
      ;
    }

    ui::Entry* frame() const { return m_frame; }
    ui::Button* ok() const { return m_ok; }

  private:
    ui::Entry* m_frame;
    ui::Button* m_ok;
  };

} // namespace gen
} // namespace app
