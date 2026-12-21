#ifndef CP_BIGINT_DIVMOD_HPP
#define CP_BIGINT_DIVMOD_HPP

#include "bigint_add.hpp"
#include "bigint.hpp"
#include <array>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace bigint_divmod_detail {
using Word = std::uint32_t;
using Wide = std::uint64_t;
using Words = std::vector<Word>;
using bigint_add_detail::strip_sign;
namespace block = bigint_detail::block_division;

using bigint_detail::quads;

inline void store_eight(char *p, Word x) {
	std::memcpy(p, quads[x / 10000].data(), 4);
	std::memcpy(p + 4, quads[x % 10000].data(), 4);
}

inline char *write_top(char *p, Word x, bool neg) {
	char tmp[8];
	store_eight(tmp, x);
	unsigned i = 0;
	while (i < 7 && tmp[i] == '0') ++i;
	p -= 8 - i;
	std::memcpy(p, tmp + i, 8 - i);
	if (neg && x) *--p = '-';
	return p;
}

inline char *write_word(char *p, Wide x, bool neg) {
	if (x >= 10000000000000000ULL) {
		p -= 8;
		store_eight(p, x % 100000000);
		x /= 100000000;
	}
	if (x >= 100000000) {
		p -= 8;
		store_eight(p, x % 100000000);
		x /= 100000000;
	}
	return write_top(p, x, neg);
}

inline Wide read_word(std::string_view s) {
	Wide v = 0;
	for (char c : s) v = v * 10 + (c - '0');
	return v;
}

#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
inline Words read(std::string_view s) {
	Words a((s.size() + 7) / 8);
	unsigned i = 0;
#if defined(__AVX2__)
	while (s.size() >= 64) {
		auto parse = [](const char *p) {
			const auto x = _mm256_sub_epi8(bigint_add_detail::load(p), _mm256_set1_epi8('0'));
			const auto y = _mm256_maddubs_epi16(x, _mm256_set1_epi16((1 << 8) + 10));
			return _mm256_madd_epi16(y, _mm256_set1_epi32((1 << 16) + 100));
		};
		auto end = s.data() + s.size();
		const auto digits = _mm256_packus_epi32(parse(end - 64), parse(end - 32));
		const auto pairs = _mm256_madd_epi16(digits, _mm256_set1_epi32((1 << 16) + 10000));
		bigint_add_detail::store(a.data() + i, _mm256_permutevar8x32_epi32(pairs, _mm256_setr_epi32(7, 6, 3, 2, 5, 4, 1, 0)));
		s.remove_suffix(64);
		i += 8;
	}
#endif
	while (s.size() >= 8) {
		Wide v;
		std::memcpy(&v, s.data() + s.size() - 8, 8);
		v &= 0x0f0f0f0f0f0f0f0fULL;
		v = (v * 10 + (v >> 8)) & 0x00ff00ff00ff00ffULL;
		v = (v * 100 + (v >> 16)) & 0x0000ffff0000ffffULL;
		a[i++] = Word(v * 10000 + (v >> 32));
		s.remove_suffix(8);
	}
	if (!s.empty()) a[i] = read_word(s);
	return a;
}

inline char *write(char *end, const Words &a, bool neg) {
	if (a.empty()) {
		*--end = '0';
		return end;
	}
	for (std::size_t i = 0; i + 1 < a.size(); ++i) {
		end -= 8;
		store_eight(end, a[i]);
	}
	return write_top(end, a.back(), neg);
}
#endif

struct Result {
	char *quotient, *remainder;
};

inline char *copy_digits(char *end, std::string_view s, bool neg) {
	end -= s.size();
	std::memcpy(end, s.data(), s.size());
	if (neg && s != "0") *--end = '-';
	return end;
}

inline Result divide(std::string_view a, std::string_view b, char *end, char between) {
	const bool sa = strip_sign(a), sb = strip_sign(b);
	if (b == "0") throw std::domain_error("Division by zero");
	if (a.size() <= 18 && b.size() <= 18) {
		Wide x = read_word(a), y = read_word(b);
		auto r = write_word(end, x % y, sa);
		r[-1] = between;
		return {write_word(r - 1, x / y, sa != sb), r};
	}
	if (b == "1") {
		end[-1] = '0';
		end[-2] = between;
		return {copy_digits(end - 2, a, sa != sb), end - 1};
	}
	const int order = a.size() == b.size() ? a.compare(b) : (a.size() < b.size() ? -1 : 1);
	if (!order) {
		end[-1] = '0';
		end[-2] = between;
		return {write_top(end - 2, 1, sa != sb), end - 1};
	}
	if (order < 0) {
		auto r = copy_digits(end, a, sa);
		r[-1] = between;
		r[-2] = '0';
		return {r - 2, r};
	}
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	if (a.size() <= 8 * (1u << 24) && b.size() <= 8 * ((1u << 18) - 2) && __builtin_cpu_supports("avx2") &&
	    __builtin_cpu_supports("fma") && _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST) {
		auto [q, r] = block::Division<10000>::divide(read(a), read(b));
		auto mid = write(end, r, sa);
		mid[-1] = between;
		return {write(mid - 1, q, sa != sb), mid};
	}
#endif
	auto [q, r] = divmod(BigInt(a), BigInt(b));
	auto mid = copy_digits(end, r.to_string(), sa);
	mid[-1] = between;
	return {copy_digits(mid - 1, q.to_string(), sa != sb), mid};
}
#if defined(__AVX2__)
inline char *store_short(char *p, Wide x, bool negative) {
	if (x >= 100000000) {
		p -= 8;
		store_eight(p, x % 100000000);
		x /= 100000000;
	}
	Word hi, lo;
	std::memcpy(&hi, quads[x / 10000].data(), 4);
	std::memcpy(&lo, quads[x % 10000].data(), 4);
	Wide u = hi + (Wide(lo) << 32);
	std::memcpy(p - 8, &u, 8);
	p -= 8 - (std::countr_zero((u ^ 0x3030303030303030ULL) | 0x0100000000000000ULL) >> 3);
	p[-1] = '-';
	return p - (negative && x != 0);
}

