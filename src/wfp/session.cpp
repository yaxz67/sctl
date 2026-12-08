module;

// clang-format off
#include <windows.h>
#include <fwpmu.h>

#include <algorithm>
#include <expected>
#include <filesystem>
#include <ranges>
#include <memory>
#include <string>

#include <glaze/json.hpp>
// clang-format on

module sctl.wfp;

import :filter;
import :profile;
import :utils;

template <>
struct glz::meta<sctl::wfp::session>
{
   using T = sctl::wfp::session;

   static constexpr auto value = glz::custom<&T::glz_read_profiles, &T::glz_write_profiles>;
};

sctl::wfp::session::session(void* engine, profiles_sequence_t profiles) : engine(engine), profiles(std::move(profiles)) {}

auto sctl::wfp::session::from_json(std::string const &content) -> std::expected<std::shared_ptr<session>, std::string>
{
   if (auto const maybe_error = glz::read_json<session>(content); !maybe_error)
      return std::unexpected("Ошибка десериализации JSON: " + glz::format_error(maybe_error.error()));
   else {
      if (auto const maybe_error2 = create(); !maybe_error)
         return std::unexpected(maybe_error2.error());
      else {
         (*maybe_error2)->profiles = maybe_error->profiles;
         for (auto &profile : (*maybe_error2)->profiles) {
            profile->session = (*maybe_error2)->shared_from_this();
         }
         return *maybe_error2;
      }
   }
}

auto sctl::wfp::session::create() -> std::expected<std::shared_ptr<session>, std::string>
{
   void* engine{};

   FWPM_SESSION0 wfp_session{};
   wfp_session.displayData.name = const_cast<wchar_t*>(L"StudentControl");
   wfp_session.flags = FWPM_SESSION_FLAG_DYNAMIC;

   if (auto const maybe_error = FwpmEngineOpen0(nullptr, RPC_C_AUTHN_DEFAULT, nullptr, &wfp_session, &engine); maybe_error != ERROR_SUCCESS)
      return std::unexpected(utils::get_error_description(maybe_error));

   return std::make_shared<session>(session(engine, {}));
}

auto sctl::wfp::session::at_profile_raw(std::string const &profile_name) -> profiles_sequence_t::iterator
{
   auto maybe_profile = std::ranges::find_if(profiles, [&](auto const &profile) { return profile->get_name() == profile_name; });

   if (maybe_profile == profiles.end()) return profiles.end();
   return maybe_profile;
}

auto sctl::wfp::session::at_profile(std::string const &profile_name) -> std::expected<std::shared_ptr<profile>, std::string>
{
   if (auto maybe_profile = at_profile_raw(profile_name); maybe_profile == profiles.end())
      return std::unexpected("Профиль с таким именем не найден.");
   else
      return *maybe_profile;
}

auto sctl::wfp::session::select_profile(std::string const &profile_name) -> std::optional<std::string>
{
   if (auto const maybe_profile = at_profile(profile_name); !maybe_profile)
      return "Профиль с таким именем не найден.";
   else
      current_profile = *maybe_profile;
   return std::nullopt;
}

auto sctl::wfp::session::remove_profile(std::string const &profile_name) -> std::optional<std::string>
{
   if (auto maybe_profile = at_profile_raw(profile_name); maybe_profile == profiles.end())
      return "Профиль с таким именем не найден.";
   else
      profiles.erase(maybe_profile);
   return std::nullopt;
}

auto sctl::wfp::session::to_json() -> std::expected<std::string, std::string>
{
   if (auto const maybe_error = glz::write<glz::opts{.prettify = true}>(*this); !maybe_error)
      return std::unexpected(glz::format_error(maybe_error.error()));
   else
      return *maybe_error;
}
