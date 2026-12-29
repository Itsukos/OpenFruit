#include "audio.h"
#include "../machine/machine.h"
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <algorithm>
#include <string>
namespace {
// Written out, because not every compiler for Windows has these in its libraries.
constexpr GUID ENUMERATOR = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } }, I_ENUMERATOR = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } },
    I_CLIENT = { 0x1CB9AD4C, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } }, I_RENDER = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };
template <class T> void drop(T *&t) { if (t) t->Release(); t = nullptr; }
}
struct Audio::Parts {
    IMMDeviceEnumerator *all = nullptr; IAudioClient *client = nullptr; IAudioRenderClient *out = nullptr; UINT32 room = 0; std::wstring name; ULONGLONG looked = 0;
    void close() { if (client) client->Stop(); drop(out); drop(client); room = 0; }
    std::wstring normal() {                                                             // which output Windows uses now
        IMMDevice *d = nullptr; LPWSTR id = nullptr; std::wstring s; if (all && SUCCEEDED(all->GetDefaultAudioEndpoint(eRender, eConsole, &d)) && SUCCEEDED(d->GetId(&id))) s = id;
        CoTaskMemFree(id); drop(d); return s;
    }
};
Audio::Audio() : p(std::make_unique<Parts>()) {}
Audio::~Audio() { p->close(); drop(p->all); }
bool Audio::open() {
    ULONGLONG now = GetTickCount64(); if (p->looked && now - p->looked < 2000) return p->out;
    p->looked = now; if (!p->all && FAILED(CoCreateInstance(ENUMERATOR, nullptr, CLSCTX_ALL, I_ENUMERATOR, (void **)&p->all))) return false;
    std::wstring name = p->normal(); if (p->out && name == p->name) return true;
    p->close(); p->name = name; IMMDevice *d = nullptr; if (FAILED(p->all->GetDefaultAudioEndpoint(eRender, eConsole, &d))) return false;
    WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = SOUND_RATE; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = SOUND_RATE * 2;
    constexpr DWORD convert = 0x80000000 | 0x08000000;                                  // Windows converts it to what the output wants, with its good filter
    bool good = SUCCEEDED(d->Activate(I_CLIENT, CLSCTX_ALL, nullptr, (void **)&p->client)) && SUCCEEDED(p->client->Initialize(AUDCLNT_SHAREMODE_SHARED, convert, 2000000 /* 0.2 seconds */, 0, &f, nullptr))
        && SUCCEEDED(p->client->GetBufferSize(&p->room)) && SUCCEEDED(p->client->GetService(I_RENDER, (void **)&p->out)) && SUCCEEDED(p->client->Start());
    drop(d); if (!good) p->close();
    return good;
}
int Audio::waiting() { UINT32 n = 0; if (!p->out) return -1; if (FAILED(p->client->GetCurrentPadding(&n))) { p->close(); p->looked = 0; return -1; } return (int)n; }
void Audio::write(const int16_t *samples, int count, float volume) {
    int used = waiting(); if (used < 0) return;
    count = std::min(count, (int)p->room - used); BYTE *to = nullptr; if (count <= 0 || FAILED(p->out->GetBuffer((UINT32)count, &to))) return;
    for (int i = 0; i < count; i++) ((int16_t *)to)[i] = (int16_t)std::clamp(samples[i] * volume, -32768.f, 32767.f);
    p->out->ReleaseBuffer((UINT32)count, 0);
}
