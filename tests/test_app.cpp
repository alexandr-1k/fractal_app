#include <filesystem>
#include <gtest/gtest.h>
constexpr std::string_view bin_path = "../build/MandelbrotFractal";

TEST(IntegrationTest, RunApp) {
    // just check that the app starts and runs for a short period without crashing

    ASSERT_TRUE(std::filesystem::exists(bin_path));

    std::system("Xvfb :99 -screen 0 1024x768x24 &");
    std::this_thread::sleep_for(std::chrono::seconds(1));  // Wait for Xvfb to start

    // Set fake DISPLAY for the app
    setenv("DISPLAY", ":99", 1);

    // Fork to launch the application and get its PID
    pid_t app_pid = fork();
    ASSERT_NE(app_pid, -1) << "Failed to fork.";

    if (app_pid == 0) {
        // Child process: execute the app
        execl(bin_path.data(), bin_path.data(), nullptr);
        // If execl fails, exit
        std::exit(1);
    } else {
        // Parent process: wait a bit for app to start
        std::this_thread::sleep_for(std::chrono::seconds(3));

        // Simulate some user interactions
        std::system("xdotool mousemove 100 100 click 1");

        std::this_thread::sleep_for(std::chrono::seconds(2));

        // Check if app is still running
        int status;
        if (waitpid(app_pid, &status, WNOHANG) == 0) {
            // App is running, send SIGINT for graceful shutdown
            kill(app_pid, SIGINT);
            std::this_thread::sleep_for(std::chrono::seconds(2));

            // Check again
            if (waitpid(app_pid, &status, WNOHANG) == 0) {
                // Still running, send SIGTERM
                kill(app_pid, SIGTERM);
                std::this_thread::sleep_for(std::chrono::milliseconds(500));

                if (waitpid(app_pid, &status, WNOHANG) == 0) {
                    // Force kill
                    kill(app_pid, SIGKILL);
                    waitpid(app_pid, &status, 0);  // Wait for termination
                }
            }
        } else {
            FAIL() << "The application terminated unexpectedly.";
        }
    }
}