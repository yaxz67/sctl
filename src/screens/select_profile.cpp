module;

#include <memory>
#include <string>
#include <vector>

module sctl.screens;

import :config;
import sctl.wfp;

auto sctl::screens::create_profile(std::shared_ptr<wfp::session> const &session) -> void
{
   bool to_profile_selection{};
   std::string new_profile_name{}, error_window_text{};

   auto screen = ftxui::ScreenInteractive::Fullscreen();

   auto const input_profile_name =
      ftxui::Input(&new_profile_name, "Имя профиля") | ftxui::size(ftxui::WidthOrHeight::HEIGHT, ftxui::Constraint::EQUAL, 10);

   auto create_profile_button =
      ftxui::Button(
         "Создать",
         [&] {
            if (auto const maybe_error = session->create_profile(new_profile_name, std::vector<wfp::filter>{}); !maybe_error) return;
            static_cast<void>(session->select_profile(new_profile_name));
            to_profile_selection = true;
            screen.Exit();
         },
         config::get_button_option()
      ) |
      ftxui::size(ftxui::WidthOrHeight::HEIGHT, ftxui::Constraint::EQUAL, 7);

   auto const interactive_elements = ftxui::Container::Vertical({
      input_profile_name,
      create_profile_button,
   });

   auto const component = ftxui::Renderer(interactive_elements, [&] {
      return ftxui::window(
         ftxui::text(" Создайте профиль "),
         ftxui::vbox({
            input_profile_name->Render(),
            ftxui::separator(),
            create_profile_button->Render(),
         })
      );
   });

   screen.Loop(component);

   if (to_profile_selection) select_profile(session);
}

auto sctl::screens::select_profile(std::shared_ptr<wfp::session> const &session) -> void
{
   bool to_settings{}, to_profile_creation{};
   std::uint32_t selected_profile_item{};

   auto screen = ftxui::ScreenInteractive::Fullscreen();

   auto const profiles = session->get_profiles();
   if (profiles.empty()) return create_profile(session);

   auto const create_new_profile_button =
      ftxui::Button(
         "Создать новый",
         [&] {
            to_profile_creation = true;
            screen.Exit();
         },
         config::get_button_option()
      ) |
      ftxui::flex;

   auto const select_profile_button =
      ftxui::Button(
         "Выбрать",
         [&] {
            to_settings = true;
            screen.Exit();
         },
         config::get_button_option()
      ) |
      ftxui::flex;

   auto const exit_button = ftxui::Button("Выйти", [&] { screen.Exit(); }, config::get_button_option()) | ftxui::flex;

   auto buttons = ftxui::Container::Horizontal({create_new_profile_button, select_profile_button, exit_button});

   auto const menu = ftxui::Make<widgets::scrollable_menu<std::shared_ptr<wfp::profile>>>(
      true,
      config::max_menu_elements,
      [&](auto const &profile) { return ftxui::text(profile->get_name()); },
      profiles,
      &selected_profile_item
   );

   auto const interactive_elements = ftxui::Container::Vertical({
      menu,
      buttons,
   });

   auto const component = ftxui::Renderer(interactive_elements, [&] {
      return ftxui::window(
         ftxui::text(" Выберите профиль "),
         ftxui::vbox({
            menu->Render(),
            ftxui::separator(),
            ftxui::hbox({
               create_new_profile_button->Render(),
               ftxui::separator(),
               select_profile_button->Render(),
               ftxui::separator(),
               exit_button->Render(),
            }),
         })
      );
   });

   screen.Loop(component);

   if (to_settings) {
      auto const profile = std::next(profiles.begin(), selected_profile_item);
      if (profile == profiles.end()) return;
      static_cast<void>(session->select_profile((*profile)->get_name()));
      profile_settings(session);
   }

   if (to_profile_creation) create_profile(session);
}
