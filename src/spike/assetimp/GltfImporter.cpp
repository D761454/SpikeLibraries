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

#include <spike/assetimp/GltfImporter.h>

#include <fstream>
#include <string.h>
#include <algorithm>
#include <array>
#include <concepts>
#include <cctype>
#include <deque>
#include <exception>
#include <filesystem>
#include <forward_list>
#include <functional>
#include <ios>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include <cstdint>
#include <limits>

#include <spike/error.hpp>

#include <json/reader.h>
#include <json/value.h>

#include <spike/assetimp/ImportFlags.h>
#include <spike/assetimp/aicollection.h>
#include <spike/assetimp/aivector2.h>
#include <spike/assetimp/aivector3.h>
#include <spike/assetimp/aivector4.h>
#include <spike/assetimp/aimesh.h>
#include <spike/assetimp/BaseImporter.h>

#pragma region GLTF MACROS

inline constexpr int32_t kGltfTargetArrayBuffer = 34962;
inline constexpr int32_t kGltfTargetElementArrayBuffer = 34963;

inline constexpr int32_t kGltfComponentTypeByte = 5120;
inline constexpr int32_t kGltfComponentTypeUByte = 5121;
inline constexpr int32_t kGltfComponentTypeShort = 5122;
inline constexpr int32_t kGltfComponentTypeUShort = 5123;
inline constexpr int32_t kGltfComponentTypeInt = 5124;
inline constexpr int32_t kGltfComponentTypeUInt = 5125;
inline constexpr int32_t kGltfComponentTypeFloat = 5126;
inline constexpr int32_t kGltfComponentTypeDouble = 5127;

inline constexpr int32_t kGltfParameterTypeByte = 5120;
inline constexpr int32_t kGltfParameterTypeUByte = 5121;
inline constexpr int32_t kGltfParameterTypeShort = 5122;
inline constexpr int32_t kGltfParameterTypeUShort = 5123;
inline constexpr int32_t kGltfParameterTypeInt = 5124;
inline constexpr int32_t kGltfParameterTypeUInt = 5125;
inline constexpr int32_t kGltfParameterTypeFloat = 5126;
inline constexpr int32_t kGltfParameterTypeDouble = 5127;

inline constexpr int32_t kGltfParameterTypeFloatVec2 = 35664;
inline constexpr int32_t kGltfParameterTypeFloatVec3 = 35665;
inline constexpr int32_t kGltfParameterTypeFloatVec4 = 35666;

#pragma endregion

struct GLTFData {
	struct Collection {
		std::string name = "";
		std::vector<uint32_t> nodes;
	};
	std::vector<Collection> scenes;

	struct Node {
		uint32_t mesh = 0;
		std::string name = "";
	};
	std::vector<Node> nodes;

	struct Mesh {
		std::string name = "";
		struct Primitive {
			std::unordered_map<std::string, uint32_t> attributeIndices;
			uint32_t indices = std::numeric_limits<uint32_t>::max();
			uint32_t material = 0;
			uint32_t mode = 4;
		};
		std::vector<Primitive> primitives;
	};
	std::vector<Mesh> meshes;

	struct Accessor {
		uint32_t bufferView = std::numeric_limits<uint32_t>::max();
		uint32_t componentType = 0;
		uint32_t count = 0;
		std::vector<float> max;
		std::vector<float> min;
		std::string type = "";
		uint32_t byteOffset = 0;
		bool normalized = false;
	};
	std::vector<Accessor> accessors;

	struct BufferView {
		uint32_t buffer = 0;
		uint32_t byteLength = 0;
		uint32_t byteOffset = 0;
		uint32_t byteStride = 0;
		uint32_t target = 0;
	};
	std::vector<BufferView> bufferViews;

	struct Buffer {
		uint32_t byteLength = 0;
		std::string uri = "";
	};
	std::vector<Buffer> buffers;

	std::vector<std::vector<uint8_t>> bufferData;
};

static bool parse_variable(Json::Value& val, Json::ValueIterator& it, std::string attribute) {
	if (val = (*it).get(attribute, Json::Value()); !val.isNull()) return true;
	else return false;
}

static bool parse_variable(Json::Value& val, Json::Value& it, std::string attribute) {
	if (val = it.get(attribute, Json::Value()); !val.isNull()) return true;
	else return false;
}

#pragma region LOADERS

static bool LoadScenes(GLTFData& gltf, Json::Value& json) {
	Json::Value node;
	if (!parse_variable(node, json, "scenes")) return false;

	for (Json::ValueIterator it = node.begin(); it != node.end(); it++) {
		GLTFData::Collection sc;
		Json::Value val;
		if (parse_variable(val, it, "name")) sc.name = val.asString();

		Json::Value nodes;
		if (parse_variable(nodes, it, "nodes")) {
			const uint32_t n = nodes.size();
			for (uint32_t i = 0; i < n; i++) sc.nodes.push_back(nodes[i].asInt());
		}

		gltf.scenes.push_back(sc);
	}

	return true;
}

