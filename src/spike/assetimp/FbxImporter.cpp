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

#if defined(_USING_FBX)

#include <spike/assetimp/FbxImporter.h>

#include <string.h>
#include <exception>
#include <filesystem>
#include <memory>
#include <utility>
#include <vector>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <cstdlib>
#include <cstdint>
#include <string>

#include <spike/error.hpp>

#include <fbxsdk.h>
#include <fbxsdk/core/fbxmanager.h>
#include <fbxsdk/core/fbxobject.h>
#include <fbxsdk/core/math/fbxvector4.h>
#include <fbxsdk/fileio/fbximporter.h>
#include <fbxsdk/fileio/fbxiosettings.h>
#include <fbxsdk/fileio/fbxiosettingspath.h>
#include <fbxsdk/scene/fbxscene.h>
#include <fbxsdk/scene/geometry/fbxgeometry.h>
#include <fbxsdk/scene/geometry/fbxlayer.h>
#include <fbxsdk/scene/geometry/fbxmesh.h>
#include <fbxsdk/scene/geometry/fbxnode.h>
#include <fbxsdk/scene/geometry/fbxnodeattribute.h>
#include <fbxsdk/utils/fbxgeometryconverter.h>

#include <spike/assetimp/aivector2.h>
#include <spike/assetimp/aivector3.h>
#include <spike/assetimp/aivector4.h>
#include <spike/assetimp/aimesh.h>
#include <spike/assetimp/BaseImporter.h>
#include <spike/assetimp/ImportFlags.h>
#include <spike/assetimp/aicollection.h>

namespace {
	struct FbxManagerDeleter {
		void operator()(fbxsdk::FbxManager* manager) const noexcept {
			if (manager) manager->Destroy();
		}
	};
}

imp::FbxImporter::FbxImporter() : BaseImporter(), sourcePath() {
	extensions = { ".fbx" };
}

imp::FbxImporter::~FbxImporter() {}

namespace {
	struct Poly {
		std::vector<uint32_t> indices;
		uint32_t material;

		Poly() noexcept : indices(), material(0) {}
		Poly(const Poly& other) { *this = other; }
		~Poly() {}

		Poly& operator=(const Poly& other) {
			if (&other == this) return *this;

			if (other.indices.size() > 0) {
				indices.resize(other.indices.size());
				std::memcpy(indices.data(), other.indices.data(), other.indices.size() * sizeof(uint32_t));
			}
			else indices.clear();

			return *this;
		}

		bool operator==(const Poly& other) const {
			if (indices.size() != other.indices.size()) return false;
			for (uint32_t i = 0; i < this->indices.size(); ++i) {
				if (indices[i] != other.indices[i]) return false;
			}

			return true;
		}

		bool operator!=(const Poly& other) const {
			return !(*this == other);
		}
	};

	std::unordered_map<imp::VertexP3N3T2, uint32_t, imp::VertexHash> vertexCache;
}

static void read_normal(FbxMesh* inMesh, int32_t ctrlPtIdx, int32_t vertCounter, imp::vector3& outNormal) {
	if (inMesh->GetElementNormalCount() < 1) throw std::exception("Invalid Normal Number");

	FbxGeometryElementNormal* vertNormal = inMesh->GetElementNormal(0);
	switch (vertNormal->GetMappingMode()) {
	case FbxGeometryElement::eByControlPoint:
		switch (vertNormal->GetReferenceMode()) {
		case FbxGeometryElement::eDirect: {
			outNormal.x = static_cast<float>(vertNormal->GetDirectArray().GetAt(ctrlPtIdx).mData[0]);
			outNormal.y = static_cast<float>(vertNormal->GetDirectArray().GetAt(ctrlPtIdx).mData[1]);
			outNormal.z = static_cast<float>(vertNormal->GetDirectArray().GetAt(ctrlPtIdx).mData[2]);
		} break;
		case FbxGeometryElement::eIndexToDirect: {
			int32_t index = vertNormal->GetIndexArray().GetAt(ctrlPtIdx);
			outNormal.x = static_cast<float>(vertNormal->GetDirectArray().GetAt(index).mData[0]);
			outNormal.y = static_cast<float>(vertNormal->GetDirectArray().GetAt(index).mData[1]);
			outNormal.z = static_cast<float>(vertNormal->GetDirectArray().GetAt(index).mData[2]);
		} break;
		default:
			throw std::exception("Invalid Reference");
		} break;
	case FbxGeometryElement::eByPolygonVertex:
		switch (vertNormal->GetReferenceMode()) {
		case FbxGeometryElement::eDirect: {
			outNormal.x = static_cast<float>(vertNormal->GetDirectArray().GetAt(vertCounter).mData[0]);
			outNormal.y = static_cast<float>(vertNormal->GetDirectArray().GetAt(vertCounter).mData[1]);
			outNormal.z = static_cast<float>(vertNormal->GetDirectArray().GetAt(vertCounter).mData[2]);
		} break;
		case FbxGeometryElement::eIndexToDirect: {
			int32_t index = vertNormal->GetIndexArray().GetAt(vertCounter);
			outNormal.x = static_cast<float>(vertNormal->GetDirectArray().GetAt(index).mData[0]);
			outNormal.y = static_cast<float>(vertNormal->GetDirectArray().GetAt(index).mData[1]);
			outNormal.z = static_cast<float>(vertNormal->GetDirectArray().GetAt(index).mData[2]);
		} break;
		default:
			throw std::exception("Invalid Reference");
		} break;
	}
}

