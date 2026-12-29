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

#ifndef __MEMORY_SYSTEM_STACK_ALLOCATOR_ISO_H
#define __MEMORY_SYSTEM_STACK_ALLOCATOR_ISO_H

/*
----------------------------------------------------------------------

File Summary:
	StackAllocator class - allocator used to provide / allocate memory
	in a stack like manner. Memory can be allocated and freed in a
	last-in, first-out manner.

----------------------------------------------------------------------
*/

#if defined (_WIN32) || defined(__linux__)
#include <malloc.h>
#elif defined(__APPLE__)
#include <stdlib.h>
#endif
#include <memory>
#include <utility>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <cstdarg>
#include <cassert>
#include <string>
#include <stdexcept>
#include <exception>

#include <spike/error.hpp>

#include "Allocator.h"

namespace memsys {
	/// <summary>
	/// This is an allocator that behaves like a stack.
	/// You can push (allocate) and pop (free) memory in LIFO (Last-In, First-Out) order.
	/// Object dtors must be handled manually as the stack can hold many different object types!
	/// </summary>
	class StackAllocatorIso : Allocator {
	private:
		size_t _allocationCount;
		size_t _allocatedMemory;

		const void* _memoryBase;
		const size_t _memorySize;

		uintptr_t _start;
		uintptr_t _end;

		std::vector<void*> _stack;
		std::vector<void*> _toFree;

		bool ReserveStackEntry() noexcept {
			if (_stack.size() == _stack.max_size()) return false;
			try {
				_stack.reserve(_stack.size() + 1);
				return true;
			}
			catch (const std::bad_alloc&) {
				return false;
			}
			catch (const std::length_error&) {
				return false;
			}
		}

		bool ReserveDeferredFreeEntry() noexcept {
			if (_toFree.size() == _toFree.max_size()) return false;
			try {
				_toFree.reserve(_toFree.size() + 1);
				return true;
			}
			catch (const std::bad_alloc&) {
				return false;
			}
			catch (const std::length_error&) {
				return false;
			}
		}

		bool CalculateAllocationSize(size_t headerAdjustment, size_t headerSize, size_t offsetStorageSize, size_t objectAdjustment, size_t objectSize, size_t& totalSize) const noexcept {
			return checked_add(headerAdjustment, headerSize, totalSize)
				&& checked_add(totalSize, offsetStorageSize, totalSize)
				&& checked_add(totalSize, objectAdjustment, totalSize)
				&& checked_add(totalSize, objectSize, totalSize)
				&& _allocatedMemory <= _memorySize
				&& totalSize <= _memorySize - _allocatedMemory;
		}

	public:
		StackAllocatorIso(const size_t memorySize) : 
			_memoryBase(malloc(memorySize)), 
			_memorySize(memorySize), 
			_allocationCount(0), 
			_allocatedMemory(0),
			_start(reinterpret_cast<uintptr_t>(_memoryBase) + (sizeof(MemoryHeader) + sizeof(uintptr_t))),
			_end(reinterpret_cast<uintptr_t>(_memoryBase) + memorySize)
		{
			if (!_memoryBase) {
				Report("StackAllocatorIso: memory base is nullptr! malloc failure!");
				_start = 0;
				_end = 0;
				return;
			}

			_start = reinterpret_cast<uintptr_t>(_memoryBase) + (sizeof(MemoryHeader) + sizeof(uintptr_t));
			_end = reinterpret_cast<uintptr_t>(_memoryBase) + memorySize;
		}

