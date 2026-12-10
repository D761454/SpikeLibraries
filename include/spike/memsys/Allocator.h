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

#ifndef __MEMORY_SYSTEM_ALLOCATOR_H
#define __MEMORY_SYSTEM_ALLOCATOR_H

/*
----------------------------------------------------------------------

File Summary:
	Holds generic memory functions used throughout memsys

----------------------------------------------------------------------
*/

#include <cstdint>
#include <cstdarg>
#include <cassert>
#include <string_view>

#include <spike/error.hpp>

namespace memsys {
	inline constexpr const bool is_power_of_two(const size_t value) noexcept {
		return value > 0 && (value & (value - 1)) == 0;
	}

	inline constexpr bool checked_add(size_t left, size_t right, size_t& result) noexcept {
		if (right > static_cast<size_t>(-1) - left) return false;
		result = left + right;
		return true;
	}

	/// <summary>
	/// Calculates the size required by an object of size 'value' with alignment 'alignment' 
	/// returning the total size needed to place objects of that size subsequently in memory while respecting alignment
	/// </summary>
	/// <param name="value">size of the object to align</param>
	/// <param name="alignment">alignemnt required by the object</param>
	/// <returns>memory space required to house the object while respecting alignment</returns>
	inline constexpr const size_t align_up(size_t value, size_t alignment) {
		assert(is_power_of_two(alignment) && "Alignment must be power of 2, or 1");
		return (value + alignment - 1) & ~(alignment - 1);
	}

	/// <summary>
	/// Used to get the offset needed to align ptr in memory based on adjustment
	/// </summary>
	/// <param name="ptr">pointer to the memory location to align</param>
	/// <param name="alignment">desired alignment for an object at ptr</param>
	/// <param name="outSize">amount of bytes needed to shift ptr by to correctly align it</param>
	/// <returns>if the adjustment was valid</returns>
	[[nodiscard]] inline errlib::Error get_adjustment(uintptr_t ptr, size_t alignment, size_t& outSize) {
		if (!is_power_of_two(alignment))
			return errlib::Error::FromCode(errlib::ErrorCode_invalidArgument, "Alignment must be a power of 2, or 1");

		size_t adjustment = alignment - (ptr & (alignment - 1));
		if (adjustment == alignment) outSize = 0;
		else outSize = adjustment;
		return errlib::Error();
	}

	/// <summary>
	/// Used to shift an address' position to ensure memory alignment
	/// </summary>
	/// <param name="ptr">pointer to the memory location to align</param>
	/// <param name="alignment">desired alignment for an object at ptr</param>
	/// <param name="outPtr">returned aligned pointer</param>
	/// <returns>if the alignment was valid</returns>
	[[nodiscard]] inline errlib::Error align_forward(uintptr_t ptr, size_t alignment, uintptr_t& outPtr) {
		if (!is_power_of_two(alignment))
			return errlib::Error::FromCode(errlib::ErrorCode_invalidArgument, "Alignment must be a power of 2, or 1");

		size_t adjustment = alignment - (ptr & (alignment - 1));
		if (adjustment == alignment) outPtr = ptr;
		else outPtr = ptr + adjustment;
		return errlib::Error();
	}

#if _DEBUG
	inline constexpr uint32_t kCheckVal = 0xDEADBEEF; // 3735928559U
#endif

	struct MemoryHeader {
		size_t size;
#if _DEBUG
		const uint32_t checkVal = kCheckVal;
#endif

		MemoryHeader(size_t size) noexcept : size(size) {}
		~MemoryHeader() = default;
	};

	/// <summary>
	/// Determines if a pointer is situated between 2 memory positions
	/// </summary>
	/// <param name="ptr">pointer to check</param>
	/// <param name="start">lower bound for the range check</param>
	/// <param name="end">upper bound for the range check</param>
	/// <returns>if the pointer is located between start and end</returns>
	inline bool is_pointer_owned(const void* ptr, const uintptr_t start, const uintptr_t end) {
		if (!ptr) return false;
		assert(start != end && "Cannot check ownership within a memory region of range 0 (start == end)");

		const uintptr_t objAddr = reinterpret_cast<uintptr_t>(ptr);
		return (objAddr >= start && objAddr < end);
	}

	using LogCallback = void (*)(std::string_view message, void* userData) noexcept;

	class Allocator {
	private:
		inline static LogCallback _logCallback = nullptr;
		inline static void* _logUserData = nullptr;

	protected:
		inline static void Report(std::string_view message) noexcept {
			if (_logCallback)
				_logCallback(message, _logUserData);
		}

	public:
		static void SetLogCallback(LogCallback callback, void* userData = nullptr) noexcept {
			_logCallback = callback;
			_logUserData = userData;
		}
	};
}

#endif