static void read_texture_coordinate(FbxMesh* inMesh, int32_t ctrlPtIdx, int32_t uvIndex, imp::vector2& outTC) {
	FbxGeometryElementUV* vertUV = inMesh->GetElementUV(0);
	switch (vertUV->GetMappingMode()) {
	case FbxGeometryElement::eByControlPoint:
		switch (vertUV->GetReferenceMode()) {
		case FbxGeometryElement::eDirect: {
			outTC.x = static_cast<float>(vertUV->GetDirectArray().GetAt(ctrlPtIdx).mData[0]);
			outTC.y = static_cast<float>(vertUV->GetDirectArray().GetAt(ctrlPtIdx).mData[1]);
		} break;
		case FbxGeometryElement::eIndexToDirect: {
			int32_t index = vertUV->GetIndexArray().GetAt(ctrlPtIdx);
			outTC.x = static_cast<float>(vertUV->GetDirectArray().GetAt(index).mData[0]);
			outTC.y = static_cast<float>(vertUV->GetDirectArray().GetAt(index).mData[1]);
		} break;
		default:
			throw std::exception("Invalid Reference");
		} break;
	case FbxGeometryElement::eByPolygonVertex:
		switch (vertUV->GetReferenceMode()) {
		case FbxGeometryElement::eDirect:
		case FbxGeometryElement::eIndexToDirect: {
			outTC.x = static_cast<float>(vertUV->GetDirectArray().GetAt(uvIndex).mData[0]);
			outTC.y = static_cast<float>(vertUV->GetDirectArray().GetAt(uvIndex).mData[1]);
		} break;
		default:
			throw std::exception("Invalid Reference");
		} break;
	}
}

static void process_ctrl_points(FbxMesh* mesh, imp::Mesh& model, bool flipUV, bool generateUV) {
	uint32_t vertexCounter = 0;
	const uint32_t polyCount = mesh->GetPolygonCount();

	uint32_t polySizeTotal = 0;
	for (uint32_t i = 0; i < polyCount; i++) {
		polySizeTotal += mesh->GetPolygonSize(i);
	}
	model.vertices32.reserve(model.vertices32.size() + polySizeTotal);
	vertexCache.reserve(vertexCache.size() + polySizeTotal);

	for (uint32_t i = 0; i < polyCount; i++) {
		const uint32_t polySize = mesh->GetPolygonSize(i);

		for (uint32_t j = 0; j < polySize; j++) {
			int32_t ctrlPtIdx = mesh->GetPolygonVertex(i, j);
			if (ctrlPtIdx < 0 || ctrlPtIdx >= mesh->GetControlPointsCount())
				throw std::runtime_error("FBX polygon references an invalid control point.");
			FbxVector4& currCtrlPoint = mesh->mControlPoints[ctrlPtIdx];
			imp::vector3 normal;
			if (mesh->GetElementNormalCount() > 0) read_normal(mesh, ctrlPtIdx, vertexCounter, normal);
			imp::vector2 uv;
			if (mesh->GetElementUVCount() > 0) read_texture_coordinate(mesh, ctrlPtIdx, mesh->GetTextureUVIndex(i, j), uv);
			if (generateUV && mesh->GetElementUVCount() == 0) uv = imp::vector2(static_cast<float>(currCtrlPoint.mData[0]), static_cast<float>(currCtrlPoint.mData[1]));
			if (flipUV) uv.y *= -1.0f;
			imp::vector3 position(
				static_cast<float>(currCtrlPoint.mData[0]),
				static_cast<float>(currCtrlPoint.mData[1]),
				static_cast<float>(currCtrlPoint.mData[2]));

			imp::VertexP3N3T2 vert = { position, normal, uv };

			if (auto it = vertexCache.find(vert); it != vertexCache.end()) {
				model.indexBuffer32.push_back(it->second);
			}
			else {
				uint32_t idx = static_cast<uint32_t>(model.vertices32.size());
				vertexCache[vert] = idx;
				model.vertices32.push_back(std::move(vert));
				model.indexBuffer32.push_back(idx);
			}
			
			++vertexCounter;
		}
	}
}