		~StackAllocatorIso() { 
			Reset();

			free(const_cast<void*>(_memoryBase));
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
		/// Removes the allocated memory for the chunk at ptr, decrementing the allocation count and memory usage. 
		/// If the chunk if not at the back of the stack, it is added to a free list for handling on a subsequent free call.
		/// </summary>
		/// <param name="ptr">pointer to the memory chunk to be freed</param>
		/// <returns>if the free was a success</returns>
		bool Free(void* ptr);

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
		/// <typeparam name="...Args"></typeparam>
		/// <param name="...args">Arguments to be supplied to the constructor of T</param>
		/// <returns>Pointer to T or nullptr if it could not be allocated, paired with an error 
		/// output, allowing identification of the cause of an allocation failure</returns>
		template<typename T, typename... Args>
		[[nodiscard]] std::pair<T*, errlib::Error> CheckedAllocate(Args&&... args);

		/// <summary>
		/// Removes the allocated memory for the chunk at ptr, decrementing the allocation count and memory usage. 
		/// If the chunk if not at the back of the stack, it is added to a free list for handling on a subsequent free call.
		/// </summary>
		/// <param name="ptr">pointer to the memory chunk to be freed</param>
		/// <returns>an error code holding if the free had an error</returns>
		errlib::Error CheckedFree(void* ptr);

		/// <summary>
		/// Sets the memory usage and allocation count to 0, clearing the stack and toFree lists.
		/// </summary>
		void Reset() noexcept;

		inline const void* GetMemoryBase() const { return _memoryBase; }
		inline const size_t GetAllocationCount() const noexcept { return _allocationCount; }
		inline const size_t GetAllocatedMemory() const noexcept { return _allocatedMemory; }
		inline const size_t GetMemorySize() const noexcept { return _memorySize; }

		inline const uintptr_t GetStart() const noexcept { return _start; }
		inline const uintptr_t GetEnd() const noexcept { return _end; }

		StackAllocatorIso(const StackAllocatorIso&) = delete;
		StackAllocatorIso(StackAllocatorIso&&) = delete;
	};

#pragma region Implementation

	void* StackAllocatorIso::Allocate(size_t size, size_t alignment) {
		if (!_memoryBase || size <= 0) return nullptr;

		const size_t headerSize = sizeof(MemoryHeader);
		const size_t offsetStorageSize = sizeof(uintptr_t);

		unsigned char* baseAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t headerAdjustment;
		if (!get_adjustment(reinterpret_cast<uintptr_t>(baseAddress), alignof(MemoryHeader), headerAdjustment).ok())
			return nullptr;

		unsigned char* headerAddress = baseAddress + headerAdjustment;

		unsigned char* offsetStorageAddress = headerAddress + headerSize;

		unsigned char* objectAddress = offsetStorageAddress + offsetStorageSize;
		size_t objectAdjustment;
		if (!get_adjustment(reinterpret_cast<uintptr_t>(objectAddress), alignment, objectAdjustment).ok())
			return nullptr;

		objectAddress += objectAdjustment;

		size_t totalSize;
		if (!CalculateAllocationSize(headerAdjustment, headerSize, offsetStorageSize, objectAdjustment, size, totalSize) || !ReserveStackEntry())
			return nullptr;

		MemoryHeader* mH = std::construct_at(reinterpret_cast<MemoryHeader*>(headerAddress), totalSize);

		uintptr_t offsetToHeader = reinterpret_cast<uintptr_t>(objectAddress) - reinterpret_cast<uintptr_t>(mH);
		*reinterpret_cast<uintptr_t*>(objectAddress - offsetStorageSize) = offsetToHeader;

		void* ptr = reinterpret_cast<void*>(objectAddress);
		_stack.push_back(ptr);
		_allocatedMemory += totalSize;
		_allocationCount++;

		return ptr;
	}

