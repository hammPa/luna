#pragma once

// Volume output utama. Antarmuka tiap implementasi (namespace volume):
//   bool available();
//   State get();                 // lempar std::runtime_error bila gagal
//   void set_percent(int p);     // 0..100
//   void set_mute(bool on);

namespace volume {
struct State {
    int percent;
    bool muted;
};
}  // namespace volume

#ifdef _WIN32
#include "platform/volume_win.hpp"
#else
#include "platform/volume_posix.hpp"
#endif