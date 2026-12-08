module;

#include <memory>

export module sctl.screens:profile_settings;

import sctl.wfp;

namespace sctl::screens
{
   auto profile_settings(std::shared_ptr<wfp::session> const &session) -> void;
}