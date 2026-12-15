#ifndef STRING_Z_ALGORITHM_HPP
#define STRING_Z_ALGORITHM_HPP

#include "../components/sequence_match.hpp"
#include <algorithm>
#include <cassert>
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

template <class T>
std::vector<int> z_algorithm(std::span<const T> sequence) {
	assert(sequence.size() <= std::size_t(std::numeric_limits<int>::max()));
	std::vector<int> result(sequence.size());
	sequence_match_detail::Matcher<T> match(sequence);
	const int n = int(sequence.size());
	if (!n) return result;
	result[0] = n;
	if (n == 1) return result;
	const int run = match.forward(0, 1, n - 1) + 1;
	for (int i = 1; i < run; ++i) result[i] = run - i;
	int i = run, length = 0;
	while (i < n) {
		if (!length && !(sequence[0] == sequence[i])) {
			++i;
			continue;
		}
		length += match.forward(length, i + length, n - i - length);
		result[i] = length;
		int k = 1;
		while (k < length && result[k] < length - k) {
			result[i + k] = result[k];
			++k;
		}
		i += k;
		length = std::max(0, length - k);
	}
	return result;
}

template <class T, std::size_t Extent> requires (!std::is_const_v<T> || Extent != std::dynamic_extent)
std::vector<int> z_algorithm(std::span<T, Extent> sequence) {
	return z_algorithm(std::span<const std::remove_const_t<T>>(sequence.data(), sequence.size()));
}

inline std::vector<int> z_algorithm(std::string_view sequence) {
	return z_algorithm(std::span<const char>(sequence.data(), sequence.size()));
}

template <class T, class Allocator>
std::vector<int> z_algorithm(const std::vector<T, Allocator> &sequence) {
	return z_algorithm(std::span<const T>(sequence.data(), sequence.size()));
}

#endif