errlib::Error imp::FbxImporter::InternReadFile(const std::string& file, Collection* scene) {
	std::unique_ptr<fbxsdk::FbxManager, FbxManagerDeleter> manager(fbxsdk::FbxManager::Create());
	if (!manager) return errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "Could not create the FBX manager.");
	fbxsdk::FbxManager* lSdkManager = manager.get();
	fbxsdk::FbxIOSettings* ios = fbxsdk::FbxIOSettings::Create(lSdkManager, IOSROOT);
	if (!ios) return errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "Could not create FBX IO settings.");
	lSdkManager->SetIOSettings(ios);

	fbxsdk::FbxImporter* lImporter = fbxsdk::FbxImporter::Create(lSdkManager, "");
	if (!lImporter) return errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "Could not create the FBX importer.");
	if (!lImporter->Initialize(file.c_str(), -1, lSdkManager->GetIOSettings())) {
		return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "FBX initialization failed: " + std::string(lImporter->GetStatus().GetErrorString()));
	}

	fbxsdk::FbxScene* lScene = fbxsdk::FbxScene::Create(lSdkManager, "myScene");
	if (!lScene) return errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "Could not create the FBX scene.");
	if (!lImporter->Import(lScene))
		return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "FBX import failed: " + std::string(lImporter->GetStatus().GetErrorString()));
	lImporter->Destroy();

	fbxsdk::FbxGeometryConverter converter(lSdkManager);
	converter.Triangulate(lScene, true); // ensure all meshes are triangulated

	std::vector<fbxsdk::FbxNode*> nodeMap;
	auto findNode = [&](fbxsdk::FbxNode* node) {
		for (int32_t i = 0; i < nodeMap.size(); ++i) { if (nodeMap[i] == node) return i; }
		return -1;
		};

#pragma region SPLIT MESHES BY MATERIAL

	const int32_t geometryCount = lScene->GetGeometryCount();
	std::vector<fbxsdk::FbxMesh*> primaryMeshes;

	scene->models.reserve(geometryCount);
	for (int32_t i = 0; i < geometryCount; ++i) {
		if (fbxsdk::FbxGeometry* geo = lScene->GetGeometry(i); geo && geo->GetAttributeType() == fbxsdk::FbxNodeAttribute::eMesh) {
			if (fbxsdk::FbxMesh* mesh = fbxsdk::FbxCast<fbxsdk::FbxMesh>(geo); mesh) {
				fbxsdk::FbxNode* node = mesh->GetNode();
				if (!node) return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "FBX mesh is missing its scene node.");
				if (findNode(node) < 0) {
					nodeMap.push_back(node);
					scene->models.emplace_back();
				}
				primaryMeshes.push_back(mesh);
			}
		}
	}
	scene->models.shrink_to_fit();

	for (fbxsdk::FbxMesh* mesh : primaryMeshes) { converter.SplitMeshPerMaterial(mesh, true); }
	for (uint32_t i = 0; i < nodeMap.size(); ++i) {
		uint32_t meshCount = 0;
		for (int32_t j = 0; j < nodeMap[i]->GetNodeAttributeCount(); ++j) {
			fbxsdk::FbxNodeAttribute* attribute = nodeMap[i]->GetNodeAttributeByIndex(j);
			if (attribute && attribute->GetAttributeType() == fbxsdk::FbxNodeAttribute::eMesh) meshCount++;
		}
		scene->models[i].subMeshes.reserve(meshCount);
		scene->models[i].materialCount = static_cast<uint8_t>(std::min<uint32_t>(std::max<uint32_t>(1, meshCount), std::numeric_limits<uint8_t>::max()));
		scene->models[i].name = nodeMap[i]->GetNameOnly();
	}

