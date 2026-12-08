module;

// clang-format off
#include <ws2tcpip.h>
#include <windows.h>
#include <fwpmu.h>
// clang-format on

#include <expected>
#include <string>
#include <variant>

module sctl.wfp;

import :utils;

auto sctl::wfp::filter::register_native_filter(void* engine) const -> std::expected<std::uint64_t, std::string>
{
   auto const utf16_name = utils::utf8_to_utf16(name);

   FWPM_FILTER_CONDITION0 condition{};
   condition.matchType = FWP_MATCH_EQUAL;

   FWP_BYTE_BLOB* byte_blob{};
   FWP_V4_ADDR_AND_MASK addr_and_mask{};

   if (std::holds_alternative<filter_condition_app_id>(this->condition)) {
      auto const app_id = std::get<filter_condition_app_id>(this->condition);
      auto const utf16_path = utils::utf8_to_utf16(app_id.path);

      if (auto const maybe_error = FwpmGetAppIdFromFileName0(utf16_path.c_str(), &byte_blob); maybe_error != ERROR_SUCCESS)
         return std::unexpected(utils::get_error_description(maybe_error));

      condition.fieldKey = FWPM_CONDITION_ALE_APP_ID;
      condition.conditionValue.type = FWP_BYTE_BLOB_TYPE;
      condition.conditionValue.byteBlob = byte_blob;
   } else if (std::holds_alternative<filter_condition_protocol>(this->condition)) {
      condition.fieldKey = FWPM_CONDITION_IP_PROTOCOL;
      condition.conditionValue.type = FWP_UINT8;
      if (std::get<filter_condition_protocol>(this->condition).protocol == filter_condition_protocol::udp)
         condition.conditionValue.uint8 = IPPROTO_UDP;
      else
         condition.conditionValue.uint8 = IPPROTO_TCP;
   } else {
      auto const ip_addr_info = std::get<filter_condition_ip_address>(this->condition);
      auto const utf16_ip_addr = utils::utf8_to_utf16(ip_addr_info.ip_address);

      if (ip_addr_info.version == filter_condition_ip_address::v4) {
         condition.fieldKey = FWPM_CONDITION_IP_REMOTE_ADDRESS;

         IN_ADDR in_addr{}, in_mask{};
         InetPtonW(AF_INET, utf16_ip_addr.c_str(), &in_addr);

         if (!ip_addr_info.mask) {
            condition.conditionValue.type = FWP_UINT32;
            condition.conditionValue.uint32 = ntohl(in_addr.S_un.S_addr);
         } else {
            condition.conditionValue.type = FWP_V4_ADDR_MASK;

            auto const utf16_mask = utils::utf8_to_utf16(*ip_addr_info.mask);

            InetPtonW(AF_INET, utf16_mask.c_str(), &in_mask);

            addr_and_mask.addr = ntohl(in_addr.S_un.S_addr);
            addr_and_mask.mask = ntohl(in_mask.S_un.S_addr);

            condition.conditionValue.v4AddrMask = &addr_and_mask;
         }
      }
   }

   FWPM_FILTER0 filter{};
   filter.layerKey = FWPM_LAYER_ALE_AUTH_CONNECT_V4;
   filter.displayData.name = const_cast<wchar_t*>(utf16_name.c_str());
   filter.numFilterConditions = 1;
   filter.action.type = FWP_ACTION_BLOCK;
   filter.filterCondition = &condition;

   UINT64 id{};
   if (auto const maybe_error = FwpmFilterAdd0(engine, &filter, nullptr, &id);
      maybe_error != ERROR_SUCCESS && maybe_error != FWP_E_ALREADY_EXISTS) {
      if (std::holds_alternative<filter_condition_app_id>(this->condition)) FwpmFreeMemory0(reinterpret_cast<void**>(&byte_blob));

      return std::unexpected(utils::get_error_description(maybe_error));
   }

   if (std::holds_alternative<filter_condition_app_id>(this->condition)) FwpmFreeMemory0(reinterpret_cast<void**>(&byte_blob));

   return id;
}