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

#ifndef __ASSET_IMP_IMPORT_FLAGS_H
#define __ASSET_IMP_IMPORT_FLAGS_H

#include <cstdint>

namespace imp {
	/// <summary>
	/// flags used on import, modifying what data is read, generated or modifying the data post parsing
	/// </summary>
	enum class ImportFlags : uint32_t {
		none = 0,
		triangulateFaces = 1 << 0, // if a mesh does not have triangular faces, and they are desired, imported meshes will have extra indices added to ensure triangular faces
		pbrImport = 1 << 1, // data is loaded in as (position, normal, uv, tangent)
		importTangents = 1 << 2, // import tangents if present, or generates them if not (generates missing UVs or Normals if needed, if neither are present, will not generate tangents)
		importColours = 1 << 3, // (currently unavailable with the current buffers) imports vertex colours
		vec3UVs = 1 << 4, // imports UVs as vector3 data
		generateMissingNormals = 1 << 5, 
		generateMissingUVs = 1 << 6,
		importMeshes = 1 << 7, // import all meshes from the asset file, if meshes are present
		importTextures = 1 << 8, // import textures from the asset file, if textures are referenced
		importAnimations = 1 << 9, // import animations form the asset file, if animations ore present
		splitLargeMeshes = 1 << 10, // splits a large mesh into many sub meshes (meshes are already split by material, this will divide/split the buffers)
		improveCacheLocality = 1 << 11, // reorders vertices and indices to improve fetching (mesh optimization)
		populateArmatureData = 1 << 12,
		flipUVs = 1 << 13, // flips UVs along the Y axis
		flipWindingOrder = 1 << 14, // swaps the last 2 indexes every 3 to swap winding order
		flipTextureYOnImport = 1 << 15, // flips a texture on the Y during import
	};
}

#endif