#pragma endregion

	const bool useTangents = (impFlags & static_cast<uint32_t>(ImportFlags::importTangents)) || (impFlags & static_cast<uint32_t>(ImportFlags::pbrImport));
	const bool generateUV = (impFlags & static_cast<uint32_t>(ImportFlags::generateMissingUVs)) || useTangents;
	const int32_t geometryCountPS = lScene->GetGeometryCount();
	for (int32_t i = 0; i < geometryCountPS; ++i) {
		fbxsdk::FbxMesh* mesh = fbxsdk::FbxCast<fbxsdk::FbxMesh>(lScene->GetGeometry(i));
		if (!mesh) continue;

		const int32_t idx = findNode(mesh->GetNode());
		if (idx < 0 || static_cast<size_t>(idx) >= scene->models.size())
			return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "FBX mesh is not associated with an imported node.");
		Mesh& model = scene->models[static_cast<size_t>(idx)];

		SubMesh sm;
		sm.indexOffset = static_cast<uint32_t>(model.indexBuffer32.size());

		vertexCache.clear();

		process_ctrl_points(mesh, model, (impFlags & static_cast<uint32_t>(ImportFlags::flipUVs)) != 0, generateUV);

		sm.indexCount = static_cast<uint32_t>(model.indexBuffer32.size()) - sm.indexOffset;
		calculate_submesh_bounds(sm, model.vertices32, model.indexBuffer32);
		model.subMeshes.push_back(std::move(sm));
	}

	const bool generateNormals = (impFlags & static_cast<uint32_t>(ImportFlags::generateMissingNormals)) || useTangents;
	for (Mesh& model : scene->models) {
		if (impFlags & static_cast<uint32_t>(ImportFlags::flipWindingOrder)) {
			for (size_t i = 0; i + 2 < model.indexBuffer32.size(); i += 3)
				std::swap(model.indexBuffer32[i + 1], model.indexBuffer32[i + 2]);
		}
		if (generateNormals) {
			for (size_t i = 0; i + 2 < model.indexBuffer32.size(); i += 3) {
				const uint32_t i1 = model.indexBuffer32[i], i2 = model.indexBuffer32[i + 1], i3 = model.indexBuffer32[i + 2];
				if (i1 >= model.vertices32.size() || i2 >= model.vertices32.size() || i3 >= model.vertices32.size())
					return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "FBX index exceeds the vertex buffer.");
				const vector3& a = model.vertices32[i1].position;
				const vector3& b = model.vertices32[i2].position;
				const vector3& c = model.vertices32[i3].position;
				const vector3 normal = normalize(cross(b - a, c - a));
				if (model.vertices32[i1].normal == vector3()) model.vertices32[i1].normal = normal;
				if (model.vertices32[i2].normal == vector3()) model.vertices32[i2].normal = normal;
				if (model.vertices32[i3].normal == vector3()) model.vertices32[i3].normal = normal;
			}
		}
		if (useTangents) {
			model.vertices48.reserve(model.vertices32.size());
			for (const VertexP3N3T2& vertex : model.vertices32) model.vertices48.emplace_back(vertex);
			model.vertices32.clear();
			std::vector<vector3> tangent(model.vertices48.size()), bitangent(model.vertices48.size());

			for (size_t i = 0; i + 2 < model.indexBuffer32.size(); i += 3) {
				const uint32_t i1 = model.indexBuffer32[i], i2 = model.indexBuffer32[i + 1], i3 = model.indexBuffer32[i + 2];
				if (i1 >= model.vertices48.size() || i2 >= model.vertices48.size() || i3 >= model.vertices48.size())
					return errlib::Error::FromCode(errlib::ErrorCode_invalidAsset, "FBX index exceeds the vertex buffer.");
				const VertexP3N3T2T4& a = model.vertices48[i1];
				const VertexP3N3T2T4& b = model.vertices48[i2];
				const VertexP3N3T2T4& c = model.vertices48[i3];

				const float x1 = b.position.x - a.position.x, x2 = c.position.x - a.position.x;
				const float y1 = b.position.y - a.position.y, y2 = c.position.y - a.position.y;
				const float z1 = b.position.z - a.position.z, z2 = c.position.z - a.position.z;
				const float s1 = b.texCoord.x - a.texCoord.x, s2 = c.texCoord.x - a.texCoord.x;
				const float t1 = b.texCoord.y - a.texCoord.y, t2 = c.texCoord.y - a.texCoord.y;

				float r = s1 * t2 - s2 * t1;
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

				tangent[i1] += sdir; tangent[i2] += sdir; tangent[i3] += sdir;
				bitangent[i1] += tdir; bitangent[i2] += tdir; bitangent[i3] += tdir;
			}

			for (size_t i = 0; i < model.vertices48.size(); ++i) {
				const vector3& norm = model.vertices48[i].normal;
				const vector3& tan = tangent[i];
				const vector3& bit = bitangent[i];

				const vector3 tangentXYZ = normalize(tan - norm * dot(norm, tan));
				const float handedness = dot(cross(norm, tan), bit) < 0.f ? -1.f : 1.f;
				model.vertices48[i].tangent = { tangentXYZ.x, tangentXYZ.y, tangentXYZ.z, handedness };
			}
		}
	}

	for (Mesh& model : scene->models) {
		if (useTangents ? model.vertices48.size() <= static_cast<size_t>(std::numeric_limits<uint16_t>::max()) : model.vertices32.size() <= static_cast<size_t>(std::numeric_limits<uint16_t>::max())) {
			model.indexBuffer16.reserve(model.indexBuffer32.size());
			for (auto& it : model.indexBuffer32) {
				model.indexBuffer16.push_back(static_cast<uint16_t>(it));
			}
			model.indexBuffer32.clear();
		}
	}

	scene->name = std::filesystem::path(file).filename().stem().string();
	sourcePath = std::filesystem::absolute(file).string();

	return errlib::Error{};
}

#endif