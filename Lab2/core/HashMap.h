#ifndef LAB2_HASHMAP_H
#define LAB2_HASHMAP_H

#include <cstdint>
#include <string>

constexpr std::uint64_t FNV_OFFSET_BASIS = 14695981039346656037ULL;
constexpr std::uint64_t FNV_PRIME = 1099511628211ULL;

std::uint64_t HashString(const std::string& str);



#endif
