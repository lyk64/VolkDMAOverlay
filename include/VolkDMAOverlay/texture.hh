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

	bool draw(ImDrawList* draw_list, std::string_view name, ImVec2 center, float size, ImU32 background = 0);

private:
	struct Texture {
		Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
		ImVec2 size{};
	};

	const Texture& get(std::string_view name, int size);

	DX11& dx11;
	TextureSource source;
	Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
	bool com_initialized{};
	std::map<std::string, std::map<int, Texture>, std::less<>> cache;
};

} // namespace volk::overlay
