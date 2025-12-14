#pragma once

#include <cstdint>
#include <exec/static_thread_pool.hpp>
#include <stdexec/execution.hpp>

#include "mandelbrot_fractal_utils.hpp"
#include "mandelbrot_sender.hpp"
#include "types.hpp"

class MandelbrotRenderer {
private:
    exec::static_thread_pool thread_pool_;

public:
    explicit MandelbrotRenderer(std::uint32_t num_threads = std::thread::hardware_concurrency())
        : thread_pool_{num_threads} {}

    template <size_t N>
        requires(N > 0)
    [[nodiscard]] auto RenderAsync(mandelbrot::ViewPort viewport, RenderSettings settings) {
        // const std::uint32_t rows_per_task = 0;
        // return /* Sender */;
        /*
        1. Разделите экран на N полос, чтобы каждый пиксель находился только в одной из N областей
        2. Запланируйте (schedule) выполнение MandelbrotSender сендера на thread_pool_
        3. Следующей операцией в цепочке сендеров необходимо реализовать преобразование полученного результата в
        двумерный массив цветов для заданной области пикселей
        4. Используйте техники fold-expr и раскрытие пачки параметров для объединения всех созданных сендеров в новом
        сендере stdexec::when_all
        5. После завершения выполнения stdexec::when_all - объедените результаты вычисления цветов на экране для каждого
        пикселя в структуру RenderResult

        Важно: функция RenderAsync должна лишь возвращать сендер, а его непосредственный запуск должен производиться в
        сенлдере CalculateMandelbrotAsyncSender
        */

        const std::uint32_t rows_per_task = settings.height / N;

        auto line_sender = [=, this](size_t i) {
            auto start_row = static_cast<uint32_t>(i * rows_per_task);
            auto height = rows_per_task;
            auto start_col = static_cast<uint32_t>(0u);
            auto width = settings.width;
            PixelRegion region{start_row, start_row + height, start_col, start_col + width};

            return stdexec::schedule(thread_pool_.get_scheduler()) |
                   stdexec::let_value([=]() { return MandelbrotSender{viewport, settings, region}; }) |
                   stdexec::then([=](PixelMatrix&& pixel_matrix) {
                       auto color_matrix =
                           ColorMatrix{height, std::vector<mandelbrot::RgbColor>(width, mandelbrot::RgbColors::BLACK)};
                       for (uint32_t y = 0; y < height; ++y) {
                           for (uint32_t x = 0; x < width; ++x) {
                               color_matrix[y][x] =
                                   mandelbrot::IterationsToColor(pixel_matrix[y][x], settings.max_iterations);
                           }
                       }
                       return std::make_pair(region, std::move(color_matrix));
                   });
        };

        auto all_lines_sender = [line_sender]<std::size_t... Is>(std::index_sequence<Is...>) {
            return stdexec::when_all(line_sender(Is)...);
        }(std::make_index_sequence<N>{});

        auto create_image_sender = stdexec::then([=](auto&&... lines) {
            const auto start_time = std::chrono::steady_clock::now();
            auto image = ColorMatrix{settings.height, std::vector<mandelbrot::RgbColor>(settings.width)};
            auto process_line = [&](const auto& line) {
                const auto& [region, color_matrix] = line;
                for (const auto& [y, color_row] : std::views::enumerate(color_matrix)) {
                    std::ranges::copy(color_row, image[region.start_row + y].begin());
                };
            };
            (process_line(lines), ...);

            const auto end_time = std::chrono::steady_clock::now();
            const auto render_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

            return RenderResult{{}, std::move(image), viewport, settings, render_time};
        });

        return all_lines_sender | create_image_sender;

        // return std::move(all_lines_sender) | stdexec::then([=](auto&&... lines) {
        //            const auto start_time = std::chrono::steady_clock::now();
        //            auto image = ColorMatrix{settings.height, std::vector<mandelbrot::RgbColor>(settings.width)};
        //            auto process_line = [&](const auto& line) {
        //                const auto& [region, color_matrix] = line;
        //                for (const auto& [y, color_row] : std::views::enumerate(color_matrix)) {
        //                    std::ranges::copy(color_row, image[region.start_row + y].begin());
        //                };
        //            };
        //            (process_line(lines), ...);

        //            const auto end_time = std::chrono::steady_clock::now();
        //            const auto render_time =
        //                std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

        //            return RenderResult{{},
        //                                .color_data = std::move(image),
        //                                .viewport = viewport,
        //                                .settings = settings,
        //                                .render_time = render_time};
        //        });
    }
};
