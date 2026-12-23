#line 1 "test/z_algorithm.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/zalgorithm"
#line 1 "string/z_algorithm.hpp"



#line 1 "components/sequence_match.hpp"



#line 1 "components/sequence_compare.hpp"



#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#if defined(__x86_64__)
#include <immintrin.h>
#endif

namespace sequence_compare_detail {
#if defined(__x86_64__)
inline bool has_avx2() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}

__attribute__((target("avx2"))) inline std::size_t forward_avx2(const unsigned char *a, const unsigned char *b, std::size_t size) {
	std::size_t i = 0;
	for (; size - i >= 32; i += 32) {
		auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + i));
		auto y = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(b + i));
		auto difference = ~std::uint32_t(_mm256_movemask_epi8(_mm256_cmpeq_epi8(x, y)));
		if (difference) return i + std::countr_zero(difference);
	}
	while (i < size && a[i] == b[i]) ++i;
	return i;
}

__attribute__((target("avx2"))) inline std::size_t backward_avx2(const unsigned char *a, const unsigned char *b, std::size_t size) {
	std::size_t i = 0;
	for (; size - i >= 32; i += 32) {
		auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a - i - 32));
		auto y = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(b - i - 32));
		auto difference = ~std::uint32_t(_mm256_movemask_epi8(_mm256_cmpeq_epi8(x, y)));
		if (difference) return i + std::countl_zero(difference);
	}
	while (i < size && a[-std::ptrdiff_t(i) - 1] == b[-std::ptrdiff_t(i) - 1]) ++i;
	return i;
}
#endif

template<bool Vectorize = true, class T>
inline int prefix(const T *first, const T *second, int limit) {
	if (!limit) return 0;
	int matched = 0;
	if constexpr (std::is_integral_v<T> && std::has_unique_object_representations_v<T>) {
		const auto *a = reinterpret_cast<const unsigned char *>(first);
		const auto *b = reinterpret_cast<const unsigned char *>(second);
		std::size_t offset = 0, size = std::size_t(limit) * sizeof(T);
		while (size - offset >= 8) {
			std::uint64_t x, y;
			std::memcpy(&x, a + offset, 8);
			std::memcpy(&y, b + offset, 8);
			auto difference = x ^ y;
			if (difference) {
				int bits = std::endian::native == std::endian::little ? std::countr_zero(difference) : std::countl_zero(difference);
				return static_cast<int>((offset + bits / 8) / sizeof(T));
			}
			offset += 8;
#if defined(__x86_64__)
			if constexpr (Vectorize) if (size - offset >= 64 && has_avx2())
				return static_cast<int>((offset + forward_avx2(a + offset, b + offset, size - offset)) / sizeof(T));
#endif
		}
		matched = static_cast<int>(offset / sizeof(T));
	}
	while (matched < limit && first[matched] == second[matched]) ++matched;
	return matched;
}

template<bool Vectorize = true, class T>
inline int suffix(const T *first_end, const T *second_end, int limit) {
	if (!limit) return 0;
	int matched = 0;
	if constexpr (std::is_integral_v<T> && std::has_unique_object_representations_v<T>) {
		const auto *a = reinterpret_cast<const unsigned char *>(first_end);
		const auto *b = reinterpret_cast<const unsigned char *>(second_end);
		std::size_t offset = 0, size = std::size_t(limit) * sizeof(T);
		while (size - offset >= 8) {
			std::uint64_t x, y;
			std::memcpy(&x, a - offset - 8, 8);
			std::memcpy(&y, b - offset - 8, 8);
			auto difference = x ^ y;
			if (difference) {
				int bits = std::endian::native == std::endian::little ? std::countl_zero(difference) : std::countr_zero(difference);
				return static_cast<int>((offset + bits / 8) / sizeof(T));
			}
			offset += 8;
#if defined(__x86_64__)
			if constexpr (Vectorize) if (size - offset >= 64 && has_avx2())
				return static_cast<int>((offset + backward_avx2(a - offset, b - offset, size - offset)) / sizeof(T));
#endif
		}
		matched = static_cast<int>(offset / sizeof(T));
	}
	while (matched < limit && first_end[-matched - 1] == second_end[-matched - 1]) ++matched;
	return matched;
}
}


#line 1 "components/z_algorithm.hpp"



namespace sequence_match_detail {
template <class F>
void z_table(int n, int *z, F match) {
	if (!n) return;
	z[0] = n;
	for (int i = 1, base = 0, end = 0; i < n; ++i) {
		int length = 0;
		if (i < end) {
			length = z[i - base];
			if (length < end - i) {
				z[i] = length;
				continue;
			}
			length = end - i;
		}
		length += match(length, i + length, n - i - length);
		z[i] = length;
		if (i + length > end) base = i, end = i + length;
	}
}

template <class F, class Emit>
void prefix_matches(int n, int m, const int *z, F match, Emit emit) {
	for (int i = 0, base = 0, end = 0; i < n; ++i) {
		int length = 0;
		if (i < end) {
			length = z[i - base];
			if (length < end - i) {
				emit(i, length);
				continue;
			}
			length = end - i;
		}
		length += match(length, i + length, m - length);
		if (i + length > end) base = i, end = i + length;
		emit(i, length);
	}
}
}


