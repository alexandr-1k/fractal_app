#pragma once

#include <SFML/Graphics.hpp>
#include <cstdio>
#include <stdexec/execution.hpp>

#include "types_core.hpp"
#include <print>

namespace ex = stdexec;

class SfmlEventHandler {
public:
    using sender_concept = STDEXEC::sender_t;
    template <typename Receiver>
    struct OperationState {
        Receiver receiver_;
        sf::RenderWindow &window_;
        RenderSettings render_settings_;
        AppState &state_;

        static constexpr float ZOOM_INTERVAL_MS = 100.0f;

        template <typename R>
        explicit OperationState(R &&r, sf::RenderWindow &window, RenderSettings render_settings, AppState &state)
            : receiver_{std::forward<R>(r)}, window_{window}, render_settings_{render_settings}, state_{state} {}

        void start() noexcept {
            try {
                HandleEvents();
                HandleAutoZoom();
                if (state_.need_rerender) {
                    state_.need_rerender = false;
                    ex::set_value(std::move(receiver_));
                    return;
                }
                ex::set_stopped(std::move(receiver_));
            } catch (...) {
                ex::set_error(std::move(receiver_), std::current_exception());
                std::print("Event Handler encountered an error.\n");
            }
        }

    private:
        void HandleEvents() {
            sf::Event event;
            while (window_.pollEvent(event)) {
                switch (event.type) {
                case sf::Event::Closed:
                    state_.should_exit = true;
                    break;

                case sf::Event::KeyPressed:
                    HandleKeyPress(event.key);
                    break;
                case sf::Event::MouseButtonPressed:
                    HandleMousePress(event.mouseButton);
                    break;
                case sf::Event::MouseButtonReleased:
                    HandleMouseRelease(event.mouseButton);
                    break;

                default:
                    break;
                }
            }
        }

        void HandleKeyPress(const sf::Event::KeyEvent &key) {
            if (key.code == sf::Keyboard::X) {
                state_.auto_zoom_enabled = !state_.auto_zoom_enabled;
                std::println("Auto Zoom: {}", state_.auto_zoom_enabled ? "Enabled" : "Disabled");
            } else if (key.code == sf::Keyboard::C) {
                state_.viewport = AppState::INITIAL_VIEWPORT;
                state_.need_rerender = true;
                state_.auto_zoom_enabled = false;
                std::println("Viewport reset to initial.");
            }
        }

        void HandleMousePress(const sf::Event::MouseButtonEvent &mouse) {
            if (mouse.button == sf::Mouse::Left) {
                state_.left_mouse_pressed = true;
                ZoomToPoint(mouse.x, mouse.y, true);
                state_.need_rerender = true;
                std::println("Zoomed In at ({}, {})", mouse.x, mouse.y);
            } else if (mouse.button == sf::Mouse::Right) {
                state_.right_mouse_pressed = true;
                ZoomToPoint(mouse.x, mouse.y, false);
                state_.need_rerender = true;
                std::println("Zoomed Out at ({}, {})", mouse.x, mouse.y);
            }
        }

        void HandleMouseRelease(const sf::Event::MouseButtonEvent &mouse) {
            if (mouse.button == sf::Mouse::Left) {
                state_.left_mouse_pressed = false;
            } else if (mouse.button == sf::Mouse::Right) {
                state_.right_mouse_pressed = false;
            }
        }

        void HandleAutoZoom() {
            if (state_.auto_zoom_enabled) {
                auto now = state_.zoom_clock.getElapsedTime();
                if (now.asMilliseconds() >= ZOOM_INTERVAL_MS) {
                    auto x_pixel = static_cast<int>(
                        ((AppState::AUTO_ZOOM_TARGET_X - state_.viewport.x_min) / state_.viewport.width()) *
                        render_settings_.width);
                    auto y_pixel = static_cast<int>(
                        ((AppState::AUTO_ZOOM_TARGET_Y - state_.viewport.y_min) / state_.viewport.height()) *
                        render_settings_.height);

                    ZoomToPoint(x_pixel, y_pixel, true, 0.7);
                    state_.zoom_clock.restart();
                }
            }
        }

        void ZoomToPoint(int pixel_x, int pixel_y, bool zoom_in, double factor = 0.8) {
            const double target_x = state_.viewport.x_min +
                                    (static_cast<double>(pixel_x) / render_settings_.width) * state_.viewport.width();
            const double target_y = state_.viewport.y_min +
                                    (static_cast<double>(pixel_y) / render_settings_.height) * state_.viewport.height();

            const double zoom_factor = zoom_in ? factor : (1.0 / factor);
            const double new_width = state_.viewport.width() * zoom_factor;
            const double new_height = state_.viewport.height() * zoom_factor;

            state_.viewport.x_min = target_x - (target_x - state_.viewport.x_min) * zoom_factor;
            state_.viewport.x_max = state_.viewport.x_min + new_width;
            state_.viewport.y_min = target_y - (target_y - state_.viewport.y_min) * zoom_factor;
            state_.viewport.y_max = state_.viewport.y_min + new_height;

            state_.need_rerender = true;
        }
    };

    sf::RenderWindow &window_;
    RenderSettings render_settings_;
    AppState &state_;

    SfmlEventHandler(sf::RenderWindow &window, RenderSettings render_settings, AppState &state)
        : window_{window}, render_settings_{render_settings}, state_{state} {}

    using completion_signatures =
        ex::completion_signatures<ex::set_value_t(), ex::set_error_t(std::exception_ptr), ex::set_stopped_t()>;

    template <typename Receiver>
    auto connect(Receiver &&receiver) -> OperationState<std::decay_t<Receiver>> {
        using R = std::decay_t<Receiver>;
        return OperationState<R>{std::forward<Receiver>(receiver), window_, render_settings_, state_};
    }
};
