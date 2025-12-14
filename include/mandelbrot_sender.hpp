#pragma once

#include <ranges>
#include <stdexec/execution.hpp>

#include "types.hpp"

template <typename Receiver>
struct MandelbrotOperationState {
    using operation_state_concept = stdexec::operation_state_t;

    Receiver receiver_;
    mandelbrot::ViewPort viewport_;
    RenderSettings settings_;
    PixelRegion region_;

    void start() & noexcept {
        try {
            exec();
        } catch (...) {
            stdexec::set_error(std::move(receiver_), std::current_exception());
        }
    }

private:
    void exec() {
        auto height = region_.end_row - region_.start_row;
        auto width = region_.end_col - region_.start_col;
        PixelMatrix matrix{height, std::vector<uint32_t>(width, 0)};

        for (uint32_t y = region_.start_row; y < region_.end_row; ++y) {
            for (uint32_t x = region_.start_col; x < region_.end_col; ++x) {
                auto value = mandelbrot::Pixel2DToComplex(x, y, viewport_, settings_.width, settings_.height);
                auto iterations_count =
                    mandelbrot::CalculateIterationsForPoint(value, settings_.max_iterations, settings_.escape_radius);
                matrix[y - region_.start_row][x - region_.start_col] = iterations_count;
            }
        }
        stdexec::set_value(std::move(receiver_), std::move(matrix));
    }
};

struct MandelbrotSender {
    using sender_concept = stdexec::sender_t;
    // clang-format off
    using completion_signatures = stdexec::completion_signatures<
            stdexec::set_value_t(PixelMatrix&&),
            stdexec::set_error_t(std::exception_ptr),
            stdexec::set_stopped_t()
        >;
    // clang-format on

    mandelbrot::ViewPort viewport_;
    RenderSettings settings_;
    PixelRegion region_;

    template <typename Receiver>
    auto connect(Receiver&& receiver) {
        return MandelbrotOperationState<std::decay_t<Receiver>>{std::forward<Receiver>(receiver), viewport_, settings_,
                                                                region_};
    }
};

[[nodiscard]] inline auto MakeMandelbrotSender(mandelbrot::ViewPort viewport, RenderSettings settings,
                                               PixelRegion region) {
    return MandelbrotSender{viewport, settings, region};
}
