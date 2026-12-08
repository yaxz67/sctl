module;

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <functional>
#include <ranges>
#include <string>

export module sctl.widgets.scrollable_menu;

import ftxui;

export namespace sctl::widgets
{
   template <class TElement>
   class scrollable_menu : public ftxui::ComponentBase
   {
      using item_render_callback_t = std::function<ftxui::Element(TElement const &)>;

      bool with_scroll_counter;

      std::uint32_t* selected_ext;

      std::atomic_uint32_t max_elements, current_start = 0, selected = 0;
      std::optional<std::atomic_uint32_t> under_cursor;
      item_render_callback_t item_render_callback;
      std::vector<TElement> items;

      ftxui::Box box;
      std::vector<ftxui::Box> childs_boxes;

      auto sync_selected() const
      {
         if (selected_ext) *selected_ext = selected;
      }

      auto scroll_up()
      {
         if (current_start <= 0) return false;
         --current_start;
         return true;
      }

      auto scroll_down()
      {
         if (current_start + 1 + max_elements > items.size()) return false;
         ++current_start;
         return true;
      }

      auto select_next() -> void
      {
         if (selected + 1 == current_start + max_elements) {
            if (scroll_down()) select_next();
         } else
            ++selected;
         sync_selected();
      }

      auto select_prev() -> void
      {
         if (selected == current_start) {
            if (scroll_up()) select_prev();
         } else
            --selected;
         sync_selected();
      }
     public:
      bool OnEvent(ftxui::Event event) override
      {
         if (event.is_mouse() && box.Contain(event.mouse().x, event.mouse().y)) {
            auto element =
               std::ranges::find_if(childs_boxes, [&](ftxui::Box const &box) { return box.Contain(event.mouse().x, event.mouse().y); });

            if (element == childs_boxes.end()) {
               under_cursor = std::nullopt;
               return true;
            }

            under_cursor = std::distance(childs_boxes.begin(), element);

            if (event.mouse().button == ftxui::Mouse::WheelUp) select_prev();
            if (event.mouse().button == ftxui::Mouse::WheelDown && box.Contain(event.mouse().x, event.mouse().y)) select_next();
            if (event.mouse().button == ftxui::Mouse::Left) {
               TakeFocus();
               selected = std::distance(childs_boxes.begin(), element);
               sync_selected();
            }
         }

         if (event == ftxui::Event::ArrowUp && Focused()) {
            select_prev();
            return true;
         }
         if (event == ftxui::Event::ArrowDown && Focused()) {
            select_next();
            return true;
         }

         return false;
      }

      bool Focusable() const override { return true; }

      ftxui::Element OnRender() override
      {
         std::ranges::fill(childs_boxes, ftxui::Box{.x_min = 0, .x_max = -1, .y_min = 0, .y_max = -1});
         ftxui::Elements list;
         auto total = 0;
         for (auto i = current_start.load(); i < items.size() && total < max_elements; ++i, ++total) {
            auto element = item_render_callback(items[i]);
            if (i == selected)
               list.emplace_back(element | ftxui::inverted | ftxui::reflect(childs_boxes[i]));
            else if (under_cursor && i == *under_cursor)
               list.emplace_back(element | ftxui::dim | ftxui::reflect(childs_boxes[i]));
            else
               list.emplace_back(element | ftxui::reflect(childs_boxes[i]));
         }
         if (with_scroll_counter) {
            return ftxui::window(
               ftxui::text(
                  " " + std::to_string(items.size() > 0 ? selected + 1 : selected.load()) + "/" + std::to_string(items.size()) + " "
               ),
               ftxui::vbox(list) | ::ftxui::reflect(box)
            );
         }
         return ftxui::vbox(list) | ::ftxui::reflect(box);
      }

      scrollable_menu(
         bool const with_scroll_counter,
         std::uint32_t const max_elements,
         item_render_callback_t item_render_callback,
         std::vector<TElement> items,
         std::uint32_t* selected_var
      )
         : with_scroll_counter(with_scroll_counter),
           selected_ext(selected_var),
           item_render_callback(std::move(item_render_callback)),
           items(std::move(items))
      {
         if (max_elements > this->items.size())
            this->max_elements = this->items.size();
         else
            this->max_elements = max_elements;
         childs_boxes.resize(this->items.size());
      }

      auto get_selected_item() { return items[selected]; }
   };
}