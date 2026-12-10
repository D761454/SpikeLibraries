/*
----------------------------------------------------------------------

BSD 3-Clause License

Copyright (c) 2026, Cayden Andrews

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

----------------------------------------------------------------------
*/

#include <spike/assetimp/BTexImporter.h>

#include <filesystem>
#include <mutex>
#include <utility>
#include <cstdint>
#include <string>

#define STBI_NO_PIC
#define STBI_NO_PSD
#define STBI_NO_PNM
#define STBI_NO_GIF
#define STBI_FAILURE_USERMSG

#define STB_IMAGE_IMPLEMENTATION
#include <external/stb/stb_image.h>

#include <spike/error.hpp>

#include <spike/assetimp/ImportFlags.h>
#include <spike/assetimp/aicollection.h>
#include <spike/assetimp/aitexture.h>
#include <spike/assetimp/BaseImporter.h>

namespace {
	std::mutex imageDecodeMutex;
}

imp::BTexImporter::BTexImporter() : BaseImporter(), sourcePath() {
	extensions = { ".png", ".jpg", ".jpeg", ".tga", ".bmp", ".hdr" };
}

imp::BTexImporter::~BTexImporter() {}

//void imp::Texture::STBImageDeleter::operator()(uint8_t* ptr) const {
//	stbi_image_free(ptr);
//}
//
//void imp::Texture::STBImageDeleter::operator()(float* ptr) const {
//	stbi_image_free(ptr);
//}

template<>
void imp::STBImageDeleter<uint8_t>::release(void* ptr) const {
	stbi_image_free(ptr);
}

template<>
void imp::STBImageDeleter<float>::release(void* ptr) const {
	stbi_image_free(ptr);
}

errlib::Error imp::BTexImporter::InternReadFile(const std::string& file, Collection* scene) {
	std::lock_guard<std::mutex> imageDecodeLock(imageDecodeMutex);
	const bool flipY = (impFlags & static_cast<uint32_t>(ImportFlags::flipTextureYOnImport)) != 0;
	stbi_set_flip_vertically_on_load(flipY ? 1 : 0);

	Texture tex;
	tex.fileName = std::filesystem::path(file).filename().string();
	tex.flippedY = flipY;

	if (stbi_is_hdr(file.c_str())) {
		float* data = stbi_loadf(file.c_str(), &tex.width, &tex.height, &tex.channels, 4);
		if (!data) {
			const char* reason = stbi_failure_reason();
			return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, reason ? reason : "Image decoder failed.");
		}
		if (tex.width <= 0 || tex.height <= 0) {
			stbi_image_free(data);
			return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "Image has invalid dimensions.");
		}
		tex.pixelDataHDR.reset(data);
	}
	else {
		unsigned char* data = stbi_load(file.c_str(), &tex.width, &tex.height, &tex.channels, 4);
		if (!data) {
			const char* reason = stbi_failure_reason();
			return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, reason ? reason : "Image decoder failed.");
		}
		if (tex.width <= 0 || tex.height <= 0) {
			stbi_image_free(data);
			return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "Image has invalid dimensions.");
		}
		tex.pixelDataSDR.reset(data);
		tex.sRGB = tex.channels > 2;
	}

	scene->textures.push_back(std::move(tex));

	scene->name = std::filesystem::path(file).filename().stem().string();
	sourcePath = std::filesystem::absolute(file).string();

	return errlib::Error{};
}