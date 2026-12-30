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

#ifndef __MEMORY_SYSTEM_MEMORY_USER_H
#define __MEMORY_SYSTEM_MEMORY_USER_H

/*
----------------------------------------------------------------------

File Summary:
	MemoryUser class - base class allowing for a custom class 
	inheriting from this to request and free memory from the global 
	memory manager.

	Depending on usecases, it may be more beneficial to use the "Iso"
	allocators which handle their memory themselves, removing the risk 
	of allocating more memory than the global manager has available. 

----------------------------------------------------------------------
*/

#include <cstddef>

namespace memsys {
	class MemoryManager;

	/// <summary>
	/// Inheriting from this class allows the inheritor to request and free memory from the
	/// global memory manager.
	/// </summary>
	class MemoryUser {
		friend class MemoryManager;
		inline static MemoryManager* _manager = nullptr;

	public:
		/// <summary>
		/// Used to acquire a chunk of memory of size from the memory manager, the chunk is labeled under the passed id for error checking
		/// </summary>
		/// <param name="size">amount of memory requested / size of the memory chunk returned</param>
		/// <param name="id">id to associate with the allocated memory chunk</param>
		/// <returns>pointer to the base of the allocated memory chunk, if no space available, returns nullptr</returns>
		[[nodiscard]] void* RequestMemoryChunk(const size_t size, const size_t alignment = alignof(std::max_align_t), const char* id = nullptr) const;

		/// <summary>
		/// frees a memory chunk from the memory manager, allowing the chunk to be reused on future allocations
		/// </summary>
		/// <param name="ptr">pointer to the base of the memory chunk to be freed</param>
		void FreeMemoryChunk(void* ptr) const;
	};
}

#endif