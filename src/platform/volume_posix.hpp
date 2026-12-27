#pragma once

// Linux: wpctl (PipeWire), tanpa shell.

#include "platform/process.hpp"

#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace volume {

inline const char* const kSink = "@DEFAULT_AUDIO_SINK@";

inline bool available() { return program_exists("wpctl"); }

// "Volume: 0.45 [MUTED]". Dibaca sebagai angka bulat agar tidak bergantung locale.
inline State get() {
    const CaptureResult r = run_capture({"wpctl", "get-volume", kSink});
    int whole = 0, frac = 0;
    if (r.exit_code != 0 || std::sscanf(r.out.c_str(), "Volume: %d.%2d", &whole, &frac) != 2) {
        throw std::runtime_error("Gagal membaca volume (wpctl).");
    }
    return {whole * 100 + frac, r.out.find("[MUTED]") != std::string::npos};
}

inline void run(const char* action, const std::string& value) {
    if (run_and_wait({"wpctl", action, kSink, value}) != 0) {
        throw std::runtime_error("Gagal mengatur volume (wpctl).");
    }
}

inline void set_percent(int p) { run("set-volume", std::to_string(p) + "%"); }
inline void set_mute(bool on) { run("set-mute", on ? "1" : "0"); }

}  // namespace volume