static bool LoadNodes(GLTFData& gltf, Json::Value& json) {
	Json::Value node;
	if (!parse_variable(node, json, "nodes")) return false;

	for (Json::ValueIterator it = node.begin(); it != node.end(); it++) {
		GLTFData::Node n;
		Json::Value val;
		if (parse_variable(val, it, "mesh")) n.mesh = val.asInt();
		if (parse_variable(val, it, "name")) n.name = val.asString();
		gltf.nodes.push_back(n);
	}

	return true;
}

static bool LoadMeshes(GLTFData& gltf, Json::Value& json) {
	Json::Value node;
	if (!parse_variable(node, json, "meshes")) return false;

	for (Json::ValueIterator it = node.begin(); it != node.end(); it++) {
		GLTFData::Mesh m;
		Json::Value val;
		if (parse_variable(val, it, "name")) m.name = val.asString();

		Json::Value prim;
		if (parse_variable(prim, it, "primitives")) {
			for (Json::ValueIterator it2 = prim.begin(); it2 != prim.end(); it2++) {
				GLTFData::Mesh::Primitive p;

				Json::Value val2;
				if (parse_variable(val2, it2, "indices")) p.indices = val2.asInt();
				if (parse_variable(val2, it2, "mode")) p.mode = val2.asInt();
				if (parse_variable(val2, it2, "material")) p.material = val2.asInt();

				Json::Value attr;
				if (parse_variable(attr, it2, "attributes")) {
					std::vector<std::string> attrNames = attr.getMemberNames();

					for (std::string& str : attrNames) p.attributeIndices[str] = attr[str].asInt();
				}

				m.primitives.push_back(p);
			}
		}

		gltf.meshes.push_back(m);
	}

	return true;
}

static bool LoadAccessors(GLTFData& gltf, Json::Value& json) {
	Json::Value node;
	if (!parse_variable(node, json, "accessors")) return false;

	for (Json::ValueIterator it = node.begin(); it != node.end(); it++) {
		GLTFData::Accessor acc;
		Json::Value val;
		if (parse_variable(val, it, "bufferView")) acc.bufferView = val.asInt();
		if (parse_variable(val, it, "componentType")) acc.componentType = val.asInt();
		if (parse_variable(val, it, "count")) acc.count = val.asUInt();
		if (parse_variable(val, it, "type")) acc.type = val.asString();
		if (parse_variable(val, it, "byteOffset")) acc.byteOffset = val.asUInt();
		if (parse_variable(val, it, "normalized")) acc.normalized = val.asBool();

		// dont need min / max

		gltf.accessors.push_back(acc);
	}

	return true;
}

static bool LoadBufferViews(GLTFData& gltf, Json::Value& json) {
	Json::Value node;
	if (!parse_variable(node, json, "bufferViews")) return false;

	for (Json::ValueIterator it = node.begin(); it != node.end(); it++) {
		GLTFData::BufferView bv;
		Json::Value val;
		if (parse_variable(val, it, "buffer")) bv.buffer = val.asInt();
		if (parse_variable(val, it, "byteLength")) bv.byteLength = val.asInt();
		if (parse_variable(val, it, "byteOffset")) bv.byteOffset = val.asUInt();
		if (parse_variable(val, it, "byteStride")) bv.byteStride = val.asUInt();
		if (parse_variable(val, it, "target")) bv.target = val.asUInt();
		gltf.bufferViews.push_back(bv);
	}

	return true;
}

static bool LoadBuffers(GLTFData& gltf, Json::Value& json) {
	Json::Value node;
	if (!parse_variable(node, json, "buffers")) return false;

	for (Json::ValueIterator it = node.begin(); it != node.end(); it++) {
		GLTFData::Buffer buf;
		Json::Value val;
		if (parse_variable(val, it, "byteLength")) buf.byteLength = val.asInt();
		if (parse_variable(val, it, "uri")) buf.uri = val.asString();
		gltf.buffers.push_back(buf);
	}

	return true;
}

static bool LoadBuffer(const std::string& path, std::vector<uint8_t>& data) {
	std::ifstream file(path, std::ios::binary | std::ios::ate);
	if (!file.is_open()) return false;

	const std::streamoff length = file.tellg();
	if (length < 0 || static_cast<unsigned long long>(length) > data.max_size()) return false;
	data.resize(static_cast<size_t>(length));
	file.seekg(0, std::ios::beg);
	if (!data.empty()) {
		file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
		if (!file) return false;
	}
	return true;
}

