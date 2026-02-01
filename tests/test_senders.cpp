#include "mandelbrot_sender.hpp"
#include "sfml_display_sender.hpp"
#include "stdexec/__detail/__receivers.hpp"
#include "types_core.hpp"
#include <gtest/gtest.h>

struct ReceiverControlBlock {
    bool value_set_called = false;
    bool error_set_called = false;
    bool stopped_set_called = false;
};

struct test_receiver {
    using receiver_concept = stdexec::receiver_t;

    ReceiverControlBlock &control_block;
    test_receiver(ReceiverControlBlock &cb) : control_block(cb) {}

    template <class... _As>
    void set_value(_As &&...) noexcept {
        control_block.value_set_called = true;
    }

    void set_error(std::exception_ptr) noexcept { control_block.error_set_called = true; }

    void set_stopped() noexcept { control_block.stopped_set_called = true; }

    [[nodiscard]]
    auto get_env() const & noexcept {
        return stdexec::prop{ex::get_stop_token, stdexec::never_stop_token{}};
    }
};

TEST(ComputeSenderTest, SimplePointConversion) {
    ViewPort vp{-2.0, 1.0, -1.5, 1.5};
    auto c = mandelbrot::Pixel2DToComplex(400, 300, vp, 800, 600);
    EXPECT_NEAR(c.real(), -0.5, 1e-5);
    EXPECT_NEAR(c.imag(), 0.0, 1e-5);
}

TEST(ComputeSenderTest, SimpleColorMapping) {
    auto color = mandelbrot::IterationsToColor(50, 100);
    EXPECT_EQ(color.r, 0);
    EXPECT_EQ(color.g, 255);
    EXPECT_EQ(color.b, 255);
}

TEST(ComputeSenderTest, MaxIterationsColor) {
    auto color = mandelbrot::IterationsToColor(100, 100);
    EXPECT_EQ(color.r, 0);
    EXPECT_EQ(color.g, 0);
    EXPECT_EQ(color.b, 0);
}

TEST(ComputeSenderTest, SenderDoesNotThrow) {
    auto sender = mandelbrot::MakeComputeSender({4, 4, 100, 2.0}, {-2.5, 1.5, -2.0, 2.0});

    ReceiverControlBlock control_block;
    test_receiver receiver(control_block);
    auto op_state = ex::connect(sender, receiver);
    stdexec::start(op_state);

    EXPECT_TRUE(control_block.value_set_called);
    EXPECT_FALSE(control_block.error_set_called);
    EXPECT_FALSE(control_block.stopped_set_called);
}

TEST(SfmlDisplaySenderTest, SenderDoesNotThrow) {
    SfmlState st{{.width = 4, .height = 4, .max_iterations = 100, .escape_radius = 2.0}};
    st.texture.create(4, 4);
    st.sprite.setTexture(st.texture);

    FrameBuffer fb = FrameBuffer::Make(4, 4);
    auto sender = ex::just(&fb) | render::MakeSfmlDisplaySender(st);

    ReceiverControlBlock control_block;
    test_receiver receiver(control_block);
    auto op_state = ex::connect(sender, receiver);
    stdexec::start(op_state);

    EXPECT_TRUE(control_block.value_set_called);
    EXPECT_FALSE(control_block.error_set_called);
    EXPECT_FALSE(control_block.stopped_set_called);
}