inline bool compact(const char *&p, char *&out, char separator, char between, bigint_add_detail::Block last, Wide &bits) {
	using bigint_add_detail::load;
	using bigint_add_detail::short_digits;
	const unsigned right = std::countr_zero(bits), total = std::countr_zero(bits & (bits - 1)), left = total - right - 1;
	if (right - 1 >= 16 || left - 1 >= 16) return false;
	const bool sa = *(p - total) == '-', sb = *(p - right) == '-';
	if (left <= 4 && right <= 4 && !(sa || sb) && *(p - total) != '+' && *(p - right) != '+') {
		auto read4 = [](const char *e, unsigned n) {
			Word v;
			std::memcpy(&v, e - 4, 4);
			v &= 0x0f0f0f0fU << (32 - n * 8);
			v = (v * 10 + (v >> 8)) & 0x00ff00ffU;
			return (v * 100 + (v >> 16)) & 65535u;
		};
		auto put4 = [](char *p, Word x) {
			Word v;
			std::memcpy(&v, quads[x].data(), 4);
			std::memcpy(p - 4, &v, 4);
			return p - 4 + (std::countr_zero((v ^ 0x30303030u) | 0x01000000u) >> 3);
		};
		Word a = read4(p - right - 1, left), b = read4(p, right);
		if (!b) throw std::domain_error("Division by zero");
		p -= total + 1;
		bits >>= total + 1;
		*--out = separator;
		out = put4(out, a % b);
		*--out = between;
		out = put4(out, a / b);
		return true;
	}
	auto x = short_digits<10>(load(p - right - 33), left), y = short_digits<10>(last, right);
	auto z = _mm256_permute2x128_si256(x, y, 0x31);
	const auto h = _mm256_maddubs_epi16(z, _mm256_set1_epi16((1 << 8) + 10));
	const auto s = _mm256_madd_epi16(h, _mm256_set1_epi32((1 << 16) + 100));
	const auto t = _mm256_madd_epi16(_mm256_packus_epi32(s, s), _mm256_set1_epi32((1 << 16) + 10000));
	Wide a = Wide(_mm256_extract_epi32(t, 0)) * 100000000 + _mm256_extract_epi32(t, 1);
	Wide b = Wide(_mm256_extract_epi32(t, 4)) * 100000000 + _mm256_extract_epi32(t, 5);
	if (!b) throw std::domain_error("Division by zero");
	p -= total + 1;
	bits >>= total + 1;
	*--out = separator;
	out = store_short(out, a % b, sa);
	*--out = between;
	out = store_short(out, a / b, sa != sb);
	return true;
}
#endif
inline std::string_view batch(std::string_view input, std::span<char> buffer, char separator, char between) {
	assert(buffer.size() / 2 >= input.size());
	if (input.empty()) return {};
	const char *begin = input.data(), *p = begin + input.size();
	char *end = buffer.data() + buffer.size(), *out = end;
	bigint_add_detail::skip(begin, p);
	while (p != begin) {
#if defined(__AVX2__)
		while (p - begin >= 96) {
			using bigint_add_detail::load;
			using bigint_add_detail::reverse_separators;
			const auto last = load(p - 32);
			Wide bits = (Wide(reverse_separators(load(p - 64))) << 32) | reverse_separators(last);
			if (!compact(p, out, separator, between, last, bits)) break;
			compact(p, out, separator, between, load(p - 32), bits);
		}
		bigint_add_detail::skip(begin, p);
		if (p == begin) break;
#endif
		const auto b = bigint_add_detail::token(begin, p);
		bigint_add_detail::skip(begin, p);
		const auto a = bigint_add_detail::token(begin, p);
		*--out = separator;
		out = divide(a, b, out, between).quotient;
		bigint_add_detail::skip(begin, p);
	}
	return {out, end};
}
}

[[nodiscard]] inline std::pair<std::string, std::string> bigint_divmod(std::string_view a, std::string_view b) {
	std::string result(a.size() + b.size() + 2, '0');
	auto [q, r] = bigint_divmod_detail::divide(a, b, result.data() + result.size(), ' ');
	return {std::string(q, r - 1), std::string(r, result.data() + result.size())};
}

[[nodiscard]] inline std::string_view bigint_divmod_batch(std::string_view input, std::span<char> buffer, char separator = '\n',
                                                          char between = ' ') {
	return bigint_divmod_detail::batch(input, buffer, separator, between);
}
#endif