static bool LoadBufferUri(const std::string& uri, const std::filesystem::path& directory, std::vector<uint8_t>& data) {
	if (uri.rfind("data:", 0) != 0) {
		std::string decodedUri;
		for (size_t i = 0; i < uri.size(); ++i) {
			if (uri[i] == '%') {
				if (i + 2 >= uri.size()) return false;
				auto hex_value = [](char ch) -> int32_t {
					if (ch >= '0' && ch <= '9') return ch - '0';
					if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
					if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
					return -1;
				};
				const int32_t high = hex_value(uri[i + 1]), low = hex_value(uri[i + 2]);
				if (high < 0 || low < 0) return false;
				decodedUri.push_back(static_cast<char>((high << 4) | low));
				i += 2;
			}
			else decodedUri.push_back(uri[i]);
		}
		return LoadBuffer((directory / std::filesystem::path(decodedUri)).string(), data);
	}
	const size_t comma = uri.find(',');
	if (comma == std::string::npos) return false;
	const std::string metadata = uri.substr(0, comma);
	const std::string payload = uri.substr(comma + 1);
	data.clear();
	if (metadata.find(";base64") != std::string::npos) {
		uint32_t accumulator = 0;
		int32_t bits = 0;
		size_t paddingCount = 0;
		bool padding = false;
		for (unsigned char ch : payload) {
			if (ch == '=') { padding = true; if (++paddingCount > 2) return false; continue; }
			if (padding) return false;
			int32_t value = ch >= 'A' && ch <= 'Z' ? ch - 'A'
				: ch >= 'a' && ch <= 'z' ? ch - 'a' + 26
				: ch >= '0' && ch <= '9' ? ch - '0' + 52
				: ch == '+' ? 62 : ch == '/' ? 63 : -1;
			if (value < 0) return false;
			accumulator = ((accumulator << 6) | static_cast<uint32_t>(value)) & 0xFFFFFFu;
			bits += 6;
			if (bits >= 8) {
				bits -= 8;
				data.push_back(static_cast<uint8_t>((accumulator >> bits) & 0xFF));
			}
		}
		const bool validPadding = paddingCount == 0 ? (bits == 0 || bits == 2 || bits == 4)
			: paddingCount == 1 ? bits == 2 : bits == 4;
		const uint32_t unusedMask = bits == 0 ? 0u : (1u << bits) - 1u;
		return validPadding && (accumulator & unusedMask) == 0;
	}

	auto hex_value = [](char ch) -> int32_t {
		if (ch >= '0' && ch <= '9') return ch - '0';
		if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
		if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
		return -1;
	};
	for (size_t i = 0; i < payload.size(); ++i) {
		if (payload[i] == '%') {
			if (i + 2 >= payload.size()) return false;
			const int32_t high = hex_value(payload[i + 1]);
			const int32_t low = hex_value(payload[i + 2]);
			if (high < 0 || low < 0) return false;
			data.push_back(static_cast<uint8_t>((high << 4) | low));
			i += 2;
		}
		else data.push_back(static_cast<uint8_t>(payload[i]));
	}
	return true;
}

#pragma endregion

static bool load_document(Json::Value& json, GLTFData& gltf) {
	if (!json.isObject()) return false;
	LoadScenes(gltf, json);
	LoadNodes(gltf, json);
	return LoadMeshes(gltf, json)
		&& LoadAccessors(gltf, json)
		&& LoadBufferViews(gltf, json)
		&& LoadBuffers(gltf, json);
}

static bool load_gltf(Json::Value& json, GLTFData& gltf, const std::string& path) {
	if (!load_document(json, gltf)) return false;
	const std::filesystem::path directory = std::filesystem::path(path).parent_path();
	gltf.bufferData.resize(gltf.buffers.size());
	for (size_t i = 0; i < gltf.buffers.size(); ++i) {
		const GLTFData::Buffer& buffer = gltf.buffers[i];
		if (buffer.uri.empty() || !LoadBufferUri(buffer.uri, directory, gltf.bufferData[i])) return false;
		if (gltf.bufferData[i].size() < buffer.byteLength) return false;
	}
	return true;
}

