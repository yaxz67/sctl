module;

#include <format>
#include <string>

module sctl.screens;

import ftxui;

import :config;
import sctl.wfp;

auto sctl::screens::profile_settings(std::shared_ptr<wfp::session> const &session) -> void
{
   auto screen = ftxui::ScreenInteractive::Fullscreen();

   std::uint32_t selected_filter{};
   bool to_profile_selection{}, to_filter_creation{}, show_error{};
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

   std::string change_profile_enabled_button_label = session->selected_profile()->enabled() ? "Выключить" : "Включить";
   auto const change_profile_enabled_button =
      ftxui::Button(
         &change_profile_enabled_button_label,
         [&] {
            if (session->selected_profile()->enabled()) {
               if (auto const maybe_error = session->selected_profile()->disable(); maybe_error) {
                  error_message = std::format("Не удалось выключить профиль: {}", *maybe_error);
                  show_error = true;
                  return;
               }
               change_profile_enabled_button_label = "Включить";
               return;
            }

            if (auto const maybe_error = session->selected_profile()->enable(); maybe_error) {
               error_message = std::format("Не удалось включить профиль: {}", *maybe_error);
               show_error = true;
               return;
            }

            if (session->selected_profile()->enabled()) change_profile_enabled_button_label = "Выключить";
         },
         config::get_button_option()
      ) |
      config::get_flex();

   auto const back_button =
      ftxui::Button(
         "Назад",
         [&] {
            to_profile_selection = true;
            screen.Exit();
         },
         config::get_button_option()
      ) |
      config::get_flex();

   auto const delete_profile_button =
      ftxui::Button(
         "Удалить профиль",
         [&] {
            if (auto const maybe_error = session->selected_profile()->disable(); maybe_error) {
               error_message = std::format("Не удалось выключить профиль перед удалением: {}", *maybe_error);
               show_error = true;
               return;
            }

            if (auto const maybe_error = session->remove_profile(session->selected_profile()->get_name()); maybe_error) {
               error_message = std::format("Не удалось удалить профиль: {}", *maybe_error);
               show_error = true;
               return;
            }

            to_profile_selection = true;
            screen.Exit();
         },
         config::get_button_option()
      ) |
      config::get_flex();

   auto const add_filter_button =
      ftxui::Button(
         "Добавить фильтр",
         [&] {
            to_filter_creation = true;
            screen.Exit();
         },
         config::get_button_option()
      ) |
      config::get_flex();

   auto const delete_filter_button = ftxui::Button("Удалить фильтр", [&] {
      auto filters = session->selected_profile()->get_filters();

      if (filters.empty()) return;
      auto const filter = std::next(filters.begin(), selected_filter);
      if (filter == filters.end()) return;

      if (auto const maybe_error = session->selected_profile()->remove_filter(filter->name)) {
         error_message = std::format("Не удалось удалить фильтр: {}", *maybe_error);
         show_error = true;
      }
   });

   auto const filters_menu = ftxui::Make<widgets::scrollable_menu<wfp::filter>>(
      true,
      config::max_menu_elements,
      [&](auto const &filter) { return ftxui::text(filter.name); },
      session->selected_profile()->get_filters(),
      &selected_filter
   );

   auto const buttons = ftxui::Container::Vertical({
      change_profile_enabled_button,
      add_filter_button,
      delete_filter_button,
      delete_profile_button,
      back_button,
   });

   auto const interactive_elements = ftxui::Container::Horizontal({
      filters_menu,
      buttons,
   });

   auto const component = ftxui::Renderer(interactive_elements, [&] {
      return ftxui::window(
         ftxui::text(" Хз, настройте профиль "),
         ftxui::vbox(
            {ftxui::vbox({
                ftxui::text(session->selected_profile()->get_name()) | ftxui::bold,
                ftxui::separator(),
                ftxui::text(std::to_string(session->selected_profile()->get_filters().size()) + " фильтр(-ов)"),
                ftxui::separator(),
                ftxui::text(session->selected_profile()->enabled() ? "Работает" : "Не работает") | ftxui::bold,
                ftxui::separator(),
             }),
               ftxui::separator() | ftxui::bold,
               ftxui::hbox({filters_menu->Render() | config::get_flex(), buttons->Render() | config::get_flex()})}
         )
      );
   }) | ftxui::Modal(error_modal, &show_error);

   screen.Loop(component);

   if (to_profile_selection) select_profile(session);
   if (to_filter_creation) add_filter(session);
}