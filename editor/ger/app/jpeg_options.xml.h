// Don't modify, generated file from fonte/data/widgets/jpeg_options.xml

#pragma once

#include "app/find_widget.h"
#include "app/load_widget.h"
#include "ui/ui.h"

namespace app {
namespace gen {

  class JpegOptions : public ui::Window {
  public:
    JpegOptions() : ui::Window(ui::Window::WithTitleBar) {
      app::load_widget("jpeg_options.xml", "jpeg_options", this);
      app::finder(this)
        >> "quality" >> m_quality
        >> "ok" >> m_ok
      ;
    }

    ui::Slider* quality() const { return m_quality; }
    ui::Button* ok() const { return m_ok; }

  private:
    ui::Slider* m_quality;
    ui::Button* m_ok;
  };

} // namespace gen
} // namespace app
