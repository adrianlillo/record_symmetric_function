// A progress bar on the terminal (/dev/tty), so that redirected output stays clean.
#pragma once
#include "common.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>

namespace records {

// h:mm:ss, or "--:--" for an unknown (negative) time.
inline std::string clock_string(double seconds) {
    if (!(seconds >= 0) || seconds > 1e7) return "--:--";
    const long t = long(seconds + 0.5);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%ld:%02ld:%02ld", t / 3600, t / 60 % 60, t % 60);
    return buf;
}

// Redraws one line per pass, once a second, from a background thread. done() is the number of
// items produced so far in the current pass, out of per_pass; it is called while the pass runs.
// Does nothing if not enabled or if /dev/tty cannot be opened.
class Progress {
public:
    Progress(u64 per_pass, std::function<u64()> done, bool enabled)
        : per_pass_(per_pass), done_(std::move(done)), tty_(enabled ? std::fopen("/dev/tty", "w") : nullptr) {}
    ~Progress() {
        finish();
        if (tty_) std::fclose(tty_);
    }

    // Starts drawing a pass, which is followed by `passes_left` more.
    void start(const std::string& label, int passes_left) {
        if (!tty_) return;
        drawer_ = std::jthread([this, label, passes_left](std::stop_token stop) {
            const auto t0 = std::chrono::steady_clock::now();
            while (!stop.stop_requested()) {
                const double f = std::min(1.0, double(done_()) / double(per_pass_));
                const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                const double pass = f > 0.01 ? elapsed / f : -1; // estimated length of a pass
                const double left = pass - elapsed;
                const int filled = int(f * WIDTH);
                std::fprintf(tty_, "\r%s [%s%s] %5.1f%%  elapsed %s  ETA pass %s  ETA run %s ",
                             label.c_str(), std::string(filled, '#').c_str(),
                             std::string(WIDTH - filled, '.').c_str(), 100 * f, clock_string(elapsed).c_str(),
                             clock_string(left).c_str(), clock_string(left + passes_left * pass).c_str());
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
    u64 per_pass_;
    std::function<u64()> done_;
    FILE* tty_;
    std::jthread drawer_;
};

} // namespace records