static bool load_glb(std::ifstream& inFile, GLTFData& gltf, const std::string& path) {
	inFile.seekg(0, std::ios::end);
	const std::streamoff fileLength = inFile.tellg();
	if (fileLength < 12 || static_cast<unsigned long long>(fileLength) > std::numeric_limits<uint32_t>::max()) return false;
	inFile.seekg(0, std::ios::beg);

	auto read_uint32_t = [&inFile](uint32_t& value) {
		inFile.read(reinterpret_cast<char*>(&value), sizeof(value));
		if (!inFile) return false;
		return true;
	};

	uint32_t magic = 0, version = 0, totalLength = 0;
	if (!read_uint32_t(magic) || !read_uint32_t(version) || !read_uint32_t(totalLength)
		|| magic != 0x46546C67 || version != 2 || totalLength != static_cast<uint32_t>(fileLength)) return false;

	std::string jsonText;
	std::vector<uint8_t> binaryChunk;
	bool hasJsonChunk = false;
	bool hasBinaryChunk = false;
	size_t remaining = static_cast<size_t>(totalLength) - 12;
	while (remaining != 0) {
		if (remaining < 8) return false;
		uint32_t chunkLength = 0, chunkType = 0;
		if (!read_uint32_t(chunkLength) || !read_uint32_t(chunkType)) return false;
		remaining -= 8;
		if (chunkLength > remaining) return false;
		if (chunkType == 0x4E4F534A) {
			if (hasJsonChunk || chunkLength > jsonText.max_size()) return false;
			jsonText.resize(chunkLength);
			if (chunkLength != 0) inFile.read(jsonText.data(), chunkLength);
			if (!inFile) return false;
			hasJsonChunk = true;
		}
		else if (chunkType == 0x004E4942) {
			if (hasBinaryChunk || chunkLength > binaryChunk.max_size()) return false;
			binaryChunk.resize(chunkLength);
			if (chunkLength != 0) inFile.read(reinterpret_cast<char*>(binaryChunk.data()), chunkLength);
			if (!inFile) return false;
			hasBinaryChunk = true;
		}
		else {
			inFile.seekg(chunkLength, std::ios::cur);
			if (!inFile) return false;
		}
		remaining -= chunkLength;
	}
	while (!jsonText.empty() && (jsonText.back() == '\0' || jsonText.back() == ' ')) jsonText.pop_back();
	if (!hasJsonChunk || jsonText.empty()) return false;

	Json::Reader reader;
	Json::Value json;
	if (!reader.parse(jsonText, json) || !load_document(json, gltf)) return false;

	const std::filesystem::path directory = std::filesystem::path(path).parent_path();
	gltf.bufferData.resize(gltf.buffers.size());
	bool usedBinaryChunk = false;
	for (size_t i = 0; i < gltf.buffers.size(); ++i) {
		const GLTFData::Buffer& buffer = gltf.buffers[i];
		if (buffer.uri.empty()) {
			if (usedBinaryChunk || !hasBinaryChunk || binaryChunk.size() < buffer.byteLength) return false;
			gltf.bufferData[i] = std::move(binaryChunk);
			usedBinaryChunk = true;
		}
		else if (!LoadBufferUri(buffer.uri, directory, gltf.bufferData[i])) {
			return false;
		}
		if (gltf.bufferData[i].size() < buffer.byteLength) return false;
	}
	return true;
}

#pragma region helpers

static uint32_t get_component_size(const unsigned short& type) {
	switch (type) {
	case kGltfComponentTypeByte:
	case kGltfComponentTypeUByte:
		return 1;
		break;
	case kGltfComponentTypeShort:
	case kGltfComponentTypeUShort:
		return 2;
		break;
	case kGltfComponentTypeInt:
	case kGltfComponentTypeUInt:
		return 4;
		break;
	case kGltfComponentTypeFloat:
		return 4;
		break;
	case kGltfComponentTypeDouble:
		return 8;
		break;
	default:
		return 0;
		break;
	}
}

static uint32_t get_component_count(const std::string& type) {
	if (type == "SCALAR") return 1;
	else if (type == "VEC2") return 2;
	else if (type == "VEC3") return 3;
	else if (type == "VEC4") return 4;
	else if (type == "MAT2") return 4;
	else if (type == "MAT3") return 9;
	else if (type == "MAT4") return 16;
	return 0;
}

template<typename T>
concept arithmetic = std::integral<T> or std::floating_point<T>;

template<typename T>
	requires arithmetic<T>
void read_to_vector(const std::vector<uint8_t>& bufferData, const uint32_t byteOffset, const uint32_t count, const uint32_t componentSize, std::vector<T>& out) {
	static_assert(std::is_arithmetic<T>::value, "T must be numeric");
	out.resize(count);
	const uint8_t* base = bufferData.data() + byteOffset;

	if (componentSize == sizeof(T)) { // safe on little-endian PFs where GLTF buffer == host endianness
		std::memcpy(out.data(), base, (size_t)count * componentSize);
		return;
	}

	switch (componentSize) {
	case 1: {
		for (uint32_t i = 0; i < count; ++i) {
			const uint8_t* src = base + (size_t)i * componentSize;
			uint8_t tmp = 0;
			std::memcpy(&tmp, src, 1);
			out[i] = static_cast<T>(tmp);
		}
	} break;
	case 2: {
		for (uint32_t i = 0; i < count; ++i) {
			const uint8_t* src = base + (size_t)i * componentSize;
			uint16_t tmp = 0;
			std::memcpy(&tmp, src, 2);
			out[i] = static_cast<T>(tmp);
		}
	} break;
	case 4: {
		for (uint32_t i = 0; i < count; ++i) {
			const uint8_t* src = base + (size_t)i * componentSize;
			uint32_t tmp = 0;
			std::memcpy(&tmp, src, 4);
			out[i] = static_cast<T>(tmp);
		}
	} break;
	case 8: {
		for (uint32_t i = 0; i < count; ++i) {
			const uint8_t* src = base + (size_t)i * componentSize;
			uint64_t tmp = 0;
			std::memcpy(&tmp, src, 8);
			out[i] = static_cast<T>(tmp);
		}
	} break;
	default:
		for (uint32_t i = 0; i < count; ++i) out[i] = 0;
		return;
	}
}

#pragma endregion

static inline const GLTFData::Accessor* get_accessor(const GLTFData& gltf, const GLTFData::Mesh::Primitive& primitiveData, const std::string& name) {
	if (auto it = primitiveData.attributeIndices.find(name); it != primitiveData.attributeIndices.end() && it->second < gltf.accessors.size())
		return &gltf.accessors[it->second];
	return nullptr;
}

