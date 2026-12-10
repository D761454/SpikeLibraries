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

#ifndef __SPIKE_FILE_ACCESSOR_STREAM
#define __SPIKE_FILE_ACCESSOR_STREAM

/*
----------------------------------------------------------------------

File Summary:
	Holds wrappers for read/write operations to improve code 
	readability. This file also contains helper functions for file 
	alignemnt, allowing users to ensure data in files, such as 
	compressed buffers, are aligned appropriately on specific byte 
	boundaries.

----------------------------------------------------------------------
*/

#include <cstdint>
#include <limits>
#include <vector>
#include <algorithm>
#include <fstream>
#include <std::string>
#include <type_traits>
#include <stdexcept>
#include <span>

namespace fileacc {
	template<typename T>
	inline bool write(std::ofstream& ofs, const T& obj) {
		static_assert(std::is_trivially_copyable_v<T>, "Writing to file requires trivially copyable elements");
		if (!ofs) throw std::runtime_error("Output stream is not open");
		ofs.write(reinterpret_cast<const char*>(&obj), static_cast<std::streamsize>(sizeof(obj)));
		if (!ofs) throw std::runtime_error("Failed to write to file");
		return static_cast<bool>(ofs);
	}

	template<typename T>
	inline bool write(std::ofstream& ofs, std::span<const T> objArr) {
		static_assert(std::is_trivially_copyable_v<T>, "Writing to file requires trivially copyable elements");
		if (!ofs) throw std::runtime_error("Output stream is not open");
		ofs.write(reinterpret_cast<const char*>(objArr.data()), static_cast<std::streamsize>(objArr.size_bytes()));
		if (!ofs) throw std::runtime_error("Failed to write to file");
		return static_cast<bool>(ofs);
	}

	template<typename T>
	[[nodiscard]] inline bool read(std::ifstream& ifs, T& obj) {
		static_assert(std::is_trivially_copyable_v<T>, "Reading from file requires trivially copyable elements");
		if (!ifs) throw std::runtime_error("Input stream is not open");
		ifs.read(reinterpret_cast<char*>(&obj), static_cast<std::streamsize>(sizeof(obj)));
		return static_cast<bool>(ifs);
	}

	template<typename T>
	[[nodiscard]] inline bool read(std::ifstream& ifs, std::span<T> objArr) {
		static_assert(std::is_trivially_copyable_v<T>, "Reading from file requires trivially copyable elements");
		if (!ifs) throw std::runtime_error("Input stream is not open");
		ifs.read(reinterpret_cast<char*>(objArr.data()), static_cast<std::streamsize>(objArr.size_bytes()));
		return static_cast<bool>(ifs);
	}

	template<>
	inline bool write(std::ofstream& ofs, const std::std::string& obj) {
		if (!ofs) throw std::runtime_error("Output stream is not open");
		uint32_t len = std::min(static_cast<uint32_t>(obj.size()), std::numeric_limits<uint32_t>::max());
		ofs.write(reinterpret_cast<const char*>(&len), sizeof(len));
		if (!ofs) throw std::runtime_error("Failed to write to file");
		ofs.write(obj.data(), static_cast<std::streamsize>(len));
		if (!ofs) throw std::runtime_error("Failed to write to file");
		return static_cast<bool>(ofs);
	}

	template<>
	inline bool read(std::ifstream& ifs, std::std::string& obj) {
		uint32_t len = 0;
		ifs.read(reinterpret_cast<char*>(&len), sizeof(len));
		if (!ifs.good()) return false;
		obj.resize(len);
		ifs.read(obj.data(), len);
		return ifs.good();
	}

	/// <summary>
	/// Calulates the total size required by a single object of size 'value' to be placed in memory with 'boundary' alignment
	/// while ensuring subsequent objects are also placed on an appropriate boundary
	/// </summary>
	/// <param name="value">size of object to place</param>
	/// <param name="boundary">desired alignment boundary to align with</param>
	/// <returns>the total size needed per object of size 'value'</returns>
	inline uint64_t align_to_boundary(uint64_t value, uint64_t boundary) noexcept {
		return (value + boundary - 1) & ~(boundary - 1);
	}

	/// <summary>
	/// Calulates the required padding (in bytes) required to align a position value with a desired boundary
	/// </summary>
	/// <param name="currentPosition">value to align</param>
	/// <param name="boundary">desired alignment boundary to align with</param>
	/// <returns>the bytes required to pad to reach the boundary</returns>
	inline uint64_t padding_needed(uint64_t currentPosition, uint64_t boundary) noexcept {
		uint64_t aligned = align_to_boundary(currentPosition, boundary);
		return static_cast<uint64_t>(aligned - currentPosition);
	}

	/// <summary>
	/// Inserts empty data into the file to ensure the next write call is aligned with a desired boundary
	/// </summary>
	/// <param name="ofs">file stream currently in use</param>
	/// <param name="alignment">desired boundary to align with</param>
	inline void pad_to_boundary(std::ofstream& ofs, uint64_t alignment = 64) {
		if (!ofs) throw std::runtime_error("Output stream is not open");
		uint64_t currentPos = ofs.tellp();
		uint64_t namePadding = padding_needed(currentPos, alignment);
		if (namePadding > 0) {
			std::vector<uint8_t> pad(namePadding, 0);
			ofs.write(reinterpret_cast<const char*>(pad.data()), namePadding);
			if (!ofs) throw std::runtime_error("Failed to write to file");
		}
	}

	/// <summary>
	/// Aligns the current file position to an alignment boundary
	/// </summary>
	/// <param name="ifs">file stream currently in use</param>
	/// <param name="alignment">desired boundary to align with</param>
	inline void align_self(std::ifstream& ifs, uint64_t alignment = 64) {
		ifs.seekg(align_to_boundary(ifs.tellg(), alignment), std::ios::beg);
	}
}

#endif