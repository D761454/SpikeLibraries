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

#include <spike/memsys/MemoryManager.h>

#include <utility>
#include <string>
#include <cstdarg>
#include <cassert>
#include <new>

#include <spike/memsys/Allocator.h>
#include <spike/memsys/MemoryUser.h>
#include <spike/memsys/ChunkAllocator.h>

namespace memsys {
	MemoryManager::MemoryManager() {
		MemoryUser::_manager = this;

		try {
			_allocator = new ChunkAllocator();
		}
		catch (...) {
			_allocator = nullptr;
			throw;
		}

		_allocatedChunks.clear();
	}

	MemoryManager::~MemoryManager() {
		if (_allocator) _allocator->Reset();

		_allocatedChunks.clear();

		delete _allocator;
		_allocator = nullptr;

		MemoryUser::_manager = nullptr;
	}

	void* MemoryManager::AllocateChunk(const size_t size, const size_t alignment, const char* id) {
		if (!_allocator) return nullptr;
		void* chunk = _allocator->Allocate(size, alignment);
		if (!chunk) return nullptr;
		try {
			_allocatedChunks.push_back(std::pair<const char*, void*>(id, chunk));
		}
		catch (...) {
			if (!_allocator->Free(chunk))
				Report("MemoryManager.AllocateChunk: failed to roll back an allocation after bookkeeping failed.");
			throw;
		}

		return chunk;
	}

	void MemoryManager::FreeChunk(void* ptr) {
		if (!ptr) return;
		assert(!_allocatedChunks.empty() && "MemoryManager.FreeChunk: Attempting to free a chunk with no allocated chunks! Double free or stale pointer!");
		if (_allocatedChunks.empty()) return;

		for (size_t i = 0; i < _allocatedChunks.size(); ++i) {
			if (_allocatedChunks[i].second == ptr) {
				if (!_allocator) {
					Report("MemoryManager.FreeChunk: allocator is unavailable for a tracked chunk.");
					return;
				}
				if (!_allocator->Free(ptr)) {
					Report("MemoryManager.FreeChunk: allocator could not free a chunk listed within the managers allocations.");
				}

				_allocatedChunks.erase(_allocatedChunks.begin() + i);
				return;
			}
		}
		assert(false && "MemoryManager.FreeChunk: Attempting to free a pointer that does not point to a valid allocated chunk!");
	}

	void MemoryManager::LogMemoryUsage() const {
		if (_allocator) Report("Current Memory Usage: " + std::to_string(_allocator->GetAllocatedMemory()));
		else Report("No allocator for the global memory manager!");
	}

	void MemoryManager::IntegrityCheck() const {
		if (_allocatedChunks.size() > 0) {
			Report("!!! MEMORY LEAK !!!");

			for (std::pair<const char*, const void*> chunk : _allocatedChunks) {
				Report("Leaked Chunk " + (chunk.first ? std::string(chunk.first) : "null ID") + " at address " + std::to_string(reinterpret_cast<uintptr_t>(chunk.second)));
			}
		}
	}

	const size_t MemoryManager::GetTotalAllocatedMemory() const noexcept {
		return _allocator ? _allocator->GetAllocatedMemory() : 0;
	}
}