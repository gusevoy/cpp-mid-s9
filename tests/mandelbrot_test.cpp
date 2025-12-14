#include <gtest/gtest.h>

#include "mandelbrot.hpp"
#include "mandelbrot_renderer.hpp"
#include "mandelbrot_sender.hpp"
#include "stdexec/__detail/__let.hpp"
#include "types.hpp"

class MandelbrotTest : public ::testing::Test {
protected:
    RenderSettings render_settings_ = RenderSettings{200, 100};
};

TEST_F(MandelbrotTest, MandelbrotSender) {
    auto result = stdexec::sync_wait(MandelbrotSender{
        mandelbrot::ViewPort{}, render_settings_, PixelRegion{0, render_settings_.height, 0, render_settings_.width}});
    ASSERT_TRUE(result.has_value());
    auto [pixel_matrix] = result.value();
    EXPECT_EQ(pixel_matrix.size(), render_settings_.height);
    EXPECT_EQ(pixel_matrix[0].size(), render_settings_.width);
}

TEST_F(MandelbrotTest, MandelbrotRenderer) {
    auto renderer = MandelbrotRenderer{4};
    auto sender = renderer.template RenderAsync<4>(mandelbrot::ViewPort{}, render_settings_);
    auto result = stdexec::sync_wait(std::move(sender));
    ASSERT_TRUE(result.has_value());
    auto [render_result] = result.value();
    EXPECT_EQ(render_result.color_data.size(), render_settings_.height);
    EXPECT_EQ(render_result.color_data[0].size(), render_settings_.width);
}

TEST_F(MandelbrotTest, render_pipeline) {
    auto renderer = MandelbrotRenderer{4};
    auto state = AppState{.need_rerender = false};
    auto pipeline = CalculateMandelbrotAsyncSender{state, render_settings_, renderer};
    auto result = stdexec::sync_wait(std::move(pipeline));
    ASSERT_TRUE(result.has_value());
    auto [render_result] = result.value();
    EXPECT_TRUE(render_result.color_data.empty());
    EXPECT_FALSE(state.need_rerender);
}
