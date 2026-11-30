#ifndef __SPIKE_PODIO_HPP
#define __SPIKE_PODIO_HPP

#include <cstring>
#include <type_traits>
#include <fstream>
#include <span>

/*
----------------------------------------------------------------------

File Summary:
	This file holds helper methods for writing / reading PODs to file.

----------------------------------------------------------------------
*/

/*

to satisfy POD rules, a class or struct must satisfy the following:
STD Layout:
	-	no mixed access specifiers
	-	no distributed members across inheritance levels
	-	no reference data mambers
	-	no virtual functions
	-	first member var should not be base class type or derived from it
Trivially Copyable:
	-	no custom destructor
	-	no custom copy or move
	-	non TC data members (STL types or non TC struct / class)

*/

namespace podio {
	template <typename T>
	constexpr bool is_pod_writable_v =
		std::is_trivially_copyable_v<T> && std::is_standard_layout_v<T>;

	/// <summary>
	/// Writes a POD class or struct to file in one command
	/// </summary>
	/// <typeparam name="T">Type of object to write from</typeparam>
	/// <param name="os">File Stream to Write to</param>
	/// <param name="obj">Object to write</param>
	/// <returns>if the write / os is good</returns>
	template <typename T>
	inline bool write_pod(std::ofstream& os, const T& obj) {
		static_assert(is_pod_writable_v<T>, "write_pod requires trivially copyable, standard-layout type");
		if (!os) throw std::runtime_error("Output stream is not open");
		os.write(reinterpret_cast<char const*>(&obj), sizeof(T));
		if (!os) throw std::runtime_error("Failed to write to file");
		return static_cast<bool>(os);
	}

	/// <summary>
	/// Reads in a POD class or struct from file in one command
	/// </summary>
	/// <typeparam name="T">Type of object to read into</typeparam>
	/// <param name="is">File Stream to Read from</param>
	/// <param name="out">Object to read data into</param>
	/// <returns>if the read was good or it is end of file</returns>
	template <typename T>
	[[nodiscard]] inline bool read_pod(std::ifstream& is, T& out) {
		static_assert(is_pod_writable_v<T>, "read_pod requires trivially copyable, standard-layout type");
		if (!is) throw std::runtime_error("Output stream is not open");
		is.read(reinterpret_cast<char*>(&out), sizeof(T));
		return static_cast<bool>(is);
	}

	template <typename T>
	inline bool write_pods(std::ofstream& os, std::span<const T> objArr) {
		static_assert(is_pod_writable_v<T>, "write_pods requires trivially copyable, standard-layout type");
		if (!os) throw std::runtime_error("Output stream is not open");
		if (objArr.empty()) return static_cast<bool>(os);
		os.write(reinterpret_cast<char const*>(objArr.data()), static_cast<std::streamsize>(objArr.size_bytes()));
		if (!os) throw std::runtime_error("Failed to write to file");
		return static_cast<bool>(os);
	}

	template <typename T>
	[[nodiscard]] inline bool read_pods(std::ifstream& is, std::span<T> outArr) {
		static_assert(is_pod_writable_v<T>, "read_pods requires trivially copyable, standard-layout type");
		if (!is) throw std::runtime_error("Output stream is not open");
		if (outArr.empty()) return static_cast<bool>(is);
		is.read(reinterpret_cast<char*>(outArr.data()), static_cast<std::streamsize>(outArr.size_bytes()));
		return static_cast<bool>(is);
	}

	/// <summary>
	/// Zero Initializes a PODs memory to 0
	/// </summary>
	/// <typeparam name="T">Type of object to zero initialize</typeparam>
	/// <param name="obj">Object to Zero Initialize</param>
	template <typename T>
	inline void zero_init(T& obj) noexcept {
		static_assert(is_pod_writable_v<T>, "zero_init targets POD-like types");
		std::memset(&obj, 0, sizeof(T));
	}
}

#endif