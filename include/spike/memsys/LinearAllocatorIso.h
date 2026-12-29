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

#ifndef __MEMORY_SYSTEM_ARENA_ALLOCATOR_ISO_H
#define __MEMORY_SYSTEM_ARENA_ALLOCATOR_ISO_H

/*
----------------------------------------------------------------------

File Summary:
	LinearAllocator class - allocator used to provide / allocate memory
	in a linear fashion, whereby memory may not be freed individually.

----------------------------------------------------------------------
*/

#if defined (_WIN32) || defined(__linux__)
#include <malloc.h>
#elif defined(__APPLE__)
#include <stdlib.h>
#endif
#include <memory>
#include <utility>
#include <cstddef>
#include <cstdarg>
#include <string>

#include <spike/error.hpp>

#include "Allocator.h"

namespace memsys {
	/// <summary>
	/// This is an arena allocator working in a linear fashion. You may only allocate memory, but not free it individually.
	/// You must free all memory at once by calling Reset().
	/// This is useful for temporary memory that is only needed for a short time, such as during a single frame.
	/// Object dtors must be handled manually as the stack can hold many different object types!
	/// </summary>
	class LinearAllocatorIso : Allocator {
	private:
		size_t _allocationCount;
		size_t _allocatedMemory;

		void* _memoryBase;
		const size_t _memorySize;

	public:
		LinearAllocatorIso(const size_t memorySize) : _memoryBase(malloc(memorySize)), _memorySize(memorySize), _allocationCount(0), _allocatedMemory(0) {
			if (!_memoryBase)
				Report("LinearAllocator: memory base is nullptr! malloc failure!");
			if (memorySize == 0)
				Report("LinearAllocatorIso: memory size is 0!");
		}

		~LinearAllocatorIso() { 
			Reset();

			free(_memoryBase);
			_memoryBase = nullptr;
		}

		/// <summary>
		/// Allocate a memory chunk of size with the specified alignment
		/// </summary>
		/// <param name="size">size of memory chunk to allocate</param>
		/// <param name="alignment">alignment of object within memory chunk</param>
		/// <returns>pointer to the memory chunk or nullptr if it could not be allocated</returns>
		[[nodiscard]] void* Allocate(size_t size, size_t alignment = alignof(std::max_align_t));

		/// <summary>
		/// Allocate a memory chunk of sizeof T, ensuring alignment of T is satisfied
		/// </summary>
		/// <typeparam name="T"></typeparam>
		/// <returns>pointer to the allocated object or nulltpr if it could not be allocated</returns>
		template<typename T, typename... Args>
		[[nodiscard]] T* Allocate(Args&&... args);

		/// <summary>
		/// Allocate a memory chunk of size with the specified alignment
		/// </summary>
		/// <param name="size">size of memory chunk to allocate</param>
		/// <param name="alignment">alignment of object within memory chunk</param>
		/// <returns>pointer to the memory chunk or nullptr if it could not be allocated, paired with an error 
		/// output, allowing identification of the cause of an allocation failure</returns>
		[[nodiscard]] std::pair<void*, errlib::Error> CheckedAllocate(size_t size, size_t alignment = alignof(std::max_align_t));

		/// <summary>
		/// Allocate a memory chunk of sizeof T, ensuring alignment of T is satisfied
		/// </summary>
		/// <typeparam name="T"></typeparam>
		/// <returns>pointer to the allocated object or nulltpr if it could not be allocated, paired with an error 
		/// output, allowing identification of the cause of an allocation failure</returns>
		template<typename T, typename... Args>
		[[nodiscard]] std::pair<T*, errlib::Error> CheckedAllocate(Args&&... args);

		/// <summary>
		/// Resets the allocators memory usage and allocation count pointers to 0
		/// </summary>
		void Reset() noexcept {
			_allocatedMemory = 0;
			_allocationCount = 0;
		}

		inline const void* GetMemoryBase() const { return _memoryBase; }
		inline const size_t GetAllocationCount() const noexcept { return _allocationCount; }
		inline const size_t GetAllocatedMemory() const noexcept { return _allocatedMemory; }
		inline const size_t GetMemorySize() const noexcept { return _memorySize; }

		LinearAllocatorIso(const LinearAllocatorIso&) = delete;
		LinearAllocatorIso(LinearAllocatorIso&&) = delete;
	};

