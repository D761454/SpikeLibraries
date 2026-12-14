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

#ifndef __MEMORY_SYSTEM_MEMORY_MANAGER_H
#define __MEMORY_SYSTEM_MEMORY_MANAGER_H

/*
----------------------------------------------------------------------

File Summary:
	MemoryManager class - used to pre allocate a large block of 
	managed memory on program start / first use, removing the overhead 
	on memory allocation. This is only recommended for use when 
	exceeding the memory limit is unlikely. 

	Note: I may modify the manager to use a dynamic stack allocator, 
	with an additional warning logged at the end of the program to 
	dictate a new value for the total size to prevent dynamic stack 
	creation.

----------------------------------------------------------------------
*/

#include <cstdarg>
#include <list>
#include <utility>
#include <vector>

#include "Allocator.h"

namespace memsys {
	class StackAllocator;

	inline constexpr size_t kMegaByte = 1048576;
	inline constexpr size_t kGigaByte = 1073741824;

	/// <summary>
	/// primary memory manager class, overseeing the primary allocated memory for the program.
	/// it can dish out memory chunks to users, allowing for these chunks to be managed by
	/// different allocator types. The manager uses a linear allocator for its memory management.
	/// </summary>
	class MemoryManager : Allocator {
	private:
		inline static const size_t kTotalSize = kMegaByte * 128;

		StackAllocator* _allocator;
		void* _globalMemoryBase;

		uintptr_t _start;
		uintptr_t _end;

		std::vector<std::pair<const char*, void*>> _allocatedChunks;
		std::list<void*> _freeChunks; // store memory to free that is not at the head of the stack

		MemoryManager(const MemoryManager&) = delete;
		MemoryManager& operator=(const MemoryManager&) = delete;

	public:
		MemoryManager();
		~MemoryManager();

		/// <summary>
		/// Returns a pointer in memory to an allocated memory chunk of size. If no chunk is found / available returns nullptr.
		/// </summary>
		/// <param name="size">memory size requested</param>
		/// <param name="id">user id to associate with the allocated chunk</param>
		/// <returns>pointer to memory if there is space available, otherwise nullptr</returns>
		[[nodiscard]] void* AllocateChunk(const size_t size, const char* id = nullptr);

		/// <summary>
		/// Frees a previously allocated memory chunk.
		/// </summary>
		/// <param name="ptr">pointer to the base of the allocated memory chunk to be freed</param>
		void FreeChunk(void* ptr);

		/// <summary>
		/// Logs the current memory usage using Debug::Log. Note: the memory logged is the total allocated, not the total used within those allocations!
		/// </summary>
		void LogMemoryUsage() const;

		/// <summary>
		/// Checks if there are nay unfreed chunks in memory. Recommended for use on shutdown as a security check. If a chunk is still allocated and not marked for deletion, it will be logged.
		/// </summary>
		void IntegrityCheck() const;

		/// <summary>
		/// Used to get the total allocated/used memory from the managers stack allocator.
		/// </summary>
		/// <returns>the total memory currently used within the managers stack allocator</returns>
		const size_t GetTotalAllocatedMemory() const noexcept;
	};

	/// <summary>
	/// Retrieve the singular instance of the memory manager
	/// </summary>
	/// <returns>the memory manager instance</returns>
	MemoryManager& GetMemoryManager();
}

#endif