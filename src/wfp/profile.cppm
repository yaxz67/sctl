module;

// clang-format off
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <glaze/json.hpp>
// clang-format on

export module sctl.wfp:profile;

import :filter;

export namespace sctl::wfp
{
   class session;

   class profile
   {
      std::weak_ptr<session> session{};
      std::string name{};
      std::vector<filter> filters{};
      std::vector<std::uint64_t> native_filters{};

      profile(std::weak_ptr<class session> session, std::string name, std::vector<filter> filters)
         : session(std::move(session)), name(std::move(name)), filters(std::move(filters))
      {}

      auto find_filter(std::string const &filter_name) -> decltype(filters)::iterator;
     public:
      profile() = default;

      [[nodiscard]] static auto create(std::weak_ptr<class session> session, std::string const &name, std::vector<filter> filters)
         -> std::expected<std::shared_ptr<profile>, std::string>;

      [[nodiscard]] auto add_filter(filter filter) -> std::optional<std::string>;
      [[nodiscard]] auto get_filters() const -> std::vector<filter> { return filters; }
      [[nodiscard]] auto remove_filter(std::string const &filter_name) -> std::optional<std::string>;

      [[nodiscard]] auto get_name() const { return name; }

      [[nodiscard]] auto enable() -> std::optional<std::string>;
      [[nodiscard]] auto disable() -> std::optional<std::string>;
      [[nodiscard]] auto enabled() -> bool { return !native_filters.empty(); }

      friend class session;
      friend struct glz::meta<profile>;
   };
}

template <>
struct glz::meta<sctl::wfp::profile>
{
   using T = sctl::wfp::profile;

   static constexpr auto value = object(&T::name, &T::filters);
};