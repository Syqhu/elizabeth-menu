// GifIcon.h - load an animated GIF (from an embedded Win32 resource) and draw it
// as an ImGui image. Frames are decoded once into D3D11 textures; the right frame
// is selected each Present by elapsed time.
#pragma once
#include <d3d11.h>

// Load the GIF embedded as RCDATA resource id `resId` in this module.
// Must be called once, after the D3D11 device is available.
bool GifIcon_LoadFromResource(ID3D11Device* device, int resId);

// Returns the current frame's shader resource view (advances by wall-clock time),
// or nullptr if not loaded. Also outputs the frame pixel size.
ID3D11ShaderResourceView* GifIcon_CurrentFrame(int* outW, int* outH);

// True if a GIF has been successfully loaded.
bool GifIcon_IsLoaded();

// Free all textures (call on unload).
void GifIcon_Release();
