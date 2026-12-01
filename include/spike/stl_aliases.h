#ifndef __SPIKE_STL_ALIASES_H
#define __SPIKE_STL_ALIASES_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <cstring>
#include <string_view>

/*
----------------------------------------------------------------------

File Summary:
	This file holds default aliases for STL data types for use in
	projects.

----------------------------------------------------------------------
*/

/*
STL Types also include:
	-	map
	-	set
	-	list
	-	vector
*/

using string = std::string;
using string_view = std::string_view;

template<typename Key, typename Hash = std::hash<Key>>
using uset = std::unordered_set<Key, Hash>;

template<typename Key, typename T, typename Hash = std::hash<Key>>
using umap = std::unordered_map<Key, T, Hash>;

#endif