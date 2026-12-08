module;

#include <memory>

export module sctl.screens:add_filter;

import sctl.wfp;

namespace sctl::screens
{
   auto add_filter(std::shared_ptr<wfp::session> const &session) -> void;
}