	template<typename T, typename... Args>
	T* StackAllocatorIso::Allocate(Args&&... args) {
		if (!_memoryBase) return nullptr;

		const size_t objectSize = sizeof(T);
		const size_t headerSize = sizeof(MemoryHeader);
		const size_t objectAlignment = alignof(T);
		const size_t offsetStorageSize = sizeof(uintptr_t);

		unsigned char* baseAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t headerAdjustment; 
		if (!get_adjustment(reinterpret_cast<uintptr_t>(baseAddress), alignof(MemoryHeader), headerAdjustment).ok())
			return nullptr;

		unsigned char* headerAddress = baseAddress + headerAdjustment;

		unsigned char* offsetStorageAddress = headerAddress + headerSize;

		unsigned char* objectAddress = offsetStorageAddress + offsetStorageSize;
		size_t objectAdjustment;
		if (!get_adjustment(reinterpret_cast<uintptr_t>(objectAddress), objectAlignment, objectAdjustment).ok())
			return nullptr;

		objectAddress += objectAdjustment;

		size_t totalSize;
		if (!CalculateAllocationSize(headerAdjustment, headerSize, offsetStorageSize, objectAdjustment, objectSize, totalSize) || !ReserveStackEntry())
			return nullptr;

		MemoryHeader* mH = std::construct_at(reinterpret_cast<MemoryHeader*>(headerAddress), totalSize);

		uintptr_t offsetToHeader = reinterpret_cast<uintptr_t>(objectAddress) - reinterpret_cast<uintptr_t>(mH);
		*reinterpret_cast<uintptr_t*>(objectAddress - offsetStorageSize) = offsetToHeader;

		_stack.push_back(reinterpret_cast<void*>(objectAddress));
		_allocatedMemory += totalSize;
		_allocationCount++;

		try {
			return std::construct_at(reinterpret_cast<T*>(objectAddress), std::forward<Args>(args)...);
		}
		catch (...) {
			--_allocationCount;
			_allocatedMemory -= totalSize;

			_stack.pop_back();

			throw;
		}
		return nullptr;
	}

	bool StackAllocatorIso::Free(void* ptr) {
		if (!ptr) return true; // not technically an error
		if (!is_pointer_owned(ptr, _start, _end)) return false;
		if (_stack.empty()) return false;

		bool valid = false;
		for (auto l : _stack) {
			if (ptr == l) valid = true;
		}
		if (!valid) return false;

		const size_t offsetStorageSize = sizeof(uintptr_t);
		uintptr_t offsetToHeader = *reinterpret_cast<uintptr_t*>(reinterpret_cast<unsigned char*>(ptr) - offsetStorageSize);
		MemoryHeader* mH = reinterpret_cast<MemoryHeader*>(reinterpret_cast<unsigned char*>(ptr) - offsetToHeader);

#if _DEBUG
		assert(mH->checkVal == kCheckVal && "Check value in memory header for object within the stack allocator is corrupted!");
#endif

		if (ptr == _stack.back()) {
			_stack.pop_back();

			_allocatedMemory -= mH->size;
			_allocationCount--;

			if (_stack.empty()) return true;
		}
		else {
			for (auto f : _toFree) {
				if (f == ptr) return true;
			}

			if (!ReserveDeferredFreeEntry()) return false;
			_toFree.push_back(ptr);
			return true;
		}

		while (!_stack.empty()) {
			auto pending = std::find(_toFree.begin(), _toFree.end(), _stack.back());
			if (pending == _toFree.end()) break;

			uintptr_t offsetToHeader2 = *reinterpret_cast<uintptr_t*>(reinterpret_cast<unsigned char*>(*pending) - offsetStorageSize);
			MemoryHeader* mH2 = reinterpret_cast<MemoryHeader*>(reinterpret_cast<unsigned char*>(*pending) - offsetToHeader2);

			_allocatedMemory -= mH2->size;
			_allocationCount--;
			_stack.pop_back();
			_toFree.erase(pending);
		}

		return true;
	}

