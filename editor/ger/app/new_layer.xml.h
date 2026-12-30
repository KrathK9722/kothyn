// Don't modify, generated file from fonte/data/widgets/new_layer.xml

#pragma once

#include "app/find_widget.h"
#include "app/load_widget.h"
#include "ui/ui.h"

namespace app {
namespace gen {

  class NewLayer : public ui::Window {
  public:
    NewLayer() : ui::Window(ui::Window::WithTitleBar) {
      app::load_widget("new_layer.xml", "new_layer", this);
      app::finder(this)
        >> "name" >> m_name
        >> "ok" >> m_ok
      ;
    }

    ui::Entry* name() const { return m_name; }
    ui::Button* ok() const { return m_ok; }

  private:
    ui::Entry* m_name;
    ui::Button* m_ok;
  };

} // namespace gen
} // namespace app
