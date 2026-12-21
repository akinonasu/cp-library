#line 1 "test/bigint_add_hex.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/addition_of_hex_big_integers"
#line 1 "math/bigint_add.hpp"



#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

namespace bigint_add_detail {
template <int base>
constexpr char encode(int x) {
	if constexpr (base == 16) return "0123456789ABCDEF"[x];
	return char('0' + x);
}

template <int base>
constexpr int decode(char c) {
	return c - '0' - (base == 16 && c > '9' ? 7 : 0);
}

#if defined(__AVX2__)
using Mask = std::uint32_t;
using Block = __m256i;

inline Block load(const void *p) { return _mm256_loadu_si256(static_cast<const Block *>(p)); }
inline void store(void *p, Block x) { _mm256_storeu_si256(static_cast<Block *>(p), x); }
inline Block repeat(int x) { return _mm256_set1_epi8(char(x)); }
inline Mask mask(Block x) { return Mask(_mm256_movemask_epi8(x)); }

template <int base, bool zero>
inline bool uniform_digits(const char *p) {
	auto merge = [](Block a, Block b) {
		if constexpr (zero) return _mm256_max_epu8(a, b);
		return _mm256_min_epu8(a, b);
	};
	const auto value = merge(merge(load(p + 96), load(p + 64)), merge(load(p + 32), load(p)));
	constexpr char digit = zero ? '0' : encode<base>(base - 1);
	return mask(_mm256_cmpeq_epi8(value, repeat(digit))) == ~Mask(0);
}

inline Block reverse_lanes(Block x) {
	const auto order = _mm256_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
	                                    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
	return _mm256_shuffle_epi8(x, order);
}

template <int base>
inline Block decode_digits(Block x) {
	if constexpr (base == 16) return _mm256_sub_epi8(x, _mm256_and_si256(_mm256_cmpgt_epi8(x, repeat(9)), repeat(7)));
	return x;
}

template <int base>
inline Block encode_digits(Block x) {
	if constexpr (base == 16) return _mm256_shuffle_epi8(load("0123456789ABCDEF0123456789ABCDEF"), x);
	return _mm256_add_epi8(x, repeat('0'));
}

template <int base, int offset = 0>
struct Carries {
	Mask generate, propagate;

