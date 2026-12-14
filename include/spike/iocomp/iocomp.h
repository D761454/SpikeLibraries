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

#ifndef __SPIKE_IOCOMP_IOCOMP_H
#define __SPIKE_IOCOMP_IOCOMP_H

/*
----------------------------------------------------------------------

File Summary:
	Holds the methods and auxilary data required to allow users to 
	compress and decompress data to/from buffers and files.

----------------------------------------------------------------------
*/

#include <fstream>
#include <limits>
#include <memory>
#include <string_view>
#include <type_traits>
#include <vector>
#include <ios>
#include <cstdint>
#include <stdexcept>

namespace iocomp {
	namespace {
		template <typename T>
		class NoInitAllocator : public std::allocator<T> {
			template <typename U>
			struct rebind { using other = NoInitAllocator<U>; };

			template <typename U, typename... Args>
			void construct(U* p, Args&&...) noexcept {}
		};
	}

	enum class CompressionMethod : uint32_t {
		none = 0,	// raw text - YAML or uncompressed binary
		zlib = 1,	// portable
		lz4 = 2,	// reserved; currently unsupported
		zstd = 3	// best compromise speed / ratio - recommended for final builds
	};

	constexpr inline std::string_view to_string(CompressionMethod method) {
		switch (method) {
		case CompressionMethod::none: return "NONE";
		case CompressionMethod::zlib: return "ZLIB";
		case CompressionMethod::lz4: return "LZ4";
		case CompressionMethod::zstd: return "ZSTD";
		default: return "UNKNOWN";
		}
	}

	/// <summary>
	/// Calculates a crc32 value from a data buffer
	/// </summary>
	/// <param name="data">pointer to the byte buffer to calculate for</param>
	/// <param name="len">length of the byte buffer</param>
	/// <returns>crc32 value corresponding with the buffer</returns>
	const uint32_t crc32(const uint8_t* data, size_t len);
	
	/// <summary>
	/// Struct used to hold relevant data used to decompress and validate decompression of a compressed data blob
	/// </summary>
	struct CompressedDataHeader {
		CompressionMethod compressionMethod;
		uint32_t crc32;
		uint64_t uncompressedSize;
		uint64_t compressedSize;
		uint64_t dataOffset;

		CompressedDataHeader() noexcept :
			compressionMethod(CompressionMethod::none),
			crc32(0),
			uncompressedSize(0),
			compressedSize(0),
			dataOffset(0) {}

		CompressedDataHeader(const CompressionMethod compMethod, const uint32_t crc32, const uint64_t rawSize, const uint64_t compressedSize, const uint64_t offset = 0) noexcept :
			compressionMethod(compMethod),
			crc32(crc32),
			uncompressedSize(rawSize),
			compressedSize(compressedSize),
			dataOffset(offset) {}
	};
	
	/// <summary>
	/// Holding static class, contains methods for compression and decompressions using various compression algorithms
	/// </summary>
	class IOComp {
		struct ContextZSTD;
		static ContextZSTD _zstdCtx;

		static size_t Bound(const size_t& size, const CompressionMethod& compressionMethod);

	public:
		/// <summary>
		/// Used to check if zstd is available for use
		/// </summary>
		/// <returns>if zstd was able to be successfully initialised</returns>
		static bool ZSTD();

		/// <summary>
		/// Compresses a chunk of memory to a buffer using the corresponding compression method
		/// </summary>
		/// <param name="src">pointer to the data to compress</param>
		/// <param name="srcSize">size of the data to compress (in bytes)</param>
		/// <param name="dst">pointer to the destination to place the compressed data</param>
		/// <param name="dstCapacity">available size of the destination buffer in bytes; use the codec's bound when compressing</param>
		/// <param name="compressionMethod">compression method to use on the data</param>
		/// <returns>size of the compressed data, or 0 if the input, method, or destination is invalid or too small</returns>
		static size_t Compress(const void* src, const size_t& srcSize, void* dst, const size_t& dstCapacity, const CompressionMethod& compressionMethod);

