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

#include <spike/iocomp/iocomp.h>

#include <algorithm>
#include <cstring>
#include <limits>
#include <mutex>
#include <cstdint>

#include <zlib.h>
#include <../zlib-src/zconf.h>
#define ZSTD_STATIC_LINKING_ONLY
#include <zstd.h>
#include <zstd_errors.h>

const uint32_t iocomp::crc32(const uint8_t* data, size_t len) {
	if (!data && len != 0) return 0;

	uLong crc = ::crc32(0L, Z_NULL, 0);
	while (len != 0) {
		const uInt chunkSize = static_cast<uInt>((std::min)(len, static_cast<size_t>(std::numeric_limits<uInt>::max())));
		crc = ::crc32(crc, reinterpret_cast<const Bytef*>(data), chunkSize);
		data += chunkSize;
		len -= chunkSize;
	}
	return static_cast<uint32_t>(crc);
}

struct iocomp::IOComp::ContextZSTD {
	ContextZSTD() : p_cctx(ZSTD_createCCtx()), p_dctx(ZSTD_createDCtx()) {
		if (p_cctx && p_dctx) {
			_ready = !ZSTD_isError(ZSTD_CCtx_setParameter(p_cctx, ZSTD_c_compressionLevel, 3))
				&& !ZSTD_isError(ZSTD_CCtx_setParameter(p_cctx, ZSTD_c_checksumFlag, 1));
		}
	}

	~ContextZSTD() {
		if (p_cctx) ZSTD_freeCCtx(p_cctx);
		if (p_dctx) ZSTD_freeDCtx(p_dctx);
	}

	size_t Compress(const void* src, size_t srcSize, void* dst, size_t dstSize, int32_t level) const {
		if (!_ready) return ZSTD_error_memory_allocation;
		std::lock_guard<std::mutex> lock(_mutex);
		return ZSTD_compressCCtx(p_cctx, dst, dstSize, src, srcSize, level);
	}

	size_t Decompress(const void* src, size_t srcSize, void* dst, size_t dstSize) const {
		if (!_ready) return ZSTD_error_memory_allocation;
		std::lock_guard<std::mutex> lock(_mutex);
		return ZSTD_decompressDCtx(p_dctx, dst, dstSize, src, srcSize);
	}

	bool ok() const noexcept { return _ready; }

private:
	ZSTD_CCtx* const p_cctx;
	ZSTD_DCtx* const p_dctx;
	bool _ready = false;
	mutable std::mutex _mutex;
};

iocomp::IOComp::ContextZSTD iocomp::IOComp::_zstdCtx = iocomp::IOComp::ContextZSTD();

bool iocomp::IOComp::ZSTD() {
	return _zstdCtx.ok();
}

size_t iocomp::IOComp::Bound(const size_t& size, const CompressionMethod& compressionMethod) {
	switch (compressionMethod) {
	case CompressionMethod::zlib: {
		if (size > std::numeric_limits<uLong>::max()) break;
		const uLong sourceLength = static_cast<uLong>(size);
		const uLong bound = compressBound(sourceLength);
		return static_cast<size_t>(bound);
	}
	case CompressionMethod::zstd: {
		const size_t bound = ZSTD_compressBound(size);
		if (ZSTD_isError(bound)) break;
		return bound;
	}
	case CompressionMethod::none:
		return size;
	case CompressionMethod::lz4:
	default:
		break;
	}
	return 0;
}

size_t iocomp::IOComp::Compress(const void* src, const size_t& srcSize, void* dst, const size_t& dstCapacity, const CompressionMethod& compressionMethod) {
	if (!src || !dst || srcSize == 0 || dstCapacity == 0) return 0;

	switch (compressionMethod) {
	case CompressionMethod::zlib: {
		if (srcSize > std::numeric_limits<uLong>::max() || dstCapacity > std::numeric_limits<uLongf>::max()) return 0;
		uLongf compressedSize = static_cast<uLongf>(dstCapacity);
		if (compress(reinterpret_cast<Bytef*>(dst), &compressedSize, reinterpret_cast<const Bytef*>(src), static_cast<uLong>(srcSize)) != Z_OK) return 0;
		return static_cast<size_t>(compressedSize);
	}
	case CompressionMethod::zstd: {
		const size_t compressedSize = _zstdCtx.Compress(src, srcSize, dst, dstCapacity, 3);
		return ZSTD_isError(compressedSize) ? 0 : compressedSize;
	}
	case CompressionMethod::none:
		if (srcSize > dstCapacity) return 0;
		std::memcpy(dst, src, srcSize);
		return srcSize;
	case CompressionMethod::lz4:
	default:
		return 0;
	}
}

size_t iocomp::IOComp::Decompress(const void* src, const size_t& srcSize, void* dst, const size_t& expectedSize, const uint32_t& expectedCrc32, const CompressionMethod& compressionMethod) {
	if (!src || !dst || srcSize == 0 || expectedSize == 0) return 0;

	switch (compressionMethod) {
	case CompressionMethod::zlib: {
		if (srcSize > std::numeric_limits<uLong>::max() || expectedSize > std::numeric_limits<uLongf>::max()) return 0;
		uLongf decompressedSize = static_cast<uLongf>(expectedSize);
		if (uncompress(reinterpret_cast<Bytef*>(dst), &decompressedSize, reinterpret_cast<const Bytef*>(src), static_cast<uLong>(srcSize)) != Z_OK
			|| static_cast<size_t>(decompressedSize) != expectedSize) return 0;
		if (crc32(reinterpret_cast<const uint8_t*>(dst), static_cast<size_t>(decompressedSize)) != expectedCrc32) return 0;
		return static_cast<size_t>(decompressedSize);
	}
	case CompressionMethod::zstd: {
		const unsigned long long frameSize = ZSTD_getFrameContentSize(src, srcSize);
		if (frameSize == ZSTD_CONTENTSIZE_ERROR || (frameSize != ZSTD_CONTENTSIZE_UNKNOWN && frameSize != expectedSize)) return 0;
		const size_t decompressedSize = _zstdCtx.Decompress(src, srcSize, dst, expectedSize);
		if (ZSTD_isError(decompressedSize) || decompressedSize != expectedSize) return 0;
		if (crc32(reinterpret_cast<const uint8_t*>(dst), decompressedSize) != expectedCrc32) return 0;
		return decompressedSize;
	}
	case CompressionMethod::none:
		if (srcSize != expectedSize || crc32(reinterpret_cast<const uint8_t*>(src), srcSize) != expectedCrc32) return 0;
		std::memcpy(dst, src, srcSize);
		return srcSize;
	case CompressionMethod::lz4:
	default:
		return 0;
	}
}