module;

#include <cstdint>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <vector>

module sctl.screens;

import ftxui;

import :config;
import sctl.wfp;

constexpr auto CONDITION_APP_ID = "Приложение", CONDITION_IP_ADDR = "IP адрес", CONDITION_PROTO = "Протокол";

constexpr auto PROTO_TCP = "TCP", PROTO_UDP = "UDP";

constexpr auto IPADDR_DEFINITE = "Конкретный", IPADDR_SUBNET = "Подсеть";

auto sctl::screens::add_filter(std::shared_ptr<wfp::session> const &session) -> void
{
   auto screen = ftxui::ScreenInteractive::Fullscreen();

   bool show_error{};
   std::string error_message{};

   auto const error_modal_ok_button = ftxui::Button("Бывает", [&] { show_error = false; }, config::get_button_option());

   auto const error_modal = ftxui::Renderer(error_modal_ok_button, [&] {
      return ftxui::window(
         ftxui::text("Ошибочка"),
         ftxui::vbox({
            ftxui::text(error_message) | ftxui::bold | ftxui::color(ftxui::Color::RedLight),
            ftxui::separator(),
            error_modal_ok_button->Render(),
         })
      );
   });

   std::string filter_name{};
   auto const input_filter_name = ftxui::Input(&filter_name, "Название фильтра");

   int filter_condition_type{};
   auto const selection_filter_condition_type = ftxui::Dropdown(
      std::vector<std::string>{
         CONDITION_APP_ID,
         CONDITION_IP_ADDR,
         CONDITION_PROTO,
      },
      &filter_condition_type
   );

   int ip_address_type{};
   auto selection_ip_address_type = ftxui::Dropdown(std::vector<std::string>{IPADDR_DEFINITE, IPADDR_SUBNET}, &ip_address_type);

   std::string path_to_executable{};
   auto const input_app_executable = ftxui::Input(&path_to_executable, "Путь к программе");

   std::string ip_address{};
   auto input_ip_address = ftxui::Input(&ip_address, "IP адрес");

   std::string mask{};
   auto input_mask = ftxui::Input(&mask, "Маска");

   int protocol{};
   auto selection_protocol = ftxui::Dropdown(std::vector<std::string>{PROTO_TCP, PROTO_UDP}, &protocol);

   auto button_create = ftxui::Button(
      "Создать",
      [&] {
         if (filter_name.empty()) {
            error_message = "Имя фильтра не может быть пустым";
            show_error = true;
            return;
         }

         auto filter = wfp::filter{};
         filter.name = filter_name;

         if (filter_condition_type == 0) {
            if (!std::filesystem::exists(path_to_executable)) {
               error_message = std::format("Файл '{}' не найден", path_to_executable);
               show_error = true;
               return;
            }

            filter.by = wfp::filter_condition_type::app_id;
            filter.condition = wfp::filter_condition_app_id{.path = path_to_executable};
         } else if (filter_condition_type == 1) {
            if (!wfp::utils::is_ip_address_valid(ip_address)) {
               error_message = "IP адрес введён неверно";
               show_error = true;
               return;
            }

            if (!mask.empty() && !wfp::utils::is_ip_address_valid(mask)) {
               error_message = "Маска введена неверно";
               show_error = true;
               return;
            }

            filter.by = wfp::filter_condition_type::ip_address;
            filter.condition = wfp::filter_condition_ip_address{
               .ip_address = ip_address,
               // todo: add IPv6 support ig
               .version = wfp::filter_condition_ip_address::v4,
               .mask = mask.empty() ? std::nullopt : std::optional(mask),
            };
         } else {
            filter.by = wfp::filter_condition_type::protocol;
            filter.condition = wfp::filter_condition_protocol{
               .protocol = protocol == 0 ? wfp::filter_condition_protocol::tcp : wfp::filter_condition_protocol::udp,
            };
         }

         if (auto const maybe_error = session->selected_profile()->add_filter(filter); maybe_error) {
            error_message = std::format("Не удалось создать фильтр: {}", *maybe_error);
            show_error = true;
            return;
         }

         screen.Exit();
      },
      config::get_button_option()
   );
   button_create = button_create | config::get_flex();

   auto additional_inputs = ftxui::Container::Tab(
      {
         input_app_executable,
         ftxui::Container::Vertical({
            input_ip_address,
            ftxui::Renderer([] { return ftxui::separator(); }),
            selection_ip_address_type,
            ftxui::Maybe(ftxui::Renderer([] { return ftxui::separator(); }), [&] { return ip_address_type == 1; }),
            ftxui::Maybe(input_mask, [&] { return ip_address_type == 1; }),
         }),
         selection_protocol,
      },
      &filter_condition_type
   );

   auto interactive_elements = ftxui::Container::Vertical({
      input_filter_name,
      selection_filter_condition_type,
      additional_inputs,
      button_create,
   });

   auto const component = ftxui::Renderer(interactive_elements, [&] {
      return ftxui::window(
         ftxui::text(" Создайте фильтр "),
         ftxui::vbox({
            input_filter_name->Render(),
            ftxui::separator(),
            selection_filter_condition_type->Render(),
            ftxui::separator(),
            additional_inputs->Render(),
            ftxui::separator(),
            button_create->Render(),
         })
      );
   }) | ftxui::Modal(error_modal, &show_error);

   screen.Loop(component);
   profile_settings(session);
}