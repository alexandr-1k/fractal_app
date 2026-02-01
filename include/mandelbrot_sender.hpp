#pragma once

#include "mandelbrot_fractal_utils.hpp"
#include "types_sfml.hpp"

#include <print>
#include <stdexec/execution.hpp>
using namespace std::chrono_literals;
namespace ex = stdexec;

namespace mandelbrot {

static auto MakeComputeSender(RenderSettings settings, ViewPort viewport) {
    static AvrTimeCounter time_counter;

    auto calc_sender = ex::then([=]() -> std::unique_ptr<FrameBuffer> {
        time_counter.Start();

        auto fb = std::make_unique<FrameBuffer>(FrameBuffer::Make(settings.width, settings.height));

        for (std::uint32_t py = 0; py < settings.height; ++py) {
            for (std::uint32_t px = 0; px < settings.width; ++px) {
                auto compl_val = Pixel2DToComplex(px, py, viewport, settings.width, settings.height);

                std::uint32_t iterations =
                    CalculateIterationsForPoint(compl_val, settings.max_iterations, settings.escape_radius);

                auto color = IterationsToColor(iterations, settings.max_iterations);
                fb->rgba[4 * (py * settings.width + px) + 0] = color.r;  // R
                fb->rgba[4 * (py * settings.width + px) + 1] = color.g;  // G
                fb->rgba[4 * (py * settings.width + px) + 2] = color.b;  // B
                fb->rgba[4 * (py * settings.width + px) + 3] = 255;      // A
            }
        }

        return fb;
    });

    return ex::just() | calc_sender | ex::then([](std::unique_ptr<FrameBuffer> fb) {
               time_counter.End();
               if (time_counter.Count() % 10 == 0) {
                   std::println("\nAverage compute time: {} ms over {} frames", time_counter.GetAvr(),
                                time_counter.Count());
               }
               return fb;
           });
}

}  // namespace mandelbrot
