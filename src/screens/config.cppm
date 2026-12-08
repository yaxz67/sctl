module;

#include <atomic>

export module sctl.screens:config;

import ftxui;

namespace sctl::screens::config
{
   export constexpr bool animated_buttons = false, flex = true;
   export constexpr std::uint32_t max_menu_elements = 10;

   auto get_button_option() -> ftxui::ButtonOption
   {
      if constexpr (animated_buttons)
         return ftxui::ButtonOption::Animated();
      else
         return ftxui::ButtonOption::Border();
   }

   auto get_flex() -> ftxui::Decorator
   {
      if constexpr (flex)
         return ftxui::flex;
      else
         return ftxui::notflex;
   }
}