		/// <summary>
		/// Compresses a chunk of memory to a byte array using the corresponding compression method
		/// </summary>
		/// <param name="src">pointer to the data to compress</param>
		/// <param name="srcSize">size of the data to compress (in bytes)</param>
		/// <param name="dst">byte array to hold the compressed data</param>
		/// <param name="compressionMethod">compression method to use on the data</param>
		/// <returns>size of the compressed data</returns>
		template<class _Alloc = std::allocator<uint8_t>>
		static size_t Compress(const void* src, const size_t& srcSize, std::vector<uint8_t, _Alloc>& dst, const CompressionMethod& compressionMethod) {
			if (!src || srcSize == 0) {
				dst.clear();
				return 0;
			}

			size_t bound = Bound(srcSize, compressionMethod);
			if (bound > dst.max_size()) return 0;
			dst.resize(bound);

			size_t compressedSize = Compress(src, srcSize, dst.data(), bound, compressionMethod);

			if (compressedSize == 0) {
				dst.clear();
				return 0;
			}

			dst.resize(compressedSize);
			return compressedSize;
		}

		/// <summary>
		/// Decompresses a compressed chunk of data to a buffer
		/// </summary>
		/// <param name="src">pointer to the compressed data</param>
		/// <param name="srcSize">size of the compressed data (in bytes)</param>
		/// <param name="dst">pointer to the buffer to store the decompressed data</param>
		/// <param name="expectedSize">expected size of the decompressed data (in bytes)</param>
		/// <param name="expectedCrc32">expected crc32 for the decompressed data, used for corruption detection</param>
		/// <param name="compressionMethod">compression method used to decompress the data, should be the same used to compress the data</param>
		/// <returns>size of the decompressed data</returns>
		static size_t Decompress(const void* src, const size_t& srcSize, void* dst, const size_t& expectedSize, const uint32_t& expectedCrc32, const CompressionMethod& compressionMethod);

		/// <summary>
		/// Decompresses a compressed chunk of data to an array of objects of type T, such as compressed vectors of structs
		/// </summary>
		/// <typeparam name="T">type of object stored in the output vector</typeparam>
		/// <param name="src">pointer to the compressed data</param>
		/// <param name="srcSize">size of the compressed data (in bytes)</param>
		/// <param name="dst">output vector holding objects of type T</param>
		/// <param name="expectedSize">expected size of the decompressed data (in bytes)</param>
		/// <param name="expectedCrc32">expected crc32 for the decompressed data, used for corruption detection</param>
		/// <param name="compressionMethod">compression method used to decompress the data, should be the same used to compress the data</param>
		/// <returns>size of the decompressed data</returns>
		template<typename T, class _Alloc = std::allocator<T>>
		static size_t Decompress(const void* src, const size_t& srcSize, std::vector<T, _Alloc>& dst, const size_t& expectedSize, const uint32_t& expectedCrc32, const CompressionMethod& compressionMethod) {
			static_assert(std::is_trivially_copyable_v<T>, "Decompressing into a vector requires trivially copyable elements");
			if (expectedSize == 0 || expectedSize % sizeof(T) != 0) {
				dst.clear();
				return 0;
			}

			const size_t elementCount = expectedSize / sizeof(T);
			if (elementCount > dst.max_size()) {
				dst.clear();
				return 0;
			}

			std::vector<T, _Alloc> decoded;
			decoded.resize(elementCount);
			const size_t decodedSize = Decompress(src, srcSize, decoded.data(), expectedSize, expectedCrc32, compressionMethod);
			if (decodedSize != expectedSize) {
				dst.clear();
				return 0;
			}
			dst.swap(decoded);
			return decodedSize;
		}
	};

	namespace internal {
		inline bool is_supported_method(CompressionMethod method) noexcept {
			return method == CompressionMethod::none || method == CompressionMethod::zlib || method == CompressionMethod::zstd;
		}

