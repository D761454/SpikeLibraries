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

#include <spike/fileacc/commons.hpp>

#include <type_traits>
#include <stdexcept>
#include <fstream>
#include <set>
#include <string>
#include <cstdint>

int32_t fileacc::check_file(const std::string& path, const uint32_t expectedMagic, const uint32_t expectedVer, std::ifstream& ifs) noexcept {
	if (path.empty()) return -3;
	ifs.open(path, std::ios::binary);
	if (!ifs) return -3;
	FileCheck hdr;
	static_assert(std::is_trivially_copyable_v<FileCheck> && std::is_standard_layout_v<FileCheck>, "check_file requires trivially copyable, standard-layout file check struct!");
	if (!ifs) throw std::runtime_error("Output stream is not open");
	ifs.read(reinterpret_cast<char*>(&hdr), sizeof(hdr));
	if (!static_cast<bool>(ifs)) return -3;
	return valid_file(hdr, expectedMagic, expectedVer);
}

int32_t fileacc::check_file(const std::string& path, std::set<uint32_t> expectedMagicSet, const uint32_t expectedVer, std::ifstream& ifs) noexcept {
	if (path.empty()) return -3;
	ifs.open(path, std::ios::binary);
	if (!ifs) return -3;
	FileCheck hdr;
	static_assert(std::is_trivially_copyable_v<FileCheck> && std::is_standard_layout_v<FileCheck>, "check_file requires trivially copyable, standard-layout file check struct!");
	if (!ifs) throw std::runtime_error("Output stream is not open");
	ifs.read(reinterpret_cast<char*>(&hdr), sizeof(hdr));
	if (!static_cast<bool>(ifs)) return -3;
	return valid_file(hdr, expectedMagicSet, expectedVer);
}