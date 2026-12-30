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

#ifndef __MEMORY_SYSTEM_CHUNK_ALLOCATOR_H
#define __MEMORY_SYSTEM_CHUNK_ALLOCATOR_H

#if defined (_WIN32)
#include <malloc.h>
#elif defined(__linux__)
#include <malloc.h>
#define _aligned_malloc(size, alignment) aligned_alloc(alignment, size)
#elif defined(__APPLE__)
#include <stdlib.h>
#endif
#include <cstddef>
#include <vector>

#include "Allocator.h"

namespace memsys {
	/// <summary>
	/// This is a chunk allocator, allowing for memory chunks of varying size to be allocated and freed.
	/// This is optimal in some scenarios where memory must be managed but the uniformity of a pool or 
	/// the potential dead space of a stack are undesirable.
	/// </summary>
	class ChunkAllocator : Allocator {
	public:
		struct Chunk {
			void* memory = nullptr;
			size_t size;
			size_t alignment;
		};

	private:
		size_t _allocationCount;
		size_t _allocatedMemory;

		std::vector<Chunk> _stack;

	public:
		ChunkAllocator() noexcept : _allocationCount(0), _allocatedMemory(0) {}

		~ChunkAllocator() { Reset(); }

		[[nodiscard]] void* Allocate(size_t size, size_t alignment = alignof(std::max_align_t));

		bool Free(void* ptr);

		void Reset();

		const size_t GetAllocationSize(const void* ptr) const;
		const size_t GetAllocationAlignment(const void* ptr) const;

		inline const size_t GetAllocationCount() const noexcept { return _allocationCount; }
		inline const size_t GetAllocatedMemory() const noexcept { return _allocatedMemory; }

		ChunkAllocator(const ChunkAllocator&) = delete;
		ChunkAllocator(ChunkAllocator&&) = delete;
	};

	void* ChunkAllocator::Allocate(size_t size, size_t alignment) {
		if (size <= 0 || !is_power_of_two(alignment)) return nullptr;
		void* memory = _aligned_malloc(size, alignment);
		if (!memory) return nullptr;

		_allocationCount++;
		_allocatedMemory += size;

		try {
			_stack.emplace_back(memory, size, alignment);
			return memory;
		}
		catch (...) {
			_allocationCount--;
			_allocatedMemory -= size;
			free(memory);
			throw;
		}
	}

	bool ChunkAllocator::Free(void* ptr) {
		if (!ptr) return true;
		if (_stack.empty()) return false;

		for (size_t i = 0; i < _stack.size(); ++i) {
			Chunk& chunk = _stack[i];
			if (chunk.memory == ptr) {
				_allocationCount--;
				_allocatedMemory -= chunk.size;
				free(chunk.memory);
				_stack.erase(_stack.begin() + i);
				return true;
			}
		}
		return false;
	}

	void ChunkAllocator::Reset() {
		_allocatedMemory = 0;
		_allocationCount = 0;

		for (auto& chunk : _stack) {
			free(chunk.memory);
		}

		_stack.clear();
	}

	const size_t ChunkAllocator::GetAllocationSize(const void* ptr) const {
		if (!ptr) return 0;
		if (_stack.empty()) return 0;

		for (size_t i = 0; i < _stack.size(); ++i) {
			const Chunk& chunk = _stack[i];
			if (chunk.memory == ptr) {
				return chunk.size;
			}
		}

		return 0;
	}

	const size_t ChunkAllocator::GetAllocationAlignment(const void* ptr) const {
		if (!ptr) return 0;
		if (_stack.empty()) return 0;

		for (size_t i = 0; i < _stack.size(); ++i) {
			const Chunk& chunk = _stack[i];
			if (chunk.memory == ptr) {
				return chunk.alignment;
			}
		}

		return 0;
	}
}

#endif