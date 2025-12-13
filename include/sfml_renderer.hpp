#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>
#include <ranges>
#include <stdexec/execution.hpp>

#include "types.hpp"

class SFMLRender {
public:
    template <typename Receiver>
    struct OperationState {
        using operation_state_concept = stdexec::operation_state_t;

        Receiver receiver_;
        RenderResult render_result_;
        sf::Image& image_;
        sf::Texture& texture_;
        sf::Sprite& sprite_;
        sf::RenderWindow& window_;
        RenderSettings render_settings_;

        void start() & noexcept {
            try {
                exec();
            } catch (...) {
                stdexec::set_error(std::move(receiver_), std::current_exception());
            }
        }

    private:
        void exec() {
            if (!render_result_.color_data.empty()) {
                for (const auto& [row_index, row_data] : std::views::enumerate(render_result_.color_data)) {
                    for (const auto& [col_index, color] : std::views::enumerate(row_data)) {
                        image_.setPixel(row_index, col_index, sf::Color{color.r, color.g, color.b});
                    }
                }
                texture_.update(image_);
                sprite_.setTexture(texture_);
            }
            window_.clear();
            window_.draw(sprite_);
            window_.display();
            stdexec::set_value(std::move(receiver_));
        }
    };

    using sender_concept = stdexec::sender_t;

    // clang-format off
    using completion_signatures = stdexec::completion_signatures<
            stdexec::set_value_t(),
            stdexec::set_error_t(std::exception_ptr),
            stdexec::set_stopped_t()
        >;
    // clang-format on

    RenderResult render_result_;
    sf::Image& image_;
    sf::Texture& texture_;
    sf::Sprite& sprite_;
    sf::RenderWindow& window_;
    RenderSettings render_settings_;

    SFMLRender(RenderResult render_result, sf::Image& image, sf::Texture& texture, sf::Sprite& sprite,
               sf::RenderWindow& window, RenderSettings render_settings)
        : render_result_(render_result), image_{image}, texture_{texture}, sprite_{sprite}, window_{window},
          render_settings_{render_settings} {}

    template <typename Receiver>
    auto connect(Receiver&& receiver) const {
        return OperationState<std::decay_t<Receiver>>{std::forward<Receiver>(receiver),
                                                      std::move(render_result_),
                                                      image_,
                                                      texture_,
                                                      sprite_,
                                                      window_,
                                                      render_settings_};
    }
};
