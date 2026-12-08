module;

#include <memory>

export module sctl.screens:select_profile;

import ftxui;

import sctl.widgets.scrollable_menu;
import sctl.wfp;

namespace sctl::screens
{
   auto create_profile(std::shared_ptr<wfp::session> const &session) -> void;
   export auto select_profile(std::shared_ptr<wfp::session> const &session) -> void;
}