	using BumpAllocatorIso = LinearAllocatorIso;
	using ArenaAllocatorIso = LinearAllocatorIso;

#pragma region Implementation

	void* LinearAllocatorIso::Allocate(size_t size, size_t alignment) {
		if (!_memoryBase || size <= 0)
			return nullptr;

		unsigned char* currentAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t adjustment;
		if (!get_adjustment(reinterpret_cast<uintptr_t>(currentAddress), alignment, adjustment).ok())
			return nullptr;

		size_t allocationSize;
		if (!checked_add(size, adjustment, allocationSize) || allocationSize > _memorySize - _allocatedMemory)
			return nullptr;

		currentAddress += adjustment;

		_allocatedMemory += allocationSize;
		_allocationCount++;

		return reinterpret_cast<void*>(currentAddress);
	}

	template<typename T, typename... Args>
	T* LinearAllocatorIso::Allocate(Args&&... args) {
		if (!_memoryBase)
			return nullptr;

		const size_t size = sizeof(T);

		unsigned char* currentAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t adjustment;
		if (!get_adjustment(reinterpret_cast<uintptr_t>(currentAddress), alignof(T), adjustment).ok())
			return nullptr;

		size_t allocationSize;
		if (!checked_add(size, adjustment, allocationSize) || allocationSize > _memorySize - _allocatedMemory)
			return nullptr;

		currentAddress += adjustment;

		_allocatedMemory += allocationSize;
		_allocationCount++;

		try {
			return std::construct_at(reinterpret_cast<T*>(currentAddress), std::forward<Args>(args)...);
		}
		catch (...) {
			--_allocationCount;
			_allocatedMemory -= allocationSize;

			throw;
		}
		return nullptr;
	}

	std::pair<void*, errlib::Error> LinearAllocatorIso::CheckedAllocate(size_t size, size_t alignment) {
		if (!_memoryBase || size <= 0)
			return { nullptr, !_memoryBase ? errlib::Error::FromCode(errlib::ErrorCode_attemptingUseOfNullptr, "LinearAllocatorIso.CheckedAllocate: memory base is nullptr!") : errlib::Error(errlib::ErrorCode_invalidArgument, "LinearAllocatorIso.CheckedAllocate: allocation size must be > 0!") };

		unsigned char* currentAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t adjustment;
		if (auto ex = get_adjustment(reinterpret_cast<uintptr_t>(currentAddress), alignment, adjustment); !ex.ok())
			return { nullptr, ex };

		size_t allocationSize;
		if (!checked_add(size, adjustment, allocationSize) || allocationSize > _memorySize - _allocatedMemory)
			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "LinearAllocatorIso.CheckedAllocate: attempting allocation of size: " + std::to_string(size) + " would overflow the allocators memory!") };

		currentAddress += adjustment;

		_allocatedMemory += allocationSize;
		_allocationCount++;

		return { reinterpret_cast<void*>(currentAddress), errlib::Error() };
	}

	template<typename T, typename... Args>
	std::pair<T*, errlib::Error> LinearAllocatorIso::CheckedAllocate(Args&&... args) {
		if (!_memoryBase)
			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_attemptingUseOfNullptr, "LinearAllocatorIso.CheckedAllocate: memory base is nullptr!") };

		const size_t size = sizeof(T);

		unsigned char* currentAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t adjustment;
		if (auto ex = get_adjustment(reinterpret_cast<uintptr_t>(currentAddress), alignof(T), adjustment); !ex.ok())
			return { nullptr, ex };

		size_t allocationSize;
		if (!checked_add(size, adjustment, allocationSize) || allocationSize > _memorySize - _allocatedMemory)
			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "LinearAllocatorIso.CheckedAllocate: attempting allocation of size: " + std::to_string(size) + " would overflow the allocators memory!") };

		currentAddress += adjustment;

		_allocatedMemory += allocationSize;
		_allocationCount++;

		try {
			return { std::construct_at(reinterpret_cast<T*>(currentAddress), std::forward<Args>(args)...), errlib::Error() };
		}
		catch (...) {
			--_allocationCount;
			_allocatedMemory -= allocationSize;

			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_unknown, "LinearAllocatorIso.CheckedAllocate: objects construction failed!") };
		}
	}

#pragma endregion

}

#endif