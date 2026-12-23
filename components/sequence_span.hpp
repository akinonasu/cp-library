#ifndef SEQUENCE_SPAN_HPP
#define SEQUENCE_SPAN_HPP

#include "assert.hpp"
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

namespace sequence_span_detail {
template<class T, std::size_t N>
std::span<const T> view(std::span<T, N> s) {
	assert(s.size() <= std::size_t(std::numeric_limits<int>::max()));
	return {s.data(), s.size()};
}

inline std::span<const char> view(std::string_view s) {
	return view(std::span(s.data(), s.size()));
}

template<class T, class Allocator>
std::span<const T> view(const std::vector<T, Allocator> &s) {
	return view(std::span(s.data(), s.size()));
}

template<class T>
bool less(const T &x, const T &y) {
	if constexpr (std::is_same_v<T, char>) return static_cast<unsigned char>(x) < static_cast<unsigned char>(y);
	else return x < y;
}
}

#endif
