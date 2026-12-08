module;

// clang-format off
#include <expected>
#include <optional>
#include <string>
#include <variant>

#include <glaze/json.hpp>
// clang-format on

export module sctl.wfp:filter;

export namespace sctl::wfp
{

   enum filter_condition_type {
      app_id,
      ip_address,
      protocol,
   };

   struct filter_condition_app_id
   {
      std::string path;
   };

   struct filter_condition_ip_address
   {
      enum ip { v4, v6 };

      std::string ip_address;
      ip version;
      std::optional<std::string> mask;
   };

   struct filter_condition_protocol
   {
      enum protocol {
         tcp,
         udp,
      };

      protocol protocol;
   };

   struct filter
   {
      using filter_condition = std::variant<filter_condition_app_id, filter_condition_ip_address, filter_condition_protocol>;

      std::string name;
      filter_condition_type by;
      filter_condition condition;

      [[nodiscard]] auto register_native_filter(void* engine) const -> std::expected<std::uint64_t, std::string>;
   };
}

template <>
struct glz::meta<sctl::wfp::filter_condition_type>
{
   using enum sctl::wfp::filter_condition_type;

   static constexpr auto value = enumerate("app", app_id, "ip", ip_address, "protocol", protocol);
};

template <>
struct glz::meta<enum sctl::wfp::filter_condition_protocol::protocol>
{
   // msvc does not understand `value` body without this intermediate alias
   using protocol_t = enum sctl::wfp::filter_condition_protocol::protocol;
   using enum protocol_t;

   static constexpr auto value = enumerate("tcp", tcp, "udp", udp);
};

template <>
struct glz::meta<sctl::wfp::filter_condition_ip_address::ip>
{
   using enum sctl::wfp::filter_condition_ip_address::ip;

   static constexpr auto value = enumerate("4", v4, "6", v6);
};