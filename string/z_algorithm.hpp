#ifndef STRING_Z_ALGORITHM_HPP
#define STRING_Z_ALGORITHM_HPP

#include "../components/sequence_match.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

template <class T>
std::vector<int> z_algorithm(std::span<const T> sequence) {
	assert(sequence.size() <= std::size_t(std::numeric_limits<int>::max()));
	std::vector<int> result(sequence.size());
	sequence_match_detail::Matcher<T> match(sequence);
	const int n = int(sequence.size());
	if (!n) return result;
	result[0] = n;
	if (n == 1) return result;
#if defined(__AVX2__)
	const auto lanes = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
#endif
	auto descending = [&](int pos, int count) {
#if defined(__AVX2__)
		for (; count >= 8; count -= 8, pos += 8) {
			auto values = _mm256_sub_epi32(_mm256_set1_epi32(count), lanes);
			_mm256_storeu_si256(reinterpret_cast<__m256i *>(result.data() + pos), values);
		}
#endif
		while (count) result[pos++] = count--;
	};
	const int run = match.forward(0, 1, n - 1) + 1;
	descending(1, run - 1);
	int i = run, length = 0;
	while (i < n) {
#if defined(__AVX2__)
		if constexpr (std::is_integral_v<T> && sizeof(T) == 1 && std::has_unique_object_representations_v<T>) {
			while (!length && n - i >= 39) {
				auto block = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(sequence.data() + i));
				auto first = _mm256_set1_epi8(sequence[0]);
				unsigned mask = _mm256_movemask_epi8(_mm256_cmpeq_epi8(first, block));
				for (; mask; mask &= mask - 1) {
					int j = i + std::countr_zero(mask);
					int h = sequence_compare_detail::prefix<false>(sequence.data(), sequence.data() + j, 8);
					if (h == 8) { i = j; length = h; break; }
					result[j] = h;
				}
				if (!length) i += 32;
			}
			while (!length && n - i >= 8) {
				int h = sequence_compare_detail::prefix<false>(sequence.data(), sequence.data() + i, 8);
				if (h == 8) { length = h; break; }
				result[i++] = h;
			}
			if (!length) {
				for (; i < n; ++i) {
					int h = 0;
					while (h < n - i && sequence[h] == sequence[i + h]) ++h;
					result[i] = h;
				}
				break;
			}
		}
#endif
		if (!length && !(sequence[0] == sequence[i])) {
			++i;
			continue;
		}
		length += match.forward(length, i + length, n - i - length);
		result[i] = length;
		if (length >= 8 && length <= run) {
			if (length == run && length < n - i && sequence[i + length] == sequence[0]) {
				int extra = match.forward(i + length - 1, i + length, n - i - length);
				std::fill_n(result.data() + i, extra, length);
				i += extra;
			} else {
				descending(i + 1, length - 1);
				i += length;
				length = 0;
			}
			continue;
		}
		int k = 1;
#if defined(__AVX2__)
		while (i < 32 && length >= 2 * i) {
			for (int j = 1; j < i; ++j) result[i + j] = std::min(result[j], length - j);
			length -= i;
			i *= 2;
			result[i] = length;
		}
		if (i >= 8) while (length - k >= 8) {
			auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(result.data() + k));
			auto limit = _mm256_sub_epi32(_mm256_set1_epi32(length - k), lanes);
			if (_mm256_movemask_epi8(_mm256_cmpeq_epi32(v, limit))) break;
			_mm256_storeu_si256(reinterpret_cast<__m256i *>(result.data() + i + k), _mm256_min_epi32(v, limit));
			k += 8;
		}
#endif
		while (k < length && result[k] != length - k) {
			result[i + k] = std::min(result[k], length - k);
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
