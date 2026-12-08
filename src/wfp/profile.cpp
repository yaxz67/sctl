module;

// clang-format off
#include <windows.h>
#include <fwpmu.h>
// clang-format on

#include <algorithm>
#include <expected>
#include <glaze/glaze.hpp>
#include <memory>
#include <string>
#include <vector>

module sctl.wfp;

import :utils;

auto sctl::wfp::profile::create(std::weak_ptr<class session> session, std::string const &name, std::vector<filter> filters)
   -> std::expected<std::shared_ptr<profile>, std::string>
{
   if (!session.lock()) return std::unexpected("Невалидная сессия.");
   return std::make_shared<profile>(profile(std::move(session), name, std::move(filters)));
}

auto sctl::wfp::profile::find_filter(std::string const &filter_name) -> decltype(filters)::iterator
{
   return std::ranges::find_if(filters, [&](auto const &filter) { return filter.name == filter_name; });
}

auto sctl::wfp::profile::remove_filter(std::string const &filter_name) -> std::optional<std::string>
{
   auto const maybe_filter = find_filter(filter_name);
   if (maybe_filter == filters.end()) return "Фильтр с таким именем не найден.";
   filters.erase(maybe_filter);
   return std::nullopt;
}

auto sctl::wfp::profile::add_filter(filter filter) -> std::optional<std::string>
{
   if (auto const maybe_filter = find_filter(filter.name); maybe_filter != filters.end()) return "Фильтр с таким именем уже существует.";
   filters.emplace_back(std::move(filter));
   return std::nullopt;
}

auto sctl::wfp::profile::enable() -> std::optional<std::string>
{
   auto parent = session.lock();

   if (!parent) return "(profile::enable)Некорректный родитель(session.lock == nullptr)";
   if (filters.empty()) return "Фильтров нет";

   for (auto const &filter : filters) {
      if (auto const maybe_error = filter.register_native_filter(parent->engine); !maybe_error)
         return maybe_error.error();
      else
         native_filters.push_back(*maybe_error);
   }
   return std::nullopt;
}

auto sctl::wfp::profile::disable() -> std::optional<std::string>
{
   auto const session = this->session.lock();

   for (auto const &native_filter : native_filters) {
      if (auto const maybe_error = FwpmFilterDeleteById0(session->engine, native_filter); maybe_error != ERROR_SUCCESS)
         return utils::get_error_description(maybe_error);
   }
   native_filters.clear();
   return std::nullopt;
}