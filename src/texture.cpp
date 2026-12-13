#include "texture.hpp"

#include <wincodec.h>

#include <vector>

namespace
{
template <typename T>
void SafeRelease(T*& pointer)
{
    if (pointer != nullptr)
    {
        pointer->Release();
        pointer = nullptr;
    }
}
} // namespace

Texture LoadTexture(ID3D11Device* device, const std::wstring& file)
{
    Texture texture;
    if (device == nullptr)
        return texture;

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool uninitialise = SUCCEEDED(comResult);

    IWICImagingFactory* factory = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;

    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateDecoderFromFilename(file.c_str(), nullptr, GENERIC_READ,
                                                     WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&converter)) &&
        SUCCEEDED(converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                        WICBitmapPaletteTypeCustom)))
    {
        UINT width = 0;
        UINT height = 0;
        if (SUCCEEDED(converter->GetSize(&width, &height)) && width > 0 && height > 0)
        {
            std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
            if (SUCCEEDED(converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data())))
            {
                D3D11_TEXTURE2D_DESC description{};
                description.Width = width;
                description.Height = height;
                description.MipLevels = 1;
                description.ArraySize = 1;
                description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                description.SampleDesc.Count = 1;
                description.Usage = D3D11_USAGE_DEFAULT;
                description.BindFlags = D3D11_BIND_SHADER_RESOURCE;

                D3D11_SUBRESOURCE_DATA data{};
                data.pSysMem = pixels.data();
                data.SysMemPitch = width * 4;

                ID3D11Texture2D* image = nullptr;
                if (SUCCEEDED(device->CreateTexture2D(&description, &data, &image)))
                {
                    D3D11_SHADER_RESOURCE_VIEW_DESC viewDescription{};
                    viewDescription.Format = description.Format;
                    viewDescription.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                    viewDescription.Texture2D.MipLevels = 1;
                    if (SUCCEEDED(device->CreateShaderResourceView(image, &viewDescription, &texture.view)))
                    {
                        texture.width = static_cast<int>(width);
                        texture.height = static_cast<int>(height);
                    }
                    image->Release();
                }
            }
        }
    }

    SafeRelease(converter);
    SafeRelease(frame);
    SafeRelease(decoder);
    SafeRelease(factory);
    if (uninitialise)
        CoUninitialize();
    return texture;
}

void ReleaseTexture(Texture& texture)
{
    SafeRelease(texture.view);
    texture.width = 0;
    texture.height = 0;
}

bool LoadClipboardImage(const std::wstring& targetFile)
{
    if (!OpenClipboard(nullptr))
        return false;

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool saved = false;

    IWICImagingFactory* factory = nullptr;
    IWICBitmap* bitmap = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frameEncoder = nullptr;
    IPropertyBag2* properties = nullptr;

    if (IsClipboardFormatAvailable(CF_BITMAP) || IsClipboardFormatAvailable(CF_DIBV5))
    {
        if (IsClipboardFormatAvailable(CF_BITMAP))
        {
            HBITMAP handle = static_cast<HBITMAP>(GetClipboardData(CF_BITMAP));
            if (handle != nullptr && SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                                                IID_PPV_ARGS(&factory))) &&
                SUCCEEDED(factory->CreateBitmapFromHBITMAP(handle, nullptr, WICBitmapIgnoreAlpha, &bitmap)) &&
                SUCCEEDED(factory->CreateStream(&stream)) &&
                SUCCEEDED(stream->InitializeFromFilename(targetFile.c_str(), GENERIC_WRITE)) &&
                SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
                SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
                SUCCEEDED(encoder->CreateNewFrame(&frameEncoder, &properties)) &&
                SUCCEEDED(frameEncoder->Initialize(properties)))
            {
                UINT width = 0;
                UINT height = 0;
                bitmap->GetSize(&width, &height);
                if (SUCCEEDED(frameEncoder->SetSize(width, height)))
                {
                    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
                    frameEncoder->SetPixelFormat(&format);
                    if (SUCCEEDED(frameEncoder->WriteSource(bitmap, nullptr)) && SUCCEEDED(frameEncoder->Commit()) &&
                        SUCCEEDED(encoder->Commit()))
                    {
                        saved = true;
                    }
                }
            }
        }
    }

    SafeRelease(properties);
    SafeRelease(frameEncoder);
    SafeRelease(encoder);
    SafeRelease(stream);
    SafeRelease(bitmap);
    SafeRelease(factory);
    if (SUCCEEDED(comResult))
        CoUninitialize();

    CloseClipboard();
    return saved;
}