static inline const GLTFData::BufferView* get_buffer_views(const GLTFData& gltf, const GLTFData::Accessor* accessor) {
	if (accessor && accessor->bufferView < gltf.bufferViews.size()) return &gltf.bufferViews[accessor->bufferView];
	return nullptr;
}

static inline const std::vector<uint8_t>* get_buffer_data(const GLTFData& gltf, const GLTFData::BufferView* bufferView) {
	if (bufferView && bufferView->buffer < gltf.bufferData.size()) return &gltf.bufferData[bufferView->buffer];
	return nullptr;
}

static bool read_accessor_values(const GLTFData& gltf, const GLTFData::Accessor* accessor, uint32_t expectedComponents, std::vector<float>& values) {
	if (!accessor || get_component_count(accessor->type) != expectedComponents || accessor->count == 0) return false;
	const GLTFData::BufferView* bufferView = get_buffer_views(gltf, accessor);
	const std::vector<uint8_t>* buffer = get_buffer_data(gltf, bufferView);
	const uint32_t componentSize = get_component_size(static_cast<unsigned short>(accessor->componentType));
	if (!bufferView || !buffer || componentSize == 0 || accessor->count > values.max_size() / expectedComponents) return false;

	const size_t packedSize = static_cast<size_t>(componentSize) * expectedComponents;
	const size_t stride = bufferView->byteStride == 0 ? packedSize : bufferView->byteStride;
	if (stride < packedSize || accessor->byteOffset > bufferView->byteLength) return false;
	const size_t viewAvailable = static_cast<size_t>(bufferView->byteLength) - accessor->byteOffset;
	if (packedSize > viewAvailable || static_cast<size_t>(accessor->count - 1) > (viewAvailable - packedSize) / stride) return false;
	const size_t start = static_cast<size_t>(bufferView->byteOffset) + accessor->byteOffset;
	if (start > buffer->size()) return false;
	const size_t available = buffer->size() - start;
	if (packedSize > available || static_cast<size_t>(accessor->count - 1) > (available - packedSize) / stride) return false;

	values.resize(static_cast<size_t>(accessor->count) * expectedComponents);
	const uint8_t* base = buffer->data() + start;
	for (uint32_t row = 0; row < accessor->count; ++row) {
		for (uint32_t column = 0; column < expectedComponents; ++column) {
			const uint8_t* source = base + static_cast<size_t>(row) * stride + static_cast<size_t>(column) * componentSize;
			float value = 0;
			switch (accessor->componentType) {
			case kGltfComponentTypeByte: {
				uint8_t raw = 0; std::memcpy(&raw, source, sizeof(raw));
				value = accessor->normalized ? std::max(-1.0f, static_cast<float>(raw) / std::numeric_limits<int8_t>::max()) : static_cast<float>(raw);
			} break;
			case kGltfComponentTypeUByte: {
				uint8_t raw = 0; std::memcpy(&raw, source, sizeof(raw));
				value = accessor->normalized ? static_cast<float>(raw) / std::numeric_limits<uint8_t>::max() : static_cast<float>(raw);
			} break;
			case kGltfComponentTypeShort: {
				uint16_t raw = 0; std::memcpy(&raw, source, sizeof(raw));
				value = accessor->normalized ? std::max(-1.0f, static_cast<float>(raw) / std::numeric_limits<int16_t>::max()) : static_cast<float>(raw);
			} break;
			case kGltfComponentTypeUShort: {
				uint16_t raw = 0; std::memcpy(&raw, source, sizeof(raw));
				value = accessor->normalized ? static_cast<float>(raw) / std::numeric_limits<uint16_t>::max() : static_cast<float>(raw);
			} break;
			case kGltfComponentTypeFloat:
				std::memcpy(&value, source, sizeof(value));
				break;
			default:
				return false;
			}
			values[static_cast<size_t>(row) * expectedComponents + column] = value;
		}
	}
	return true;
}

static bool read_accessor_indices(const GLTFData& gltf, const GLTFData::Accessor* accessor, std::vector<uint32_t>& indices) {
	if (!accessor || accessor->type != "SCALAR" || accessor->count == 0) return false;
	if (accessor->componentType != kGltfComponentTypeUByte
		&& accessor->componentType != kGltfComponentTypeUShort
		&& accessor->componentType != kGltfComponentTypeUInt) return false;
	const GLTFData::BufferView* bufferView = get_buffer_views(gltf, accessor);
	const std::vector<uint8_t>* buffer = get_buffer_data(gltf, bufferView);
	const uint32_t componentSize = get_component_size(static_cast<unsigned short>(accessor->componentType));
	if (!bufferView || !buffer || bufferView->byteStride != 0) return false;
	if (accessor->byteOffset > bufferView->byteLength) return false;
	const size_t size = static_cast<size_t>(accessor->count) * componentSize;
	if (size > static_cast<size_t>(bufferView->byteLength) - accessor->byteOffset) return false;
	const size_t start = static_cast<size_t>(bufferView->byteOffset) + accessor->byteOffset;
	if (start > buffer->size() || size > buffer->size() - start) return false;
	indices.resize(accessor->count);
	for (uint32_t i = 0; i < accessor->count; ++i) {
		const uint8_t* source = buffer->data() + start + static_cast<size_t>(i) * componentSize;
		if (componentSize == 1) indices[i] = *source;
		else if (componentSize == 2) {
			uint16_t value = 0; std::memcpy(&value, source, sizeof(value)); indices[i] = value;
		}
		else std::memcpy(&indices[i], source, sizeof(uint32_t));
	}
	return true;
}