		class InputPositionGuard {
		public:
			explicit InputPositionGuard(std::ifstream& stream) : _stream(stream), _position(stream.tellg()) {}
			~InputPositionGuard() { if (_active && _position != std::streampos(-1)) restore(_stream, _position); }

			bool valid() const noexcept { return _position != std::streampos(-1); }
			std::streampos position() const noexcept { return _position; }
			void set_restore_position(std::streampos position) noexcept { _position = position; }
			bool restore_position() noexcept {
				if (_position == std::streampos(-1) || !restore(_stream, _position)) return false;
				_active = false;
				return true;
			}
			void commit() noexcept { _active = false; }

		private:
			static bool restore(std::ifstream& stream, std::streampos position) noexcept {
				try {
					stream.clear();
					stream.seekg(position);
					return stream.good();
				}
				catch (const std::ios_base::failure&) {
					return false;
				}
			}

			std::ifstream& _stream;
			std::streampos _position;
			bool _active = true;
		};

		inline bool file_size(std::ifstream& stream, std::streampos restorePosition, uint64_t& size) {
			stream.clear();
			stream.seekg(0, std::ios::end);
			if (!stream.good()) return false;
			const std::streampos end = stream.tellg();
			if (end == std::streampos(-1)) return false;
			const std::streamoff endOffset = static_cast<std::streamoff>(end);
			if (endOffset < 0) return false;
			size = static_cast<uint64_t>(endOffset);
			stream.clear();
			stream.seekg(restorePosition);
			return stream.good();
		}

		inline bool read_header(std::ifstream& stream, CompressedDataHeader& header, std::streampos& afterHeader, uint64_t& fileSize) {
			static_assert(std::is_trivially_copyable_v<CompressedDataHeader> && std::is_standard_layout_v<CompressedDataHeader>, "read_header requires trivially copyable, standard-layout type for CompressedDataHeader! CompressedDataHeader may have been modified!");

			if (!stream.good()) return false;
			stream.read(reinterpret_cast<char*>(&header), sizeof(header));
			if (!static_cast<bool>(stream)) return false;

			afterHeader = stream.tellg();
			if (afterHeader == std::streampos(-1)) return false;
			return file_size(stream, afterHeader, fileSize);
		}

		inline bool validate_payload(const CompressedDataHeader& header, uint64_t fileSize, uint64_t minimumOffset) noexcept {
			return is_supported_method(header.compressionMethod) && header.compressedSize > 0 && header.uncompressedSize > 0
				&& header.dataOffset >= minimumOffset && header.dataOffset <= fileSize
				&& header.compressedSize <= fileSize - header.dataOffset
				&& header.dataOffset <= static_cast<uint64_t>(std::numeric_limits<std::streamoff>::max())
				&& header.compressedSize <= static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max());
		}

		template<class _Alloc = std::allocator<uint8_t>>
		inline bool read_payload(std::ifstream& stream, const CompressedDataHeader& header, uint64_t fileSize, uint64_t minimumOffset, std::vector<uint8_t, _Alloc>& compressed) {
			if (!validate_payload(header, fileSize, minimumOffset) || header.compressedSize > compressed.max_size()) return false;

			stream.clear();
			stream.seekg(static_cast<std::streamoff>(header.dataOffset), std::ios::beg);
			if (!stream.good()) return false;
			compressed.resize(static_cast<size_t>(header.compressedSize));
			stream.read(reinterpret_cast<char*>(compressed.data()), static_cast<std::streamsize>(header.compressedSize));
			return stream.good() && static_cast<uint64_t>(stream.gcount()) == header.compressedSize;
		}

