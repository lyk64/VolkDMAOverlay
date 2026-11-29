#include "include/VolkDMAOverlay/texture.hh"
#include <VolkLog/log.hh>
#include <wincodec.h>
#include <algorithm>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

using namespace Microsoft::WRL;

namespace volk::overlay {

static constexpr volk::log::Logger logger{ "overlay.texture" };

namespace {
	struct Image {
		std::vector<BYTE> pixels;
		UINT width{};
		UINT height{};
	};

	std::optional<Image> decode_image(IWICImagingFactory* factory, std::span<const std::byte> bytes) {
		if (!factory)
			return std::nullopt;

		ComPtr<IWICStream> stream;
		if (FAILED(factory->CreateStream(&stream)))
			return std::nullopt;

		if (FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<std::byte*>(bytes.data())), static_cast<DWORD>(bytes.size()))))
			return std::nullopt;

		ComPtr<IWICBitmapDecoder> decoder;
		if (FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)))
			return std::nullopt;

		ComPtr<IWICBitmapFrameDecode> frame;
		if (FAILED(decoder->GetFrame(0, &frame)))
			return std::nullopt;

		ComPtr<IWICFormatConverter> converter;
		if (FAILED(factory->CreateFormatConverter(&converter)))
			return std::nullopt;

		if (FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
			return std::nullopt;

		Image image;
		if (FAILED(converter->GetSize(&image.width, &image.height)))
			return std::nullopt;

		image.pixels.resize(static_cast<size_t>(image.width) * image.height * 4);
		if (FAILED(converter->CopyPixels(nullptr, image.width * 4, static_cast<UINT>(image.pixels.size()), image.pixels.data())))
			return std::nullopt;

		return image;
	}

	ComPtr<ID3D11ShaderResourceView> create_texture(DX11& dx11, const Image& image) {
		D3D11_TEXTURE2D_DESC desc{
			.Width = image.width,
			.Height = image.height,
			.MipLevels = 1,
			.ArraySize = 1,
			.Format = DXGI_FORMAT_R8G8B8A8_UNORM,
			.SampleDesc{
				.Count = 1
			},
			.Usage = D3D11_USAGE_IMMUTABLE,
			.BindFlags = D3D11_BIND_SHADER_RESOURCE
		};

		D3D11_SUBRESOURCE_DATA subresource{
			.pSysMem = image.pixels.data(),
			.SysMemPitch = image.width * 4
		};

		ComPtr<ID3D11Texture2D> texture;
		if (FAILED(dx11.device->CreateTexture2D(&desc, &subresource, &texture))) {
			logger.error("CreateTexture2D failed ({}x{}).", image.width, image.height);
			return nullptr;
		}

		ComPtr<ID3D11ShaderResourceView> srv;
		if (FAILED(dx11.device->CreateShaderResourceView(texture.Get(), nullptr, &srv))) {
			logger.error("CreateShaderResourceView failed.");
			return nullptr;
		}

		return srv;
	}
} // namespace

TextureSource folder_source(std::filesystem::path directory, std::string extension) {
	std::error_code error;
	if (!std::filesystem::is_directory(directory, error))
		logger.warn("Asset folder {} not found.", directory.string());

	return [directory = std::move(directory), extension = std::move(extension), buffer = std::vector<std::byte>{}](std::string_view name) mutable -> std::span<const std::byte> {
		auto path = directory / name;
		path += extension;

		std::ifstream file{ path, std::ios::binary | std::ios::ate };
		if (!file)
			return {};

		const auto size = file.tellg();
		if (size <= 0)
			return {};

		buffer.resize(static_cast<size_t>(size));
		file.seekg(0);
		if (!file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size())))
			return {};

		return buffer;
	};
}

TextureSource resource_source() {
	return [](std::string_view name) -> std::span<const std::byte> {
		std::wstring key(name.begin(), name.end());
		std::ranges::replace(key, L' ', L'_');

		const HRSRC info = FindResource(nullptr, key.c_str(), RT_RCDATA);
		if (!info)
			return {};

		const HGLOBAL handle = LoadResource(nullptr, info);
		const void* data = handle ? LockResource(handle) : nullptr;
		if (!data)
			return {};

		return { static_cast<const std::byte*>(data), SizeofResource(nullptr, info) };
	};
}

TextureCache::TextureCache(DX11& dx11, TextureSource source)
	: dx11(dx11), source(std::move(source)) {
	com_initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));

	if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
		logger.error("Failed to create the WIC imaging factory.");
}

TextureCache::~TextureCache() {
	cache.clear();
	factory.Reset();

	if (com_initialized)
		CoUninitialize();
}

ImTextureID TextureCache::load(std::string_view name) {
	auto it = cache.find(name);
	if (it == cache.end()) {
		ComPtr<ID3D11ShaderResourceView> srv;
		if (const auto bytes = source ? source(name) : std::span<const std::byte>{}; bytes.empty())
			logger.warn("Texture {} not found.", name);
		else if (auto image = decode_image(factory.Get(), bytes))
			srv = create_texture(dx11, *image);
		else
			logger.warn("Failed to decode {}.", name);

		it = cache.emplace(name, std::move(srv)).first;
	}

	return reinterpret_cast<ImTextureID>(it->second.Get());
}

} // namespace volk::overlay