	explicit Carries(Block digits) {
		const auto x = reverse_lanes(digits);
		generate = std::rotl(mask(_mm256_cmpgt_epi8(x, repeat(offset + base - 1))), 16);
		propagate = std::rotl(mask(_mm256_cmpeq_epi8(x, repeat(offset + base - 1))), 16);
	}
};

template <int base, int offset = 0>
inline Block encode_sum(Block digits, Mask incoming, Mask reverse) {
	alignas(64) static constexpr auto alphabet = [] {
		std::array<char, 64> table{};
		for (int i = 0; i < 16; ++i) {
			table[i] = table[i + 16] = encode<base>(i % base);
			table[i + 32] = table[i + 48] = encode<base>(base - 1 - i % base);
		}
		return table;
	}();
	const auto index = _mm256_setr_epi8(3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
	                                   1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0);
	const auto bit = _mm256_set1_epi64x(0x0102040810204080LL);
	const auto bytes = _mm256_shuffle_epi8(_mm256_set1_epi32(int(incoming)), index);
	const auto carry = _mm256_cmpeq_epi8(_mm256_and_si256(bytes, bit), bit);
	if constexpr (base == 10) digits = _mm256_min_epu8(digits, _mm256_sub_epi8(digits, repeat(offset + 10)));
	const auto value = _mm256_sub_epi8(digits, carry);
	return _mm256_shuffle_epi8(load(alphabet.data() + 32 * reverse), value);
}

template <int base>
inline Block short_digits(Block input, unsigned length) {
	alignas(64) static constexpr auto padding = [] {
		std::array<unsigned char, 64> table{};
		for (int i = 0; i < 64; ++i) table[i] = i < 32 ? 255 : '0';
		return table;
	}();
	return decode_digits<base>(_mm256_subs_epu8(input, load(padding.data() + length)));
}

template <int base>
[[gnu::always_inline]] inline char *add_short(const char *end, unsigned right, unsigned total, Block last, char *out) {
	const auto a = short_digits<base>(load(end - right - 33), total - right - 1);
	const auto b = short_digits<base>(last, right);
	const Mask negative = *(end - total) == '-';
	const Mask subtract = negative ^ (*(end - right) == '-');
	const auto flip = repeat((base - 1) * subtract);
	const auto digits = _mm256_add_epi8(a, base == 16 ? _mm256_xor_si256(b, flip) : _mm256_abs_epi8(_mm256_sub_epi8(b, flip)));
	const Carries<base> c(digits);
	const Mask sum = c.propagate + 2 * c.generate + subtract;
	const Mask reverse = sum >> 31;
	const Mask incoming = (sum - reverse) ^ c.propagate;
	const auto text = encode_sum<base>(digits, incoming, reverse);
	const Mask nonzero = mask(_mm256_cmpgt_epi8(text, repeat('0')));
	store(out - 32, text);
	out = out - 32 + std::countr_zero(nonzero | 0x80000000u);
	out[-1] = '-';
	return out - ((negative ^ reverse) & (nonzero != 0));
}

inline Mask separators(Block x) { return mask(_mm256_cmpgt_epi8(repeat(' ' + 1), x)); }
inline Mask reverse_separators(Block x) { return std::rotl(separators(reverse_lanes(x)), 16); }

template <int base>
[[gnu::always_inline]] inline bool short_pair(const char *&p, Block last, std::uint64_t &bits, char *&out, char separator) {
	const unsigned right = std::countl_zero(bits);
	if (right - 1 >= 30) return false;
	bits <<= right + 1;
	const unsigned left = std::countl_zero(bits);
	if (left - 1 >= 30) return false;
	bits <<= left + 1;
	const unsigned total = left + right + 1;
	*--out = separator;
	out = add_short<base>(p, right, total, last, out);
	p -= total + 1;
	return true;
}
#endif

template <int base, bool subtract>
inline char *combine(std::string_view a, std::string_view b, bool negative, char *out) {
	const char *end = out;
	std::size_t n = a.size(), m = b.size();
	unsigned carry = 0;
#if defined(__AVX2__)
	if (m >= 32) {
		auto block = [&](std::size_t width, unsigned first) __attribute__((always_inline)) {
			n -= width;
			m -= width;
			out -= width;
			constexpr int offset = base == 10 && !subtract ? 2 * '0' : 0;
			auto read = [](const char *p) {
				if constexpr (base == 10) return load(p);
				return decode_digits<base>(_mm256_sub_epi8(load(p), repeat('0')));
			};
			const auto x = read(a.data() + n), y = read(b.data() + m);
			const auto digits = subtract ? _mm256_add_epi8(_mm256_sub_epi8(y, x), repeat(base - 1)) : _mm256_add_epi8(x, y);
			const Carries<base, offset> c(digits);
			const auto incoming = (c.propagate + 2 * std::uint64_t(c.generate) + first) ^ c.propagate;
			store(out, encode_sum<base, offset>(digits, Mask(incoming), subtract));
			return incoming;
		};
		std::uint64_t incoming = 0;
		if (m & 32) incoming = block(32, 0);
		while (m >= 64) {
			incoming = block(32, unsigned(incoming >> 32));
			incoming = block(32, unsigned(incoming >> 32));
		}
		if (m) incoming = block(m, unsigned(incoming >> m) & 1);
		carry = unsigned(incoming >> 32);
	}
#endif
	while (m) {
		const int y = decode<base>(b[--m]) + int(carry);
		const int x = decode<base>(a[--n]) + (subtract ? -y : y);
		carry = subtract ? x < 0 : x >= base;
		*--out = encode<base>(x + (subtract ? base : -base) * int(carry));
	}
	if (carry) {
		constexpr char last = encode<base>(base - 1), from = subtract ? '0' : last, to = subtract ? last : '0';
		const auto start = n;
#if defined(__AVX2__)
		while (n >= 128 && uniform_digits<base, subtract>(a.data() + n - 128)) n -= 128;
		while (n >= 32) {
			const auto keep = ~mask(_mm256_cmpeq_epi8(load(a.data() + n - 32), repeat(from)));
			n -= std::countl_zero(keep);
			if (keep) break;
		}
		if (n && n < 32 && a.size() >= 32) {
			const auto keep = ~mask(_mm256_cmpeq_epi8(load(a.data()), repeat(from)));
			n = std::bit_width(keep & ((Mask(1) << n) - 1));
		} else
#endif
		{
			while (n && a[n - 1] == from) --n;
		}
		if (n != start) {
			out -= start - n;
			std::memset(out, to, start - n);
		}
		if (n) *--out = encode<base>(decode<base>(a[--n]) + (subtract ? -1 : 1));
		else *--out = '1';
	}
	if (n) {
		out -= n;
		std::memcpy(out, a.data(), n);
	}
	if constexpr (subtract) {
		if (!n) {
#if defined(__AVX2__)
			while (end - out > 128 && uniform_digits<base, true>(out)) out += 128;
			while (end - out >= 32) {
				const auto next = ~mask(_mm256_cmpeq_epi8(load(out), repeat('0')));
				out += std::countr_zero(next);
				if (next) break;
			}
#endif
			while (out + 1 < end && *out == '0') ++out;
		}
		if (negative) *--out = '-';
	} else if (negative && (out + 1 != end || *out != '0')) *--out = '-';
	return out;
}

inline bool strip_sign(std::string_view &s) {
	assert(!s.empty());
	const bool negative = s.front() == '-';
	if (negative || s.front() == '+') s.remove_prefix(1);
	assert(!s.empty());
	while (s.size() > 1 && s.front() == '0') s.remove_prefix(1);
	return negative;
}

template <int base>
inline char *add(std::string_view a, std::string_view b, char *out) {
	bool negative = strip_sign(a), other = strip_sign(b);
	const bool subtract = negative != other;
	const int order = subtract && a.size() == b.size() ? a.compare(b) : 1;
	if (!order) {
		*--out = '0';
		return out;
	}
	if (a.size() < b.size() || order < 0) {
		std::swap(a, b);
		negative = other;
	}
	return subtract ? combine<base, true>(a, b, negative, out) : combine<base, false>(a, b, negative, out);
}

inline void skip(const char *begin, const char *&p) {
	while (p != begin && p[-1] <= ' ') --p;
}

inline std::string_view token(const char *begin, const char *&p) {
	const char *end = p;
#if defined(__AVX2__)
	while (p - begin >= 128) {
		const auto a = _mm256_min_epu8(load(p - 32), load(p - 64));
		const auto b = _mm256_min_epu8(load(p - 96), load(p - 128));
		if (separators(_mm256_min_epu8(a, b))) break;
		p -= 128;
	}
	while (p - begin >= 32) {
		const auto bits = separators(load(p - 32));
		if (bits) {
			p -= std::countl_zero(bits);
			return {p, end};
		}
		p -= 32;
	}
#endif
	while (p != begin && p[-1] > ' ') --p;
	return {p, end};
}

template <int base>
inline char *batch(const char *begin, const char *p, char *out, char separator) {
	skip(begin, p);
	while (p != begin) {
#if defined(__AVX2__)
		while (p - begin >= 96) {
			const auto last = load(p - 32);
			auto bits = (std::uint64_t(separators(last)) << 32) | separators(load(p - 64));
			if (!short_pair<base>(p, last, bits, out, separator)) break;
			short_pair<base>(p, load(p - 32), bits, out, separator);
		}
		skip(begin, p);
		if (p == begin) break;
#endif
		const auto b = token(begin, p);
		skip(begin, p);
		const auto a = token(begin, p);
		*--out = separator;
		out = add<base>(a, b, out);
		skip(begin, p);
	}
	return out;
}

template <int base>
inline std::string sum(std::string_view a, std::string_view b) {
	std::size_t size = std::max(a.size(), b.size()) + 1;
	if (size >= 64) {
		const auto first = [](std::string_view s) {
			return s.front() == '+' ? 0 : decode<base>(s[s.front() == '-']);
		};
		if ((a.front() == '-') != (b.front() == '-')) --size;
		else if ((a.size() >= b.size() ? first(a) : 0) + (a.size() <= b.size() ? first(b) : 0) < base - 1) --size;
	}
#if defined(__cpp_lib_string_resize_and_overwrite)
	std::string result;
	result.resize_and_overwrite(size, [&](char *data, std::size_t n) {
		char *end = data + n;
		char *first = add<base>(a, b, end);
		if (first != data) std::memmove(data, first, end - first);
		return std::size_t(end - first);
	});
#else
	std::string result(size, '0');
	const auto first = add<base>(a, b, result.data() + size);
	result.erase(0, first - result.data());
#endif
	return result;
}

template <int base>
inline std::string_view sum_batch(std::string_view input, std::span<char> buffer, char separator) {
	assert(buffer.size() >= input.size());
	if (input.empty()) return {};
	char *end = buffer.data() + buffer.size();
	return {batch<base>(input.data(), input.data() + input.size(), end, separator), end};
}
}