		inline bool seek_payload_end(std::ifstream& stream, const CompressedDataHeader& header, uint64_t fileSize, uint64_t minimumOffset) {
			if (!validate_payload(header, fileSize, minimumOffset)) return false;
			const uint64_t endOffset = header.dataOffset + header.compressedSize;
			if (endOffset > static_cast<uint64_t>(std::numeric_limits<std::streamoff>::max())) return false;
			stream.clear();
			stream.seekg(static_cast<std::streamoff>(endOffset), std::ios::beg);
			return stream.good();
		}
	}

	/// <summary>
	/// Used to compress a chunk of data and serialize it to file, where the appended data is [header][compressed blob]
	/// </summary>
	/// <param name="ofs">file stream to the file</param>
	/// <param name="source">pointer to the data to compress</param>
	/// <param name="srcSize">size of the data to compress (in bytes)</param>
	/// <param name="compressionMethod">compression method to use on the data</param>
	/// <returns>if the write was successful</returns>
	[[nodiscard]] static bool compress_to_file(std::ofstream& ofs, const void* source, const size_t& srcSize, CompressionMethod& compressionMethod) {
		static_assert(std::is_trivially_copyable_v<CompressedDataHeader> && std::is_standard_layout_v<CompressedDataHeader>, "compress_to_file requires trivially copyable, standard-layout type for CompressedDataHeader! CompressedDataHeader may have been modified!");

		if (!ofs.good() || !source || srcSize == 0 || !internal::is_supported_method(compressionMethod)) return false;
		if (compressionMethod == CompressionMethod::zstd && !IOComp::ZSTD()) compressionMethod = CompressionMethod::zlib;

		std::vector<uint8_t> compressed;
		const size_t compressedSize = IOComp::Compress(source, srcSize, compressed, compressionMethod);
		if (compressedSize == 0 || compressedSize > static_cast<size_t>(std::numeric_limits<std::streamsize>::max())) return false;
		const std::streampos position = ofs.tellp();
		if (position == std::streampos(-1)) return false;
		const std::streamoff offset = static_cast<std::streamoff>(position);
		constexpr uint64_t maxOffset = static_cast<uint64_t>(std::numeric_limits<std::streamoff>::max());
		if (offset < 0 || static_cast<uint64_t>(offset) > maxOffset - sizeof(CompressedDataHeader)
			|| compressedSize > maxOffset - static_cast<uint64_t>(offset) - sizeof(CompressedDataHeader)) return false;

		CompressedDataHeader header(compressionMethod, crc32(reinterpret_cast<const uint8_t*>(source), srcSize), static_cast<uint64_t>(srcSize), static_cast<uint64_t>(compressedSize), static_cast<uint64_t>(offset) + sizeof(CompressedDataHeader));
		if (!ofs) throw std::runtime_error("Output stream is not open");
		ofs.write(reinterpret_cast<const char*>(&header), sizeof(header));
		if (!ofs) throw std::runtime_error("Failed to write to file");
		if (!static_cast<bool>(ofs)) return false;


		ofs.write(reinterpret_cast<const char*>(compressed.data()), static_cast<std::streamsize>(compressedSize));
		return ofs.good();
	}

	/// <summary>
	/// Used to compress a chunk of data and serialize it to file, where the appended data is [header][compressed blob]
	/// </summary>
	/// <typeparam name="T">object type to compress and serialize</typeparam>
	/// <param name="ofs">file stream to the file</param>
	/// <param name="source">pointer to the data to compress</param>
	/// <param name="compressionMethod">compression method to use on the data</param>
	/// <returns>if the write was successful</returns>
	template<typename T>
	[[nodiscard]] static bool compress_to_file(std::ofstream& ofs, const T* source, CompressionMethod& compressionMethod) {
		static_assert(std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T>, "CompressToFile requires a trivially copyable, standard-layout type");
		if (!source) return false;
		return compress_to_file(ofs, static_cast<const void*>(source), sizeof(T), compressionMethod);
	}

	/// <summary>
	/// Used to decompress a chunk of data from file
	/// </summary>
	/// <typeparam name="T">type of object that should be created</typeparam>
	/// <param name="ifs">file stream to the file</param>
	/// <param name="seekBackToheader">whether to seek back to the file position just after the header or to remain after the compressed blob</param>
	/// <returns>object of type T if successful, else nullptr</returns>
	template<typename T>
	[[nodiscard]] static T* decompress_from_file(std::ifstream& ifs, bool seekBackToheader = false) {
		static_assert(std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T> && std::is_default_constructible_v<T>, "DecompressFromFile requires a default-constructible, trivially copyable, standard-layout type");
		internal::InputPositionGuard position(ifs);
		if (!position.valid()) return nullptr;

		CompressedDataHeader header;
		std::streampos afterHeader;
		uint64_t fileSize;
		if (!internal::read_header(ifs, header, afterHeader, fileSize) || header.uncompressedSize != sizeof(T)) return nullptr;
		if (seekBackToheader) position.set_restore_position(afterHeader);

		std::vector<uint8_t, NoInitAllocator<uint8_t>> compressed;
		if (!internal::read_payload(ifs, header, fileSize, static_cast<uint64_t>(static_cast<std::streamoff>(afterHeader)), compressed)) return nullptr;
		std::unique_ptr<T> object(new T());
		if (IOComp::Decompress(compressed.data(), header.compressedSize, object.get(), header.uncompressedSize, header.crc32, header.compressionMethod) != header.uncompressedSize) return nullptr;
		if (seekBackToheader && !position.restore_position()) return nullptr;
		position.commit();
		return object.release();
	}

	/// <summary>
	/// Used to decompress a chunk of data from file
	/// </summary>
	/// <param name="ifs">file stream to the file</param>
	/// <param name="dst">pointer to the buffer to store the decompressed data</param>
	/// <param name="capacity">size of the destination buffer</param>
	/// <param name="seekBackToheader">whether to seek back to the file position just after the header or to remain after the compressed blob</param>
	/// <returns>if the read and decompression were successful</returns>
	[[nodiscard]] static bool decompress_from_file(std::ifstream& ifs, void* dst, const size_t capacity, bool seekBackToheader = false) {
		internal::InputPositionGuard position(ifs);
		if (!position.valid() || !dst) return false;

		CompressedDataHeader header;
		std::streampos afterHeader;
		uint64_t fileSize;
		if (!internal::read_header(ifs, header, afterHeader, fileSize) || header.uncompressedSize > capacity) return false;
		if (seekBackToheader) position.set_restore_position(afterHeader);

		std::vector<uint8_t, NoInitAllocator<uint8_t>> compressed;
		if (!internal::read_payload(ifs, header, fileSize, static_cast<uint64_t>(static_cast<std::streamoff>(afterHeader)), compressed)) return false;
		if (IOComp::Decompress(compressed.data(), static_cast<size_t>(header.compressedSize), dst, static_cast<size_t>(header.uncompressedSize), header.crc32, header.compressionMethod) != header.uncompressedSize) return false;
		if (seekBackToheader && !position.restore_position()) return false;
		position.commit();
		return true;
	}

	/// <summary>
	/// Used to decompress a chunk of data from file
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="ifs">file stream to the file</param>
	/// <param name="dst">object vector used to store the decompressed output</param>
	/// <param name="seekBackToheader">whether to seek back to the file position just after the header or to remain after the compressed blob</param>
	/// <returns>if the read and decompression were successful</returns>
	template<typename T, class _Alloc = std::allocator<T>>
	[[nodiscard]] static bool decompress_from_file(std::ifstream& ifs, std::vector<T, _Alloc>& dst, bool seekBackToheader = false) {
		static_assert(std::is_trivially_copyable_v<T>, "Decompressing into a vector requires trivially copyable elements");
		internal::InputPositionGuard position(ifs);
		if (!position.valid()) return false;

		CompressedDataHeader header;
		std::streampos afterHeader;
		uint64_t fileSize;
		if (!internal::read_header(ifs, header, afterHeader, fileSize)) return false;
		if (seekBackToheader) position.set_restore_position(afterHeader);

		std::vector<uint8_t, NoInitAllocator<uint8_t>> compressed;
		if (!internal::read_payload(ifs, header, fileSize, static_cast<uint64_t>(static_cast<std::streamoff>(afterHeader)), compressed)) return false;
		std::vector<T, _Alloc> decoded;
		if (IOComp::Decompress(compressed.data(), static_cast<size_t>(header.compressedSize), decoded, static_cast<size_t>(header.uncompressedSize), header.crc32, header.compressionMethod) != header.uncompressedSize) return false;
		if (seekBackToheader && !position.restore_position()) return false;
		position.commit();
		dst.swap(decoded);
		return true;
	}

	/// <summary>
	/// Used to decompress a chunk of data from file, given the compressed data header for the relevant blob
	/// </summary>
	/// <param name="ifs">file stream to the file</param>
	/// <param name="dataHeader">header containing all required information to decompress the associated blob</param>
	/// <param name="dst">pointer to the buffer to store the decompressed data</param>
	/// <param name="capacity">size of the destination buffer in bytes</param>
	/// <returns>if the read and decompression were successful</returns>
	[[nodiscard]] static bool decompress_from_file(std::ifstream& ifs, const CompressedDataHeader& dataHeader, void* dst, size_t capacity) {
		internal::InputPositionGuard position(ifs);
		if (!position.valid() || !dst || dataHeader.uncompressedSize > capacity) return false;
		uint64_t fileSize;
		if (!internal::file_size(ifs, position.position(), fileSize)) return false;

		std::vector<uint8_t, NoInitAllocator<uint8_t>> compressed;
		if (!internal::read_payload(ifs, dataHeader, fileSize, 0, compressed)) return false;
		if (IOComp::Decompress(compressed.data(), static_cast<size_t>(dataHeader.compressedSize), dst, static_cast<size_t>(dataHeader.uncompressedSize), dataHeader.crc32, dataHeader.compressionMethod) != dataHeader.uncompressedSize) return false;
		position.commit();
		return true;
	}

	/// <summary>
	/// Used to decompress a chunk of data from file, given the compressed data header for the relevant blob
	/// </summary>
	/// <typeparam name="T"></typeparam>
	/// <param name="ifs">file stream to the file</param>
	/// <param name="dataHeader">header containing all required information to decompress the associated blob</param>
	/// <param name="dst">object vector used to store the decompressed output</param>
	/// <returns>if the read and decompression were successful</returns>
	template<typename T, class _Alloc = std::allocator<T>>
	[[nodiscard]] static bool decompress_from_file(std::ifstream& ifs, const CompressedDataHeader& dataHeader, std::vector<T, _Alloc>& dst) {
		static_assert(std::is_trivially_copyable_v<T>, "Decompressing into a vector requires trivially copyable elements");
		internal::InputPositionGuard position(ifs);
		if (!position.valid()) return false;
		uint64_t fileSize;
		if (!internal::file_size(ifs, position.position(), fileSize)) return false;

		std::vector<uint8_t, NoInitAllocator<uint8_t>> compressed;
		if (!internal::read_payload(ifs, dataHeader, fileSize, 0, compressed)) return false;
		std::vector<T, _Alloc> decoded;
		if (IOComp::Decompress(compressed.data(), static_cast<size_t>(dataHeader.compressedSize), decoded, static_cast<size_t>(dataHeader.uncompressedSize), dataHeader.crc32, dataHeader.compressionMethod) != dataHeader.uncompressedSize) return false;
		position.commit();
		dst.swap(decoded);
		return true;
	}

	/// <summary>
	/// The method allows the user to seek ahead within a file when compressed data headers and compressed data blobs are located next to one another in sequence
	/// </summary>
	/// <param name="ifs">file stream to the file</param>
	/// <returns>if the seek ahead was successful</returns>
	static bool seek_ahead_in_file(std::ifstream& ifs) {
		internal::InputPositionGuard position(ifs);
		if (!position.valid()) return false;

		CompressedDataHeader header;
		std::streampos afterHeader;
		uint64_t fileSize;
		if (!internal::read_header(ifs, header, afterHeader, fileSize)
			|| !internal::seek_payload_end(ifs, header, fileSize, static_cast<uint64_t>(static_cast<std::streamoff>(afterHeader)))) return false;
		position.commit();
		return true;
	}
}

#endif