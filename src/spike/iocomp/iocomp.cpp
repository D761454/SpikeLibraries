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
#include <vector>
#include <cstdint>

#include <zlib.h>
#include <../zlib-src/zconf.h>
#define ZSTD_STATIC_LINKING_ONLY
#include <zstd.h>
#include <zstd_errors.h>

#include <spike/nivector.h>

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

uint64_t iocomp::IOComp::Compress(const void* src, const uint64_t& srcSize, niVector<uint8_t>& dst, const CompressionMethod& compressionMethod) {
	if (!src || srcSize == 0 || srcSize > std::numeric_limits<size_t>::max()) {
		dst.clear();
		return 0;
	}

	const size_t sourceSize = static_cast<size_t>(srcSize);
	switch (compressionMethod) {
	case CompressionMethod::zlib: {
		if (srcSize > std::numeric_limits<uLong>::max()) break;
		const uLong sourceLength = static_cast<uLong>(srcSize);
		const uLong bound = compressBound(sourceLength);
		if (bound > dst.max_size()) break;
		dst.resize(static_cast<size_t>(bound));
		uLongf compressedSize = bound;
		if (compress(reinterpret_cast<Bytef*>(dst.data()), &compressedSize, reinterpret_cast<const Bytef*>(src), sourceLength) != Z_OK) break;
		dst.resize(static_cast<size_t>(compressedSize));
		return compressedSize;
	}
	case CompressionMethod::zstd: {
		const size_t bound = ZSTD_compressBound(sourceSize);
		if (ZSTD_isError(bound) || bound > dst.max_size()) break;
		dst.resize(bound);
		const size_t compressedSize = _zstdCtx.Compress(src, sourceSize, dst.data(), bound, 3);
		if (ZSTD_isError(compressedSize)) break;
		dst.resize(compressedSize);
		return static_cast<uint64_t>(compressedSize);
	}
	case CompressionMethod::none:
		if (sourceSize > dst.max_size()) break;
		dst.resize(sourceSize);
		std::memcpy(dst.data(), src, sourceSize);
		return srcSize;
	case CompressionMethod::lz4:
	default:
		break;
	}

	dst.clear();
	return 0;
}

uint64_t iocomp::IOComp::Compress(const void* src, const uint64_t& srcSize, void* dst, const uint64_t& dstCapacity, const CompressionMethod& compressionMethod) {
	if (!src || !dst || srcSize == 0 || dstCapacity == 0
		|| srcSize > std::numeric_limits<size_t>::max() || dstCapacity > std::numeric_limits<size_t>::max()) return 0;

	const size_t sourceSize = static_cast<size_t>(srcSize);
	const size_t destinationCapacity = static_cast<size_t>(dstCapacity);
	switch (compressionMethod) {
	case CompressionMethod::zlib: {
		if (srcSize > std::numeric_limits<uLong>::max() || dstCapacity > std::numeric_limits<uLongf>::max()) return 0;
		uLongf compressedSize = static_cast<uLongf>(dstCapacity);
		if (compress(reinterpret_cast<Bytef*>(dst), &compressedSize, reinterpret_cast<const Bytef*>(src), static_cast<uLong>(srcSize)) != Z_OK) return 0;
		return static_cast<uint64_t>(compressedSize);
	}
	case CompressionMethod::zstd: {
		const size_t compressedSize = _zstdCtx.Compress(src, sourceSize, dst, destinationCapacity, 3);
		return ZSTD_isError(compressedSize) ? 0 : static_cast<uint64_t>(compressedSize);
	}
	case CompressionMethod::none:
		if (sourceSize > destinationCapacity) return 0;
		std::memcpy(dst, src, sourceSize);
		return srcSize;
	case CompressionMethod::lz4:
	default:
		return 0;
	}
}

uint64_t iocomp::IOComp::Decompress(const void* src, const uint64_t& srcSize, void* dst, const uint64_t& expectedSize, const uint32_t& expectedCrc32, const CompressionMethod& compressionMethod) {
	if (!src || !dst || srcSize == 0 || expectedSize == 0
		|| srcSize > std::numeric_limits<size_t>::max() || expectedSize > std::numeric_limits<size_t>::max()) return 0;

	const size_t sourceSize = static_cast<size_t>(srcSize);
	const size_t outputSize = static_cast<size_t>(expectedSize);
	switch (compressionMethod) {
	case CompressionMethod::zlib: {
		if (srcSize > std::numeric_limits<uLong>::max() || expectedSize > std::numeric_limits<uLongf>::max()) return 0;
		uLongf decompressedSize = static_cast<uLongf>(expectedSize);
		if (uncompress(reinterpret_cast<Bytef*>(dst), &decompressedSize, reinterpret_cast<const Bytef*>(src), static_cast<uLong>(srcSize)) != Z_OK
			|| static_cast<uint64_t>(decompressedSize) != expectedSize) return 0;
		if (crc32(reinterpret_cast<const uint8_t*>(dst), static_cast<size_t>(decompressedSize)) != expectedCrc32) return 0;
		return static_cast<uint64_t>(decompressedSize);
	}
	case CompressionMethod::zstd: {
		const unsigned long long frameSize = ZSTD_getFrameContentSize(src, sourceSize);
		if (frameSize == ZSTD_CONTENTSIZE_ERROR || (frameSize != ZSTD_CONTENTSIZE_UNKNOWN && frameSize != expectedSize)) return 0;
		const size_t decompressedSize = _zstdCtx.Decompress(src, sourceSize, dst, outputSize);
		if (ZSTD_isError(decompressedSize) || decompressedSize != outputSize) return 0;
		if (crc32(reinterpret_cast<const uint8_t*>(dst), decompressedSize) != expectedCrc32) return 0;
		return static_cast<uint64_t>(decompressedSize);
	}
	case CompressionMethod::none:
		if (srcSize != expectedSize || crc32(reinterpret_cast<const uint8_t*>(src), sourceSize) != expectedCrc32) return 0;
		std::memcpy(dst, src, sourceSize);
		return srcSize;
	case CompressionMethod::lz4:
	default:
		return 0;
	}
}