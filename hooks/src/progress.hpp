// A progress bar on the terminal (/dev/tty), so that redirected output stays clean. 
#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>

namespace hooks {

// h:mm:ss, or "--:--" for an unknown (negative) time.
inline std::string clock_string(double seconds) {
    if (!(seconds >= 0) || seconds > 1e7) return "--:--";
    const long t = long(seconds + 0.5);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%ld:%02ld:%02ld", t / 3600, t / 60 % 60, t % 60);
    return buf;
}

// Redraws one line a second from a background thread, which reads done() out of `total` while
// the step runs. The run's estimate assumes that the rest, `work_after` times this step, goes at
// the same speed. Does nothing if not enabled or if /dev/tty cannot be opened.
class Progress {
public:
    Progress(std::function<uint64_t()> done, bool enabled)
        : done_(std::move(done)), tty_(enabled ? std::fopen("/dev/tty", "w") : nullptr) {}
    ~Progress() {
        finish();
        if (tty_) std::fclose(tty_);
    }
    Progress(const Progress&) = delete; // the drawing thread points to this object
    Progress& operator=(const Progress&) = delete;

    bool active() const { return tty_ != nullptr; }

    void start(const std::string& label, uint64_t total, double work_after) {
        if (!tty_) return;
        finish();
        drawer_ = std::jthread([this, label, total, work_after](std::stop_token stop) {
            const auto t0 = std::chrono::steady_clock::now();
            while (!stop.stop_requested()) {
                const double f = std::min(1.0, double(done_()) / double(std::max<uint64_t>(total, 1)));
                const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                const double step = f > 0.01 ? elapsed / f : -1; // estimated length of the step
                const double left = step - elapsed;
                const int filled = int(f * WIDTH);
                std::fprintf(tty_, "\r%s [%s%s] %5.1f%%  elapsed %s  ETA order %s  ETA run %s ",
                             label.c_str(), std::string(filled, '#').c_str(),
                             std::string(WIDTH - filled, '.').c_str(), 100 * f, clock_string(elapsed).c_str(),
                             clock_string(left).c_str(), clock_string(left + work_after * step).c_str());
                std::fflush(tty_);
                for (int i = 0; i < 10 && !stop.stop_requested(); ++i)
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });
    }

    // Stops drawing and erases the line.
    void finish() {
        if (!drawer_.joinable()) return;
        drawer_.request_stop();
        drawer_.join();
        std::fprintf(tty_, "\r\033[K");
        std::fflush(tty_);
    }

private:
    static constexpr int WIDTH = 30;
    std::function<uint64_t()> done_;
    FILE* tty_;
    std::jthread drawer_;
};

} // namespace hooks
