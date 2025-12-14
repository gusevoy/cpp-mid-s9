#pragma once

#include "mandelbrot_renderer.hpp"

class CalculateMandelbrotAsyncSender {
public:
    template <typename Receiver>
    struct OperationState {
        using operation_state_concept = stdexec::operation_state_t;

        Receiver receiver_;
        AppState& state_;
        RenderSettings render_settings_;
        MandelbrotRenderer& renderer_;

        void start() & noexcept {
            try {
                exec();
            } catch (...) {
                stdexec::set_error(std::move(receiver_), std::current_exception());
            }
        }

    private:
        void exec() {
            if (state_.need_rerender) {
                state_.need_rerender = false;

                auto scheduler = stdexec::get_scheduler(stdexec::get_env(receiver_));
                auto sender = renderer_.template RenderAsync<THREAD_POOL_SIZE>(state_.viewport, render_settings_) |
                              stdexec::continues_on(scheduler);
                auto op = stdexec::connect(std::move(sender), std::move(receiver_));
                stdexec::start(op);
            } else {
                stdexec::set_value(std::move(receiver_), RenderResult{});
            }
        }
    };

    using sender_concept = stdexec::sender_t;
    // clang-format off
    using completion_signatures = stdexec::completion_signatures<
        stdexec::set_value_t(RenderResult),
        stdexec::set_error_t(std::exception_ptr),
        stdexec::set_stopped_t()
    >;
    // clang-format on

    explicit CalculateMandelbrotAsyncSender(AppState& state, RenderSettings render_settings,
                                            MandelbrotRenderer& renderer)
        : state_(state), render_settings_{render_settings}, renderer_{renderer} {}

    template <typename Receiver>
    auto connect(Receiver&& receiver) {
        return OperationState<std::decay_t<Receiver>>{std::forward<Receiver>(receiver), state_, render_settings_,
                                                      renderer_};
    }

private:
    RenderSettings render_settings_;
    MandelbrotRenderer& renderer_;
    AppState& state_;
};
