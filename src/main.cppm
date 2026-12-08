module;

#include <filesystem>
#include <fstream>
#include <print>

export module sctl;

import sctl.screens;
import sctl.wfp;

static constexpr auto SETTINGS_FILE = "sctl.json";

extern "C++" auto main() -> int
{
   std::shared_ptr<sctl::wfp::session> session;

   if (std::filesystem::exists(SETTINGS_FILE)) {
      std::ifstream rstream(SETTINGS_FILE);
      if (!rstream) {
         std::println("Не удалось открыть файл '{}'", SETTINGS_FILE);
         return EXIT_FAILURE;
      }
      std::string content, line;
      while (std::getline(rstream, line)) content.append(line).append("\n");
      if (auto const maybe_error = sctl::wfp::session::from_json(content); !maybe_error) {
         std::println("Не удалось загрузить сессию: {}", maybe_error.error());
         return EXIT_FAILURE;
      } else
         session = *maybe_error;
   } else {
      if (auto const maybe_error = sctl::wfp::session::create(); !maybe_error) {
         std::println("Не удалось создать сессию: {}", maybe_error.error());
         return EXIT_FAILURE;
      } else
         session = *maybe_error;
   }

   sctl::screens::select_profile(session);

   if (auto const maybe_error = session->to_json(); !maybe_error) {
      std::println("Не удалось сериализовать сессию: {}", maybe_error.error());
      return EXIT_FAILURE;
   } else {
      std::ofstream wstream(SETTINGS_FILE);
      if (!wstream) {
         std::println("Не удалось открыть файл '{}'", SETTINGS_FILE);
         return EXIT_FAILURE;
      }
      wstream << *maybe_error;
   }
   return 0;
}