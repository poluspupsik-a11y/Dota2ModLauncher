// texture.hpp - image loading through Windows Imaging Component.
#pragma once

#include <windows.h>
#include <d3d11.h>

#include <string>

struct Texture
{
    ID3D11ShaderResourceView* view = nullptr;
    int width = 0;
    int height = 0;
};

// Decodes any WIC supported format (PNG, JPEG, BMP, GIF, TIFF, ICO) into a
// GPU texture owned by the caller. Release it with Texture::view->Release().
Texture LoadTexture(ID3D11Device* device, const std::wstring& file);

void ReleaseTexture(Texture& texture);

// Loads an image from the clipboard (Win+Shift+S and PrtSc both land there).
bool LoadClipboardImage(const std::wstring& targetFile);