template<typename T>
inline void generate_tangents(imp::Mesh& model, const std::vector<T>& idxBuff) {
	std::vector<imp::vector3> tan1(model.vertices48.size()), tan2(model.vertices48.size());

	for (size_t i = 0; i + 2 < idxBuff.size(); i += 3) {
		const size_t i1 = idxBuff[i];
		const size_t i2 = idxBuff[i + 1];
		const size_t i3 = idxBuff[i + 2];
		if (i1 >= model.vertices48.size() || i2 >= model.vertices48.size() || i3 >= model.vertices48.size())
			throw std::runtime_error("glTF index exceeds the vertex buffer.");

		const imp::VertexP3N3T2T4& v1 = model.vertices48[i1];
		const imp::VertexP3N3T2T4& v2 = model.vertices48[i2];
		const imp::VertexP3N3T2T4& v3 = model.vertices48[i3];

		const float x1 = v2.position.x - v1.position.x;
		const float x2 = v3.position.x - v1.position.x;
		const float y1 = v2.position.y - v1.position.y;
		const float y2 = v3.position.y - v1.position.y;
		const float z1 = v2.position.z - v1.position.z;
		const float z2 = v3.position.z - v1.position.z;

		const float s1 = v2.texCoord.x - v1.texCoord.x;
		const float s2 = v3.texCoord.x - v1.texCoord.x;
		const float t1 = v2.texCoord.y - v1.texCoord.y;
		const float t2 = v3.texCoord.y - v1.texCoord.y;

		float r = (s1 * t2 - s2 * t1);
		r = (std::abs(r) < 1e-8f) ? 1.0f : (1.0f / r);

		imp::vector3 sdir = { // tangent dir
			(t2 * x1 - t1 * x2) * r,
			(t2 * y1 - t1 * y2) * r,
			(t2 * z1 - t1 * z2) * r
		};

		imp::vector3 tdir = { // bitangent dir
			(s1 * x2 - s2 * x1) * r,
			(s1 * y2 - s2 * y1) * r,
			(s1 * z2 - s2 * z1) * r
		};

		tan1[i1] += sdir;
		tan1[i2] += sdir;
		tan1[i3] += sdir;

		tan2[i1] += tdir;
		tan2[i2] += tdir;
		tan2[i3] += tdir;
	}

	for (size_t i = 0; i < model.vertices48.size(); ++i) {
		const imp::vector3& norm = model.vertices48[i].normal;
		const imp::vector3& tangent = tan1[i];
		const imp::vector3& bitangent = tan2[i];

		const imp::vector3 tangentXYZ = normalize(tangent - norm * dot(norm, tangent));
		const float handedness = dot(cross(norm, tangent), bitangent) < 0.f ? -1.f : 1.f;
		model.vertices48[i].tangent = { tangentXYZ.x, tangentXYZ.y, tangentXYZ.z, handedness };
	}
}

template<typename T>
inline void flip_winding_order(std::vector<T>& indexBuffer) {
	for (size_t i = 0; i < indexBuffer.size(); i += 3) {
		std::swap(indexBuffer[i + 1], indexBuffer[i + 2]);
	}
}

static void triangulate_primitive(std::vector<uint32_t>& indices, uint32_t mode) {
	if (mode == 4) return;
	if (mode != 5 && mode != 6) throw std::runtime_error("Only triangle, triangle-strip, and triangle-fan glTF primitives are supported.");
	std::vector<uint32_t> triangles;
	if (mode == 5) {
		if (indices.size() >= 3) triangles.reserve((indices.size() - 2) * 3);
		for (size_t i = 0; i + 2 < indices.size(); ++i) {
			if ((i & 1) == 0) triangles.insert(triangles.end(), { indices[i], indices[i + 1], indices[i + 2] });
			else triangles.insert(triangles.end(), { indices[i + 1], indices[i], indices[i + 2] });
		}
	}
	else {
		if (indices.size() >= 3) triangles.reserve((indices.size() - 2) * 3);
		for (size_t i = 1; i + 1 < indices.size(); ++i)
			triangles.insert(triangles.end(), { indices[0], indices[i], indices[i + 1] });
	}
	indices.swap(triangles);
}

