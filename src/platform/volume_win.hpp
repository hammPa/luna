#pragma once

// Windows: Core Audio (IAudioEndpointVolume).

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>

#include <stdexcept>

namespace volume {

inline bool available() { return true; }

// Buka endpoint, jalankan fn, lalu lepaskan. COM diinisialisasi per pemanggilan
// karena tool berjalan di thread kerja.
template <class Fn>
void with_endpoint(Fn fn) {
    // GUID ditulis sendiri supaya tidak perlu pustaka tambahan saat link.
    static const GUID kEnumeratorClass = {0xBCDE0395, 0xE52F, 0x467C,
        {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
    static const GUID kEnumerator = {0xA95664D2, 0x9614, 0x4F35,
        {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
    static const GUID kEndpointVolume = {0x5CDF2C82, 0x841E, 0x4546,
        {0x97, 0x22, 0x0C, 0xF7, 0x40, 0x78, 0x22, 0x9A}};

    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* list = nullptr;
    IMMDevice* device = nullptr;
    IAudioEndpointVolume* end = nullptr;

    HRESULT hr = CoCreateInstance(kEnumeratorClass, nullptr, CLSCTX_ALL, kEnumerator,
                                  reinterpret_cast<void**>(&list));
    if (SUCCEEDED(hr)) hr = list->GetDefaultAudioEndpoint(eRender, eMultimedia, &device);
    if (SUCCEEDED(hr)) {
        hr = device->Activate(kEndpointVolume, CLSCTX_ALL, nullptr,
                              reinterpret_cast<void**>(&end));
    }
    if (SUCCEEDED(hr)) hr = fn(*end);

    if (end) end->Release();
    if (device) device->Release();
    if (list) list->Release();
    if (SUCCEEDED(init)) CoUninitialize();
    if (FAILED(hr)) throw std::runtime_error("Gagal mengakses volume (tidak ada perangkat audio?).");
}

inline State get() {
    float level = 0;
    BOOL muted = FALSE;
    with_endpoint([&](IAudioEndpointVolume& v) {
        const HRESULT hr = v.GetMasterVolumeLevelScalar(&level);
        return FAILED(hr) ? hr : v.GetMute(&muted);
    });
    return {static_cast<int>(level * 100.0f + 0.5f), muted != FALSE};
}

inline void set_percent(int p) {
    with_endpoint([p](IAudioEndpointVolume& v) {
        return v.SetMasterVolumeLevelScalar(static_cast<float>(p) / 100.0f, nullptr);
    });
}

inline void set_mute(bool on) {
    with_endpoint([on](IAudioEndpointVolume& v) { return v.SetMute(on ? TRUE : FALSE, nullptr); });
}

}  // namespace volume