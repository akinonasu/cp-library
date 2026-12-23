#ifndef STRING_Z_ALGORITHM_HPP
#define STRING_Z_ALGORITHM_HPP

#include "../components/sequence_match.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

namespace sequence_match_detail {
#if defined(__AVX2__)
template <std::size_t... I>
std::vector<int> z_packed(const void *p, std::index_sequence<I...>) {
	constexpr int n = 1 + sizeof...(I);
	std::uint64_t x;
	if constexpr (n >= 4) {
		std::uint32_t a, b;
		std::memcpy(&a, p, 4);
		std::memcpy(&b, static_cast<const unsigned char *>(p) + n - 4, 4);
		x = a | (std::uint64_t(b) << (8 * (n - 4)));
	} else {
		const auto *q = static_cast<const unsigned char *>(p);
		x = q[0] | q[1] << 8 | q[2] << 16;
	}
	return {n, std::min(n - int(I) - 1, std::countr_zero(x ^ (x >> (8 * (I + 1)))) / 8)...};
}
#endif

template <class T>
std::vector<int> z_nontrivial(std::span<const T> sequence) {
	const int n = int(sequence.size());
	std::vector<int> result(sequence.size());
	result[0] = n;
	sequence_match_detail::Matcher<T> match(sequence);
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
	int run = 0, i = 1, length = 0;
#if defined(__AVX2__)
	if constexpr (std::is_integral_v<T> && sizeof(T) == 1 && std::has_unique_object_representations_v<T>) {
		const auto *p = reinterpret_cast<const unsigned char *>(sequence.data());
		auto word = [](const auto *pos) {
			std::uint64_t x;
			std::memcpy(&x, pos, 8);
			return x;
		};
		if (n <= 128) {
			const auto first = word(p), tail = word(p + n - 8);
			if (n <= 16) {
				const auto byte = _mm_set1_epi8(p[0]);
				auto block = _mm_set_epi64x(tail, first);
				unsigned bits = _mm_movemask_epi8(_mm_cmpeq_epi8(byte, block));
				bits = (bits & 254u) | ((bits >> (16 - n)) & 0xff00u);
				for (; bits; bits &= bits - 1) {
					int j = std::countr_zero(bits), left = n - j;
					if (left >= 8) {
						int h = std::countr_zero(first ^ word(p + j)) / 8;
						if (h == 8) h = left - 8 + std::countr_zero(tail ^ word(p + left - 8)) / 8;
						result[j] = h;
					} else result[j] = std::min(left, std::countr_zero(first ^ (tail >> (8 * (8 - left)))) / 8);
				}
				return result;
			}
			if (!((first ^ (first >> 16)) & 0xffffffffffffULL) && !std::memcmp(p, p + 2, n - 2)) {
				if (p[0] == p[1]) descending(1, n - 1);
				else for (int j = 2; j < n; j += 2) result[j] = n - j;
				return result;
			}
			const auto byte = _mm_set1_epi8(p[0]);
			while (i < n) {
				int at = std::min(i, n - 16);
				auto t = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + at));
				unsigned bits = unsigned(_mm_movemask_epi8(_mm_cmpeq_epi8(byte, t))) >> (i - at);
				for (; bits; bits &= bits - 1) {
					int j = i + std::countr_zero(bits), left = n - j;
					auto x = left >= 8 ? word(p + j) : tail >> (8 * (8 - left));
					int h = std::min(left, std::countr_zero(first ^ x) / 8);
					if (h == 8) {
						if (i == 1 && j < 16 && !std::memchr(p + 1, p[0], j - 1) && !std::memcmp(p, p + j, n - j)) {
							for (int k = j; k < n; k += j) result[k] = n - k;
							return result;
						}
						i = j; length = h; break;
					}
					result[j] = h;
				}
				if (length) break;
				i = at + 16;
			}
			if (!length) return result;
		}
	}
#endif
	if (i == 1) {
		run = match.forward(length, 1 + length, n - 1 - length) + length + 1;
		descending(1, run - 1);
		i = run;
		length = 0;
	}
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

template <class T>
std::vector<int> z_longer(std::span<const T> sequence) {
#if defined(__AVX2__)
	if constexpr (std::is_integral_v<T> && sizeof(T) == 1 && std::has_unique_object_representations_v<T>) {
		if (sequence.size() <= 16) {
			if (sequence.size() <= 8) {
				switch (sequence.size()) {
				case 3: return z_packed(sequence.data(), std::make_index_sequence<2>{});
				case 4: return z_packed(sequence.data(), std::make_index_sequence<3>{});
				case 5: return z_packed(sequence.data(), std::make_index_sequence<4>{});
				case 6: return z_packed(sequence.data(), std::make_index_sequence<5>{});
				case 7: return z_packed(sequence.data(), std::make_index_sequence<6>{});
				case 8: return z_packed(sequence.data(), std::make_index_sequence<7>{});
				}
			} else {
				const auto n = sequence.size();
				std::uint64_t first, tail;
				std::memcpy(&first, sequence.data(), 8);
				std::memcpy(&tail, sequence.data() + n - 8, 8);
				if (!((first ^ (first >> 16)) & 0xffffffffffffULL) && tail == std::rotr(first, (n & 1) * 8)) {
					if (sequence[0] == sequence[1]) {
						static constexpr int descending[] = {16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
						return {descending + 16 - n, descending + 16};
					}
					std::vector<int> result(n);
					for (int j = 0; j < int(n); j += 2) result[j] = int(n) - j;
					return result;
				}
			}
		}
	}
#endif
	return z_nontrivial(sequence);
}

}
template <class T>
std::vector<int> z_algorithm(std::span<const T> sequence) {
	assert(sequence.size() <= std::size_t(std::numeric_limits<int>::max()));
	if (sequence.empty()) return {};
	if (sequence.size() == 1) return {1};
	if (sequence.size() == 2) return {2, int(bool(sequence[0] == sequence[1]))};
	return sequence_match_detail::z_longer(sequence);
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