static void construct_mesh(const GLTFData& gltf, const uint32_t idx, const std::string&, imp::Collection* scene, const uint32_t ppSteps) {
	if (idx >= gltf.meshes.size()) throw std::runtime_error("glTF mesh index is out of range.");
	imp::Mesh model;
	const GLTFData::Mesh& meshData = gltf.meshes[idx];
	model.name = meshData.name;
	const bool useTangents = (ppSteps & static_cast<uint32_t>(imp::ImportFlags::importTangents)) || (ppSteps & static_cast<uint32_t>(imp::ImportFlags::pbrImport));
	const bool makeNormals = (ppSteps & static_cast<uint32_t>(imp::ImportFlags::generateMissingNormals)) || useTangents;
	const bool makeUVs = (ppSteps & static_cast<uint32_t>(imp::ImportFlags::generateMissingUVs)) || useTangents;
	std::set<uint32_t> materials;
	std::vector<uint32_t> missingTangentIndices;
	model.subMeshes.reserve(meshData.primitives.size());

	for (const GLTFData::Mesh::Primitive& primitive : meshData.primitives) {
		const GLTFData::Accessor* positionAccessor = get_accessor(gltf, primitive, "POSITION");
		const GLTFData::Accessor* normalAccessor = get_accessor(gltf, primitive, "NORMAL");
		const GLTFData::Accessor* uvAccessor = get_accessor(gltf, primitive, "TEXCOORD_0");
		const GLTFData::Accessor* tangentAccessor = useTangents ? get_accessor(gltf, primitive, "TANGENT") : nullptr;
		if (!positionAccessor || positionAccessor->componentType != kGltfComponentTypeFloat)
			throw std::runtime_error("glTF primitive has no valid POSITION accessor.");

		std::vector<float> positions, normals, uvs, tangents;
		if (!read_accessor_values(gltf, positionAccessor, 3, positions))
			throw std::runtime_error("glTF POSITION accessor is invalid or out of bounds.");
		if (normalAccessor && (!read_accessor_values(gltf, normalAccessor, 3, normals) || normalAccessor->componentType != kGltfComponentTypeFloat))
			throw std::runtime_error("glTF NORMAL accessor is invalid or out of bounds.");
		if (uvAccessor && !read_accessor_values(gltf, uvAccessor, 2, uvs))
			throw std::runtime_error("glTF TEXCOORD_0 accessor is invalid or out of bounds.");
		if (tangentAccessor && (!read_accessor_values(gltf, tangentAccessor, 4, tangents) || tangentAccessor->componentType != kGltfComponentTypeFloat))
			throw std::runtime_error("glTF TANGENT accessor is invalid or out of bounds.");

		const uint32_t vertexCount = positionAccessor->count;
		if ((normalAccessor && normalAccessor->count != vertexCount)
			|| (uvAccessor && uvAccessor->count != vertexCount)
			|| (tangentAccessor && tangentAccessor->count != vertexCount))
			throw std::runtime_error("glTF vertex attribute counts do not match POSITION.");

		std::vector<uint32_t> indices;
		if (primitive.indices != std::numeric_limits<uint32_t>::max()) {
			if (primitive.indices >= gltf.accessors.size() || !read_accessor_indices(gltf, &gltf.accessors[primitive.indices], indices))
				throw std::runtime_error("glTF index accessor is invalid or out of bounds.");
		}
		else {
			indices.resize(vertexCount);
			for (uint32_t i = 0; i < vertexCount; ++i) indices[i] = i;
		}
		for (uint32_t index : indices) {
			if (index >= vertexCount) throw std::runtime_error("glTF index exceeds the primitive vertex count.");
		}
		if (primitive.mode != 4 && !(ppSteps & static_cast<uint32_t>(imp::ImportFlags::triangulateFaces)))
			throw std::runtime_error("glTF non-triangle primitive requires triangulateFaces.");
		triangulate_primitive(indices, primitive.mode);
		if (indices.size() % 3 != 0) throw std::runtime_error("glTF triangle primitive has an invalid index count.");

		const size_t vertexStart = useTangents ? model.vertices48.size() : model.vertices32.size();
		const size_t indexStart = model.indexBuffer32.size();
		for (uint32_t vertex = 0; vertex < vertexCount; ++vertex) {
			const size_t p = static_cast<size_t>(vertex) * 3;
			const size_t t = static_cast<size_t>(vertex) * 2;
			imp::vector3 position(positions[p], positions[p + 1], positions[p + 2]);
			imp::vector3 normal = normalAccessor ? imp::vector3(normals[p], normals[p + 1], normals[p + 2]) : imp::vector3();
			imp::vector2 uv = uvAccessor ? imp::vector2(uvs[t], uvs[t + 1])
				: makeUVs ? imp::vector2(position.x, position.y) : imp::vector2();
			if (ppSteps & static_cast<uint32_t>(imp::ImportFlags::flipUVs)) uv.y *= -1.0f;
			if (useTangents) {
				imp::VertexP3N3T2T4 output(position, normal, uv);
				if (tangentAccessor && !(ppSteps & static_cast<uint32_t>(imp::ImportFlags::flipUVs))) {
					const size_t tangentIndex = static_cast<size_t>(vertex) * 4;
					output.tangent = imp::vector4(tangents[tangentIndex], tangents[tangentIndex + 1], tangents[tangentIndex + 2], tangents[tangentIndex + 3]);
				}
				model.vertices48.push_back(output);
			}
			else model.vertices32.emplace_back(position, normal, uv);
		}

		for (uint32_t index : indices) model.indexBuffer32.push_back(static_cast<uint32_t>(vertexStart + index));

		if (makeNormals && !normalAccessor) {
			std::vector<imp::vector3> generated(vertexCount);
			for (size_t i = 0; i < indices.size(); i += 3) {
				const uint32_t ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
				const imp::vector3 a = useTangents ? model.vertices48[vertexStart + ia].position : model.vertices32[vertexStart + ia].position;
				const imp::vector3 b = useTangents ? model.vertices48[vertexStart + ib].position : model.vertices32[vertexStart + ib].position;
				const imp::vector3 c = useTangents ? model.vertices48[vertexStart + ic].position : model.vertices32[vertexStart + ic].position;
				const imp::vector3 faceNormal = cross(b - a, c - a);
				generated[ia] += faceNormal; generated[ib] += faceNormal; generated[ic] += faceNormal;
			}
			for (uint32_t vertex = 0; vertex < vertexCount; ++vertex) {
				const imp::vector3 normal = normalize(generated[vertex]);
				if (useTangents) model.vertices48[vertexStart + vertex].normal = normal;
				else model.vertices32[vertexStart + vertex].normal = normal;
			}
		}

		if (useTangents && (!tangentAccessor || (ppSteps & static_cast<uint32_t>(imp::ImportFlags::flipUVs)))) {
			for (uint32_t index : indices) missingTangentIndices.push_back(static_cast<uint32_t>(vertexStart + index));
		}

		imp::SubMesh subMesh;
		subMesh.indexOffset = static_cast<uint32_t>(indexStart);
		subMesh.indexCount = static_cast<uint32_t>(indices.size());
		if (primitive.material > std::numeric_limits<uint8_t>::max()) throw std::runtime_error("glTF material index exceeds the collection format limit.");
		subMesh.materialIdx = static_cast<uint8_t>(primitive.material);
		materials.insert(primitive.material);
		model.subMeshes.push_back(std::move(subMesh));
	}

	if (useTangents && !missingTangentIndices.empty()) generate_tangents(model, missingTangentIndices);
	if (ppSteps & static_cast<uint32_t>(imp::ImportFlags::flipWindingOrder)) flip_winding_order(model.indexBuffer32);
	if (materials.size() > std::numeric_limits<uint8_t>::max()) throw std::runtime_error("glTF material count exceeds the collection format limit.");
	model.materialCount = static_cast<uint8_t>(std::max<size_t>(1, materials.size()));
	for (auto& subMesh : model.subMeshes) {
		if (useTangents) calculate_submesh_bounds(subMesh, model.vertices48, model.indexBuffer32);
		else calculate_submesh_bounds(subMesh, model.vertices32, model.indexBuffer32);
	}

	if (useTangents ? model.vertices48.size() <= static_cast<size_t>(std::numeric_limits<uint16_t>::max()) : model.vertices32.size() <= static_cast<size_t>(std::numeric_limits<uint16_t>::max())) {
		model.indexBuffer16.reserve(model.indexBuffer32.size());
		for (auto& it : model.indexBuffer32) {
			model.indexBuffer16.push_back(static_cast<uint16_t>(it));
		}
		model.indexBuffer32.clear();
	}

	scene->models.push_back(std::move(model));
}

