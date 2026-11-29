#pragma once

#include "dx11.hh"

#include <imgui.h>

#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <span>
#include <string>
#include <string_view>

struct IWICImagingFactory;

namespace volk::overlay {

using TextureSource = std::function<std::span<const std::byte>(std::string_view name)>;

[[nodiscard]] TextureSource folder_source(std::filesystem::path directory, std::string extension);
[[nodiscard]] TextureSource resource_source();

struct TextureCache {
	TextureCache(DX11& dx11, TextureSource source);
	~TextureCache();

	[[nodiscard]] ImTextureID load(std::string_view name);

private:
	DX11& dx11;
	TextureSource source;
	Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
	bool com_initialized{};
	std::map<std::string, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>, std::less<>> cache;
};

} // namespace volk::overlay
