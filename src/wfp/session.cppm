module;

// clang-format off
#include <expected>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <glaze/json.hpp>
// clang-format on

export module sctl.wfp:session;

import :profile;

export namespace sctl::wfp
{
   class session : public std::enable_shared_from_this<session>
   {
      using profiles_sequence_t = std::vector<std::shared_ptr<profile>>;

      void* engine{};

      profiles_sequence_t profiles{};
      profiles_sequence_t::value_type current_profile{};

      auto glz_read_profiles(profiles_sequence_t const &profiles) { this->profiles = std::move(profiles); }
      auto glz_write_profiles() -> profiles_sequence_t { return profiles; }

      session(void* engine, profiles_sequence_t profiles);

      auto at_profile_raw(std::string const &profile_name) -> profiles_sequence_t::iterator;
     public:
      session() = default;

      [[nodiscard]] static auto from_json(std::string const &json) -> std::expected<std::shared_ptr<session>, std::string>;
      [[nodiscard]] auto to_json() -> std::expected<std::string, std::string>;

      [[nodiscard]] static auto create() -> std::expected<std::shared_ptr<session>, std::string>;

      [[nodiscard]] auto at_profile(std::string const &profile_name) -> std::expected<std::shared_ptr<profile>, std::string>;
      [[nodiscard]] auto select_profile(std::string const &profile_name) -> std::optional<std::string>;
      [[nodiscard]] auto selected_profile() -> std::shared_ptr<profile> { return current_profile; }

      [[nodiscard]] auto get_profiles() const -> profiles_sequence_t { return profiles; }
      [[nodiscard]] auto remove_profile(std::string const &profile_name) -> std::optional<std::string>;

      template <class... Args>
      auto create_profile(Args &&... args) -> std::expected<std::shared_ptr<profile>, std::string>
      {
         if (auto const maybe_error = profile::create(weak_from_this(), std::forward<Args>(args)...); !maybe_error)
            return std::unexpected(maybe_error.error());
         else {
            profiles.emplace_back(*maybe_error);
            return *maybe_error;
         }
      }

      friend class profile;
      friend struct glz::meta<session>;
   };
}