static void construct_meshes(const GLTFData& gltf, const std::string& path, imp::Collection* scene, const uint32_t ppSteps) {
	const uint32_t meshCount = static_cast<const uint32_t>(gltf.meshes.size());
	for (uint32_t i = 0; i < meshCount; i++) {
		construct_mesh(gltf, i, path, scene, ppSteps);
	}
}

imp::GltfImporter::GltfImporter() : BaseImporter(), sourcePath() {
	extensions = { ".gltf", ".glb" };
}

imp::GltfImporter::~GltfImporter() {}

errlib::Error imp::GltfImporter::InternReadFile(const std::string& file, Collection* scene) {
	std::ifstream fileStream(file, std::ios::in | std::ios::binary);
	if (!fileStream.is_open()) return errlib::Error::FromCode(errlib::ErrorCode_missingFile, "Could not open glTF file: " + file);

	GLTFData gltf;
	const std::filesystem::path path(file);
	std::string extension = path.extension().string();
	std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
	if (extension == ".gltf") {
		Json::Reader reader;
		Json::Value json;
		if (!reader.parse(fileStream, json))
			return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, reader.getFormattedErrorMessages());
		if (!load_gltf(json, gltf, file))
			return errlib::Error::FromCode(errlib::ErrorCode_IOerror, "Could not load one or more glTF buffers: " + file);
	}
	else if (!load_glb(fileStream, gltf, file)) {
		return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "Invalid or incomplete GLB container: " + file);
	}

	try {
		construct_meshes(gltf, file, scene, impFlags);
	}
	catch (const std::bad_alloc&) {
		throw;
	}
	catch (const std::exception& exception) {
		return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, exception.what());
	}
	scene->name = path.filename().stem().string();
	sourcePath = std::filesystem::absolute(path).string();
	return errlib::Error{};
}