[[nodiscard]] inline std::string bigint_add(std::string_view a, std::string_view b) {
	return bigint_add_detail::sum<10>(a, b);
}

[[nodiscard]] inline std::string_view bigint_add_batch(std::string_view input, std::span<char> buffer, char separator = '\n') {
	return bigint_add_detail::sum_batch<10>(input, buffer, separator);
}

[[nodiscard]] inline std::string bigint_add_hex(std::string_view a, std::string_view b) {
	return bigint_add_detail::sum<16>(a, b);
}

[[nodiscard]] inline std::string_view bigint_add_hex_batch(std::string_view input, std::span<char> buffer, char separator = '\n') {
	return bigint_add_detail::sum_batch<16>(input, buffer, separator);
}


#line 1 "test/fixtures/bigint_batch_io.hpp"



#line 7 "test/fixtures/bigint_batch_io.hpp"
#include <cstdio>
#if defined(__linux__)
#include <sys/mman.h>
#include <sys/stat.h>
#endif

template <std::size_t capacity, std::size_t factor = 1>
int run_bigint_batch(auto operation) {
#if defined(__linux__)
	alignas(1 << 21)
#endif
	static char output[capacity * factor];
	std::string_view input;
#if defined(__linux__)
	struct stat st;
	if (fstat(0, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
		void *p = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, 0, 0);
		if (p != MAP_FAILED) input = {static_cast<const char *>(p), std::size_t(st.st_size)};
	}
#endif
	if (input.empty()) {
		static char buffer[capacity];
		input = {buffer, std::fread(buffer, 1, sizeof buffer, stdin)};
	}
	while (!input.empty() && input.front() > ' ') input.remove_prefix(1);
	std::setbuf(stdout, nullptr);
	while (!input.empty()) {
		constexpr std::size_t chunk = 1 << 18;
		const auto newline = input.substr(0, 2 * chunk).find('\n', chunk);
		const auto length = newline == input.npos ? input.size() : newline + 1;
#if defined(__linux__)
		if (length >= 1 << 20) madvise(output, sizeof output, MADV_HUGEPAGE);
#endif
		const auto results = operation(input.substr(0, length), std::span<char>(output));
		if (std::fwrite(results.data(), 1, results.size(), stdout) != results.size()) return 1;
		input.remove_prefix(length);
	}
	return 0;
}


#line 4 "test/bigint_add_hex.test.cpp"

int main() {
	return run_bigint_batch<4 << 20>([](auto input, auto buffer) { return bigint_add_hex_batch(input, buffer); });
}
