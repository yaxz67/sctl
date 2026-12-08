module;

// clang-format off
#include <ws2tcpip.h>
#include <windows.h>
// clang-format on

#include <string>

export module sctl.wfp:utils;

export namespace sctl::wfp::utils
{
   auto utf8_to_utf16(std::string const &utf8_string) -> std::wstring
   {
      if (utf8_string.empty()) return {};

      int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8_string.data(), static_cast<int>(utf8_string.size()), nullptr, 0);

      if (size == 0) return {};

      std::wstring result(size, L'\0');
      int written =
         MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8_string.data(), static_cast<int>(utf8_string.size()), result.data(), size);

      if (written == 0) return {};
      return result;
   }

   auto utf16_to_utf8(std::wstring const &utf16_string) -> std::string
   {
      if (utf16_string.empty()) return {};

      int size = WideCharToMultiByte(
         CP_UTF8,
         WC_ERR_INVALID_CHARS,
         utf16_string.data(),
         static_cast<int>(utf16_string.size()),
         nullptr,
         0,
         nullptr,
         nullptr
      );

      if (size == 0) return {};

      std::string result(size, '\0');
      int written = WideCharToMultiByte(
         CP_UTF8,
         WC_ERR_INVALID_CHARS,
         utf16_string.data(),
         static_cast<int>(utf16_string.size()),
         result.data(),
         size,
         nullptr,
         nullptr
      );

      if (written == 0) return {};

      return result;
   }

   inline auto get_error_description(DWORD error_code) -> std::string
   {
      if (error_code == 0) return "";

      LPWSTR buffer = nullptr;
      DWORD size = FormatMessageW(
         FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
         nullptr,
         error_code,
         MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
         reinterpret_cast<LPWSTR>(&buffer),
         0,
         nullptr
      );

      std::wstring message;
      if (size > 0 && buffer != nullptr) {
         message.assign(buffer, size);
         LocalFree(buffer);
      }
      return utf16_to_utf8(message);
   }

   auto is_ip_address_valid(std::string const &ip_address) -> bool
   {
      IN_ADDR stub{};
      auto const utf16_ip_address = utf8_to_utf16(ip_address);
      return InetPtonW(AF_INET, utf16_ip_address.c_str(), &stub) == 1;
   }
}