	std::pair<void*, errlib::Error> StackAllocatorIso::CheckedAllocate(size_t size, size_t alignment) {
		if (!_memoryBase || size <= 0)
			return { nullptr, !_memoryBase ? errlib::Error::FromCode(errlib::ErrorCode_attemptingUseOfNullptr, "StackAllocatorIso.CheckedAllocate: memory base is nullptr!") : errlib::Error(errlib::ErrorCode_invalidArgument, "StackAllocatorIso.CheckedAllocate: allocation size must be > 0!") };

		const size_t headerSize = sizeof(MemoryHeader);
		const size_t offsetStorageSize = sizeof(uintptr_t);

		unsigned char* baseAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t headerAdjustment;
		if (auto ex = get_adjustment(reinterpret_cast<uintptr_t>(baseAddress), alignof(MemoryHeader), headerAdjustment); !ex.ok())
			return { nullptr, ex };

		unsigned char* headerAddress = baseAddress + headerAdjustment;

		unsigned char* offsetStorageAddress = headerAddress + headerSize;

		unsigned char* objectAddress = offsetStorageAddress + offsetStorageSize;
		size_t objectAdjustment;
		if (auto ex = get_adjustment(reinterpret_cast<uintptr_t>(objectAddress), alignment, objectAdjustment); !ex.ok())
			return { nullptr, ex };

		objectAddress += objectAdjustment;

		size_t totalSize;
		if (!CalculateAllocationSize(headerAdjustment, headerSize, offsetStorageSize, objectAdjustment, size, totalSize))
			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "StackAllocatorIso.CheckedAllocate: allocation size plus allocator overhead exceeds available memory.") };
		if (!ReserveStackEntry())
			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "StackAllocatorIso.CheckedAllocate: stack state update failed due to insufficient memory.") };

		MemoryHeader* mH = std::construct_at(reinterpret_cast<MemoryHeader*>(headerAddress), totalSize);

		uintptr_t offsetToHeader = reinterpret_cast<uintptr_t>(objectAddress) - reinterpret_cast<uintptr_t>(mH);
		*reinterpret_cast<uintptr_t*>(objectAddress - offsetStorageSize) = offsetToHeader;

		void* ptr = reinterpret_cast<void*>(objectAddress);
		_stack.push_back(ptr);
		_allocatedMemory += totalSize;
		_allocationCount++;

		return { ptr, errlib::Error() };
	}

	template<typename T, typename... Args>
	std::pair<T*, errlib::Error> StackAllocatorIso::CheckedAllocate(Args&&... args) {
		if (!_memoryBase)
			return { nullptr, !_memoryBase ? errlib::Error::FromCode(errlib::ErrorCode_attemptingUseOfNullptr, "StackAllocatorIso.CheckedAllocate: memory base is nullptr!") : errlib::Error(errlib::ErrorCode_invalidArgument, "StackAllocator.CheckedAllocate: allocation size must be > 0!") };

		const size_t objectSize = sizeof(T);
		const size_t headerSize = sizeof(MemoryHeader);
		const size_t objectAlignment = alignof(T);
		const size_t offsetStorageSize = sizeof(uintptr_t);

		unsigned char* baseAddress = reinterpret_cast<unsigned char*>(const_cast<void*>(_memoryBase)) + _allocatedMemory;

		size_t headerAdjustment;
		if (auto ex = get_adjustment(reinterpret_cast<uintptr_t>(baseAddress), alignof(MemoryHeader), headerAdjustment); !ex.ok())
			return { nullptr, ex };

		unsigned char* headerAddress = baseAddress + headerAdjustment;

		unsigned char* offsetStorageAddress = headerAddress + headerSize;

		unsigned char* objectAddress = offsetStorageAddress + offsetStorageSize;
		size_t objectAdjustment;
		if (auto ex = get_adjustment(reinterpret_cast<uintptr_t>(objectAddress), objectAlignment, objectAdjustment); !ex.ok())
			return { nullptr, ex };

		objectAddress += objectAdjustment;

		size_t totalSize;
		if (!CalculateAllocationSize(headerAdjustment, headerSize, offsetStorageSize, objectAdjustment, objectSize, totalSize))
			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "StackAllocatorIso.CheckedAllocate: allocation size plus allocator overhead exceeds available memory.") };
		if (!ReserveStackEntry())
			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "StackAllocatorIso.CheckedAllocate: stack state update failed due to insufficient memory.") };

		MemoryHeader* mH = std::construct_at(reinterpret_cast<MemoryHeader*>(headerAddress), totalSize);

		uintptr_t offsetToHeader = reinterpret_cast<uintptr_t>(objectAddress) - reinterpret_cast<uintptr_t>(mH);
		*reinterpret_cast<uintptr_t*>(objectAddress - offsetStorageSize) = offsetToHeader;

		_stack.push_back(reinterpret_cast<void*>(objectAddress));
		_allocatedMemory += totalSize;
		_allocationCount++;

		try {
			return { std::construct_at(reinterpret_cast<T*>(objectAddress), std::forward<Args>(args)...), errlib::Error() };
		}
		catch (...) {
			--_allocationCount;
			_allocatedMemory -= totalSize;

			_stack.pop_back();

			return { nullptr, errlib::Error::FromCode(errlib::ErrorCode_unknown, "StackAllocatorIso.CheckedAllocate: objects construction failed!") };
		}
	}

	errlib::Error StackAllocatorIso::CheckedFree(void* ptr) {
		if (!ptr)
			return errlib::Error(); // not technically an error

		if (!is_pointer_owned(ptr, _start, _end)) {
			return errlib::Error::FromCode(errlib::ErrorCode_invalidArgument, "StackAllocator.CheckedFree: pointer is not owned by this allocator! " + std::to_string(reinterpret_cast<uintptr_t>(ptr)));
		}

		if (_stack.empty()) {
			return errlib::Error::FromCode(errlib::ErrorCode_emptyContainer, "StackAllocator.CheckedFree: attempting to free from an empty stack!");
		}

		bool valid = false;
		for (auto l : _stack) {
			if (ptr == l) valid = true;
		}
		if (!valid) return errlib::Error::FromCode(errlib::ErrorCode_invalidArgument, "StackAllocator.CheckedFree: pointer is not to an active object!");

		const size_t offsetStorageSize = sizeof(uintptr_t);
		uintptr_t offsetToHeader = *reinterpret_cast<uintptr_t*>(reinterpret_cast<unsigned char*>(ptr) - offsetStorageSize);
		MemoryHeader* mH = reinterpret_cast<MemoryHeader*>(reinterpret_cast<unsigned char*>(ptr) - offsetToHeader);

#if _DEBUG
		assert(mH->checkVal == kCheckVal && "Check value in memory header for object within the stack allocator is corrupted!");
#endif

		if (ptr == _stack.back()) {
			_stack.pop_back();

			_allocatedMemory -= mH->size;
			_allocationCount--;

			if (_stack.empty()) return errlib::Error();
		}
		else {
			for (auto f : _toFree) {
				if (f == ptr) return errlib::Error();
			}

			if (!ReserveDeferredFreeEntry())
				return errlib::Error::FromCode(errlib::ErrorCode_outOfMemory, "StackAllocatorIso.CheckedFree: to free vector update failed due to insufficient memory.");
			_toFree.push_back(ptr);
			return errlib::Error();
		}

		while (!_stack.empty()) {
			auto pending = std::find(_toFree.begin(), _toFree.end(), _stack.back());
			if (pending == _toFree.end()) break;

			uintptr_t offsetToHeader2 = *reinterpret_cast<uintptr_t*>(reinterpret_cast<unsigned char*>(*pending) - offsetStorageSize);
			MemoryHeader* mH2 = reinterpret_cast<MemoryHeader*>(reinterpret_cast<unsigned char*>(*pending) - offsetToHeader2);

			_allocatedMemory -= mH2->size;
			_allocationCount--;
			_stack.pop_back();
			_toFree.erase(pending);
		}

		return errlib::Error();
	}

	void StackAllocatorIso::Reset() noexcept {
		_allocatedMemory = 0;
		_allocationCount = 0;

		_toFree.clear();
		_stack.clear();
	}

#pragma endregion

}

#endif