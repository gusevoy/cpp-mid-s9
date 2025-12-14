#pragma once

#include <any>
#include <memory>

#include "mandelbrot_renderer.hpp"
#include "stdexec/__detail/__let.hpp"
#include "types.hpp"

template <std::invocable F>
struct OpStateConnector {
    F f_;

    static_assert(std::is_nothrow_move_constructible_v<F>, "Function object must have nothrowable move ctor");
    explicit OpStateConnector(F f) noexcept : f_((F&&)f) {}

    operator std::invoke_result_t<F>() && { return ((F&&)f_)(); }
};

template <size_t ThreadPoolSize, typename RenderResult>
using RenderAsyncSender = decltype(std::declval<MandelbrotRenderer>().template RenderAsync<ThreadPoolSize>(
    std::declval<mandelbrot::ViewPort>(), std::declval<RenderSettings>()));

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
            if (!state_.need_rerender) {
                stdexec::set_value(std::move(receiver_), RenderResult{});
                return;
            }
            state_.need_rerender = false;
            auto scheduler = stdexec::get_scheduler(stdexec::get_env(receiver_));
            auto sender = renderer_.template RenderAsync<THREAD_POOL_SIZE>(state_.viewport, render_settings_) |
                          stdexec::continues_on(scheduler);
            auto op = stdexec::connect(std::move(sender), std::move(receiver_));
            stdexec::start(op);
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
        return OperationState<std::decay_t<Receiver>>{.receiver_ = std::forward<Receiver>(receiver),
                                                      .state_ = state_,
                                                      .render_settings_ = render_settings_,
                                                      .renderer_ = renderer_};
    }

private:
    RenderSettings render_settings_;
    MandelbrotRenderer& renderer_;
    AppState& state_;
};
