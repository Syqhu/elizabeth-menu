// GifIcon.cpp - decode an embedded animated GIF into D3D11 textures and pick the
// current frame by elapsed time. Uses stb_image's stbi_load_gif_from_memory.
#include "GifIcon.h"
#include <Windows.h>
#include <cstring>
#include <vector>
#include <cstdint>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_GIF
#define STBI_NO_STDIO
#include "stb_image.h"
#include <cstdio>

static void GLog(const char* msg) {
    char path[MAX_PATH];
    DWORD n = GetTempPathA(MAX_PATH, path);
    if (n == 0 || n > MAX_PATH) return;
    strcat_s(path, "p5r_gif.txt");
    FILE* f = nullptr;
    fopen_s(&f, path, "a");
    if (f) { fprintf(f, "%s\n", msg); fclose(f); }
}

namespace {
    struct Frame {
        ID3D11ShaderResourceView* srv = nullptr;
        int delayMs = 100;   // frame display time
    };
    std::vector<Frame> g_frames;
    int        g_w = 0, g_h = 0;
    bool       g_loaded = false;
    LARGE_INTEGER g_freq{};
    LARGE_INTEGER g_start{};

    // Create an RGBA8 texture + SRV from raw pixels.
    ID3D11ShaderResourceView* MakeTexture(ID3D11Device* dev, const unsigned char* rgba, int w, int h) {
        D3D11_TEXTURE2D_DESC td{};
        td.Width = w; td.Height = h; td.MipLevels = 1; td.ArraySize = 1;
        td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        td.SampleDesc.Count = 1;
        td.Usage = D3D11_USAGE_IMMUTABLE;
        td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA sd{};
        sd.pSysMem = rgba;
        sd.SysMemPitch = w * 4;

        ID3D11Texture2D* tex = nullptr;
        if (FAILED(dev->CreateTexture2D(&td, &sd, &tex)) || !tex) return nullptr;

        D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Format = td.Format;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        sv.Texture2D.MipLevels = 1;

        ID3D11ShaderResourceView* srv = nullptr;
        dev->CreateShaderResourceView(tex, &sv, &srv);
        tex->Release();
        return srv;
    }
}

bool GifIcon_LoadFromResource(ID3D11Device* device, int resId) {
    if (g_loaded) return true;
    if (!device) return false;

    // Find the embedded RCDATA resource.
    HMODULE self = nullptr;
    GetModuleHandleExA(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCSTR)&GifIcon_LoadFromResource, &self);

    char buf[128];
    sprintf_s(buf, "self=%p resId=%d", (void*)self, resId); GLog(buf);
    HRSRC hRes = FindResourceW(self, MAKEINTRESOURCEW(resId), (LPCWSTR)RT_RCDATA);
    if (!hRes) { GLog("FindResource FAILED"); return false; }
    GLog("FindResource OK");
    HGLOBAL hMem = LoadResource(self, hRes);
    if (!hMem) { GLog("LoadResource FAILED"); return false; }
    DWORD   size = SizeofResource(self, hRes);
    void*   data = LockResource(hMem);
    if (!data || size == 0) { GLog("LockResource FAILED"); return false; }
    sprintf_s(buf, "resource size=%lu", size); GLog(buf);

    // Decode all GIF frames: z = frame count, delays[i] = ms for frame i.
    int* delays = nullptr;
    int  z = 0, comp = 0;
    unsigned char* pixels = stbi_load_gif_from_memory(
        (const stbi_uc*)data, (int)size, &delays, &g_w, &g_h, &z, &comp, 4);
    if (!pixels || z <= 0) { GLog("stbi decode FAILED"); if (pixels) stbi_image_free(pixels); return false; }
    sprintf_s(buf, "decoded %dx%d frames=%d", g_w, g_h, z); GLog(buf);

    const size_t frameBytes = (size_t)g_w * g_h * 4;
    g_frames.reserve(z);
    for (int i = 0; i < z; ++i) {
        Frame f;
        f.srv = MakeTexture(device, pixels + frameBytes * i, g_w, g_h);
        f.delayMs = (delays && delays[i] > 0) ? delays[i] : 100;
        g_frames.push_back(f);
    }
    stbi_image_free(pixels);
    if (delays) STBI_FREE(delays);

    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_start);
    g_loaded = !g_frames.empty();
    GLog(g_loaded ? "GIF LOADED OK" : "no frames");
    return g_loaded;
}

ID3D11ShaderResourceView* GifIcon_CurrentFrame(int* outW, int* outH) {
    if (!g_loaded || g_frames.empty()) return nullptr;
    if (outW) *outW = g_w;
    if (outH) *outH = g_h;

    // Total loop duration.
    long long total = 0;
    for (auto& f : g_frames) total += f.delayMs;
    if (total <= 0) total = 100;

    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    long long elapsedMs = (now.QuadPart - g_start.QuadPart) * 1000 / g_freq.QuadPart;
    long long t = elapsedMs % total;

    long long acc = 0;
    for (auto& f : g_frames) {
        acc += f.delayMs;
        if (t < acc) return f.srv;
    }
    return g_frames.back().srv;
}

bool GifIcon_IsLoaded() { return g_loaded; }

void GifIcon_Release() {
    for (auto& f : g_frames) if (f.srv) f.srv->Release();
    g_frames.clear();
    g_loaded = false;
}