#line 6 "components/sequence_match.hpp"
#include <algorithm>
#include <array>
#include <span>
#include <utility>
#include <vector>

namespace sequence_match_detail {
#if defined(__x86_64__)
using sequence_compare_detail::forward_avx2, sequence_compare_detail::backward_avx2;
#endif

template <class T, bool Vectorize = true>
class Matcher {
	const T *data;
	std::vector<std::array<int, 2>> runs;
public:
	explicit Matcher(std::span<const T> values) : data(values.data()) {}
	void index_runs(int n) {
		runs.resize(n);
		for (int first = 0, last; first < n; first = last) {
			last = first + 1;
			while (last < n && data[first] == data[last]) ++last;
			for (int i = first; i < last; ++i) runs[i] = {first, last};
		}
	}
	std::pair<int, int> forward_counted(int i, int j, int limit) const {
		if (runs.empty() || !limit || data[i] != data[j]) {
			int length = forward(i, j, limit);
			return {length, length};
		}
		int a = runs[i][1] - i, b = runs[j][1] - j, skip = std::min({limit, a, b});
		if (a != b || skip == limit) return {skip, 1};
		int length = forward(i + skip, j + skip, limit - skip);
		return {skip + length, length + 1};
	}
	std::pair<int, int> backward_counted(int i, int j, int limit) const {
		if (runs.empty() || !limit || data[i - 1] != data[j - 1]) {
			int length = backward(i, j, limit);
			return {length, length};
		}
		int a = i - runs[i - 1][0], b = j - runs[j - 1][0], skip = std::min({limit, a, b});
		if (a != b || skip == limit) return {skip, 1};
		int length = backward(i - skip, j - skip, limit - skip);
		return {skip + length, length + 1};
	}
	int forward(int i, int j, int limit) const {
		if (!limit) return 0;
		return sequence_compare_detail::prefix<Vectorize>(data + i, data + j, limit);
	}
	int backward(int i, int j, int limit) const {
		if (!limit) return 0;
		return sequence_compare_detail::suffix<Vectorize>(data + i, data + j, limit);
	}
};

}


#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 10 "string/z_algorithm.hpp"
#include <limits>
#line 12 "string/z_algorithm.hpp"
#include <string_view>
#line 16 "string/z_algorithm.hpp"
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


#line 1 "components/fast_io_output_values.hpp"



#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 13 "components/fast_io.hpp"
#include <memory>
#include <stdexcept>
#include <string>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 8 "components/fast_io_output_values.hpp"

namespace fast_io_detail {
struct UnsignedValues {
	static char *padded8(char *out, std::uint32_t value) {
		char digits[16];
		BulkOutput::number(digits, value + 100000000);
		std::memcpy(out, digits + 1, 8);
		return out + 8;
	}
	static char *number(char *out, std::uint64_t value) {
		constexpr std::uint64_t block = 100000000;
		if (value >= block * block) {
			out = BulkOutput::small(out, std::uint32_t(value / (block * block)));
			value %= block * block;
			out = padded8(out, std::uint32_t(value / block));
			return padded8(out, std::uint32_t(value % block));
		}
		if (value >= block) {
			out = BulkOutput::number(out, std::uint32_t(value / block));
			return padded8(out, std::uint32_t(value % block));
		}
		return BulkOutput::number(out, std::uint32_t(value));
	}
	template<class UInt, class Read> struct Block {
		std::size_t base, count;
		Read &read;
		char separator, ending;
		std::size_t decimal_capacity() const { return count * (sizeof(UInt) <= 4 ? 11 : 21); }
		char *to_chars(char *out) const {
			char *p = out;
			for (std::size_t i = 0; i < count; ++i) {
				if constexpr (sizeof(UInt) <= 4) p = BulkOutput::number(p, std::uint32_t(read(base + i)));
				else p = number(p, std::uint64_t(read(base + i)));
				*p++ = separator;
			}
			p[-1] = ending;
			return p;
		}
	};
};
}

template<class UInt = std::uint64_t, class Read>
void write_unsigned_values(FastOutput &output, std::size_t count, Read read, char separator = ' ', char ending = '\n') {
	static_assert(std::is_integral_v<UInt> && std::is_unsigned_v<UInt> && sizeof(UInt) <= 8 && !std::is_same_v<UInt, bool>);
	constexpr std::size_t block = (1 << 16) / (sizeof(UInt) <= 4 ? 11 : 21);
	for (std::size_t base = 0; base < count;) {
		const auto n = std::min(count - base, block);
		output.write(fast_io_detail::UnsignedValues::Block<UInt, Read>{base, n, read, separator, base + n == count ? ending : separator});
		base += n;
	}
}


#line 4 "test/z_algorithm.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	const auto z = z_algorithm(input.token());
	write_unsigned_values<unsigned>(output, z.size(), [&](std::size_t i) { return z[i]; });
}
