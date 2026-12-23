#ifndef CP_BIGINT_HEX_HPP
#define CP_BIGINT_HEX_HPP

#include "bigint_add.hpp"
#include "../components/bigint_binary.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace bigint_hex_detail {
namespace bin = bigint_detail::binary;
namespace block = bigint_detail::block_division;
using bigint_add_detail::decode;
using bigint_add_detail::encode;
using bigint_add_detail::strip_sign;
using bin::Wide;
using bin::Word;
using bin::Words;

inline Wide read_short(std::string_view s) {
	Wide x = 0;
	for (char c : s) x = (x << 4) + decode<16>(c);
	return x;
}

inline char *write_short(Wide x, bool negative, char *end) {
	if (!x) {
		*--end = '0';
		return end;
	}
	do {
		*--end = encode<16>(x & 15);
		x >>= 4;
	} while (x);
	if (negative) *--end = '-';
	return end;
}

#if defined(__AVX2__)
inline __m256i read_four(const char *p) {
	auto two = [](const char *q) {
		auto x = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(q - 29)),
		                          _mm_loadu_si128(reinterpret_cast<const __m128i *>(q - 16)));
		x = bigint_add_detail::decode_digits<16>(_mm256_sub_epi8(x, _mm256_set1_epi8('0')));
		const auto order = _mm256_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, -1, -1, -1, 15, 14, 13, 12, 11, 10, 9, 8,
		                                    7, 6, 5, 4, 3, -1, -1, -1);
		return _mm256_maddubs_epi16(_mm256_shuffle_epi8(x, order), _mm256_set1_epi16(0x1001));
	};
	const auto v = _mm256_permute4x64_epi64(_mm256_packus_epi16(two(p), two(p - 26)), 0xd8);
	return _mm256_and_si256(_mm256_blend_epi32(v, _mm256_slli_epi64(v, 6), 0xaa), _mm256_set1_epi32(bin::mask));
}

inline void write_four(const Word *a, char *end) {
	const auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a));
	const auto merged = _mm256_or_si256(_mm256_and_si256(v, _mm256_set1_epi64x(bin::mask)),
	                                    _mm256_srli_epi64(_mm256_and_si256(v, _mm256_set1_epi64x(-4294967296LL)), 6));
	auto high = _mm256_srli_epi16(merged, 4);
	auto format = [](__m256i x) {
		return bigint_add_detail::reverse_lanes(bigint_add_detail::encode_digits<16>(_mm256_and_si256(x, _mm256_set1_epi8(15))));
	};
	const auto y = format(_mm256_unpacklo_epi8(merged, high)), z = format(_mm256_unpackhi_epi8(merged, high));
	_mm_storeu_si128(reinterpret_cast<__m128i *>(end - 16), _mm256_castsi256_si128(y));
	_mm_storeu_si128(reinterpret_cast<__m128i *>(end - 29), _mm256_castsi256_si128(z));
	_mm_storeu_si128(reinterpret_cast<__m128i *>(end - 42), _mm256_extracti128_si256(y, 1));
	_mm_storeu_si128(reinterpret_cast<__m128i *>(end - 55), _mm256_extracti128_si256(z, 1));
}
#endif

inline Word length(std::string_view s) {
	if (s.size() > bin::limit * 13 / 2) throw std::length_error("Hex integer too long");
	return (4 * s.size() + bin::bits - 1) / bin::bits;
}

inline void read_into(std::string_view s, std::span<Word> a) {
	Word i = 0;
#if defined(__AVX2__)
	while (s.size() >= 55) {
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(a.data() + i), read_four(s.data() + s.size()));
		i += 8;
		s.remove_suffix(52);
	}
#endif
	while (s.size() > 13) {
		auto x = read_short(s.substr(s.size() - 13));
		a[i++] = x & bin::mask;
		a[i++] = x >> bin::bits;
		s.remove_suffix(13);
	}
	auto x = read_short(s);
	a[i++] = x & bin::mask;
	if (i < a.size()) a[i] = x >> bin::bits;
}

template <bool extend = false>
inline Words read(std::string_view s) {
	Words a(length(s) + extend);
	if constexpr (extend) a.pop_back();
	read_into(s, a);
	bin::trim(a);
	return a;
}

inline char *write(std::span<const Word> a, bool negative, char *end) {
	if (a.empty()) {
		*--end = '0';
		return end;
	}
	Word i = 0, n = a.size();
#if defined(__AVX2__)
	while (n - i >= 10) {
		write_four(a.data() + i, end);
		end -= 52;
		i += 8;
	}
#endif
	for (; n - i > 2; i += 2) {
		Wide x = a[i] | (Wide(a[i + 1]) << bin::bits);
		for (unsigned j = 0; j < 13; ++j) {
			*--end = encode<16>(x & 15);
			x >>= 4;
		}
	}
	Wide x = a[i];
	if (n - i == 2) x |= Wide(a[i + 1]) << bin::bits;
	return write_short(x, negative, end);
}

inline char *product(std::string_view a, std::string_view b, char *end) {
	const bool sa = strip_sign(a), sb = strip_sign(b), negative = sa != sb;
	if (a == "0" || b == "0") {
		*--end = '0';
		return end;
	}
	if (a.size() <= 16 && b.size() <= 16) {
		const auto p = __uint128_t(read_short(a)) * read_short(b);
		if (p <= UINT64_MAX) return write_short(p, negative, end);
		auto x = Wide(p);
		for (int j = 0; j < 16; ++j) {
			*--end = encode<16>(x & 15);
			x >>= 4;
		}
		return write_short(p >> 64, negative, end);
	}
	if (a.size() < b.size()) std::swap(a, b);
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	const auto n = length(a), m = length(b);
	if (m > 96 && n + m < bigint_detail::fft_product::max_length && bin::use_fft()) {
		bin::FftProduct work(n + m);
		const std::span<Word> x{work.data(), n}, y{work.data() + n, m};
		read_into(a, x);
		read_into(b, y);
		return write(work.run(x, y), negative, end);
	}
#endif
	return write(bin::multiply(read(a), read(b)), negative, end);
}

inline char *copy_digits(std::string_view a, bool negative, char *end) {
	end -= a.size();
	std::memcpy(end, a.data(), a.size());
	if (negative && a != "0") *--end = '-';
	return end;
}

struct Result {
	char *quotient, *remainder;
};

inline Result quotient(std::string_view a, std::string_view b, char *end, char separator,
                       block::Workspace *workspace = nullptr) {
	const bool sa = strip_sign(a), sb = strip_sign(b);
	if (b == "0") throw std::domain_error("Division by zero");
	if (a.size() <= 16 && b.size() <= 16) {
		const Wide x = read_short(a), y = read_short(b);
		auto r = write_short(x % y, sa, end);
		r[-1] = separator;
		return {write_short(x / y, sa != sb, r - 1), r};
	}
	if (const auto [q, r] = bigint_detail::block_division::split_digits(a, b); !q.empty()) {
		auto mid = copy_digits(r, sa, end);
		mid[-1] = separator;
		return {copy_digits(q, sa != sb, mid - 1), mid};
	}
	auto [q, rem] = bin::divide_impl(read<true>(a), read(b), workspace);
	auto r = write(rem, sa, end);
	r[-1] = separator;
	return {write(q, sa != sb, r - 1), r};
}

#if defined(__AVX2__)
inline unsigned digit_count(Wide x) {
	return (std::bit_width(x | Wide(1)) + 3) / 4;
}

inline void store_pair(char *end, Wide hi, Wide lo) {
	const auto v = _mm256_setr_epi64x(hi, 0, lo, 0);
	const auto x = _mm256_unpacklo_epi8(v, _mm256_srli_epi16(v, 4));
	bigint_add_detail::store(end - 32, bigint_add_detail::encode_digits<16>(
	                                       bigint_add_detail::reverse_lanes(_mm256_and_si256(x, _mm256_set1_epi8(15)))));
}

inline char *store_short(char *end, Wide x, bool negative) {
	const auto v = _mm_cvtsi64_si128(x);
	const auto digits = _mm_unpacklo_epi8(v, _mm_srli_epi16(v, 4));
	auto order = _mm_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
	auto text = _mm_shuffle_epi8(_mm_loadu_si128(reinterpret_cast<const __m128i *>("0123456789ABCDEF")),
	                             _mm_shuffle_epi8(_mm_and_si128(digits, _mm_set1_epi8(15)), order));
	_mm_storeu_si128(reinterpret_cast<__m128i *>(end - 16), text);
	end -= digit_count(x);
	end[-1] = '-';
	return end - (negative && x != 0);
}

inline Word read_four_digits(const char *end, unsigned count) {
	Word v;
	std::memcpy(&v, end - 4, 4);
	v &= ~0u << (32 - 8 * count);
	v = (v & 0x0f0f0f0fu) + 9 * ((v >> 6) & 0x01010101u);
	v = __builtin_bswap32(v);
	v = (v | (v >> 4)) & 0x00ff00ffu;
	return (v | (v >> 8)) & 0xffffu;
}

inline char *write_four_digits(char *end, Word x) {
	static constexpr auto pairs = [] {
		std::array<Word, 256> table{};
		for (Word i = 0; i < 256; ++i) table[i] = Word(encode<16>(i >> 4)) | (Word(encode<16>(i & 15)) << 8);
		return table;
	}();
	const Word digits = pairs[x >> 8] | (pairs[x & 255] << 16);
	std::memcpy(end - 4, &digits, 4);
	return end - (std::bit_width(x | 1u) + 3) / 4;
}

template <bool divide>
inline bool compact(const char *&p, char *&out, char separator, char between, bigint_add_detail::Block last, Wide &bits) {
	using bigint_add_detail::Block;
	using bigint_add_detail::load;
	using bigint_add_detail::reverse_lanes;
	using bigint_add_detail::short_digits;
	unsigned right = std::countr_zero(bits), total = std::countr_zero(bits & (bits - 1)), left = total - right - 1;
	constexpr unsigned bound = divide ? 16 : 31;
	if (right - 1 >= bound || left - 1 >= bound) return false;
	if constexpr (divide) {
		if (left <= 4 && right <= 4 && *(p - total) >= '0' && *(p - right) >= '0') {
			const Word a = read_four_digits(p - right - 1, left), b = read_four_digits(p, right);
			if (!b) throw std::domain_error("Division by zero");
			p -= total + 1;
			bits >>= total + 1;
			*--out = separator;
			out = write_four_digits(out, a % b);
			*--out = between;
			out = write_four_digits(out, a / b);
			return true;
		}
	}
	const bool sa = *(p - total) == '-', sb = *(p - right) == '-';
	auto bin16 = [](Block x, unsigned n) {
		return _mm256_maddubs_epi16(reverse_lanes(short_digits<16>(x, n)), _mm256_set1_epi16(0x1001));
	};
	const auto packed = _mm256_packus_epi16(bin16(load(p - right - 33), left), bin16(last, right));
	const Wide a = _mm256_extract_epi64(packed, 2), b = _mm256_extract_epi64(packed, 3);
	p -= total + 1;
	if constexpr (divide) bits >>= total + 1;
	*--out = separator;
	if constexpr (divide) {
		if (!b) throw std::domain_error("Division by zero");
		out = store_short(out, a % b, sa);
		*--out = between;
		out = store_short(out, a / b, sa != sb);
	} else {
		const Wide x = _mm256_extract_epi64(packed, 0), y = _mm256_extract_epi64(packed, 1);
		const auto u = __uint128_t(a) * b;
		const auto v = __uint128_t(a) * y + (u >> 64);
		const auto w = __uint128_t(b) * x + Wide(v);
		const auto z = __uint128_t(x) * y + (v >> 64) + (w >> 64);
		store_pair(out, Wide(w), Wide(u));
		store_pair(out - 32, Wide(z >> 64), Wide(z));
		const auto lo = Wide(w) ? 16 + digit_count(Wide(w)) : digit_count(Wide(u));
		const auto hi = Wide(z >> 64) ? 48 + digit_count(Wide(z >> 64)) : 32 + digit_count(Wide(z));
		out -= z ? hi : lo;
		out[-1] = '-';
		out -= ((sa != sb) & bool(z | w | u));
	}
	return true;
}
#endif

template <bool divide>
inline std::string_view batch(std::string_view input, std::span<char> buffer, char separator, char between) {
	std::conditional_t<divide, block::Workspace, std::nullptr_t> workspace{};
	assert(input.size() <= buffer.size() / (divide ? 2 : 1));
	if (input.empty()) return {};
	const char *begin = input.data(), *p = begin + input.size();
	char *end = buffer.data() + buffer.size(), *out = end;
	bigint_add_detail::skip(begin, p);
	while (p != begin) {
#if defined(__AVX2__)
		while (p - begin >= 128) {
			using bigint_add_detail::load;
			using bigint_add_detail::reverse_separators;
			const auto last = load(p - 32);
			auto bits = (Wide(reverse_separators(load(p - 64))) << 32) | reverse_separators(last);
			if (!compact<divide>(p, out, separator, between, last, bits)) break;
			if constexpr (divide) compact<true>(p, out, separator, between, load(p - 32), bits);
		}
		bigint_add_detail::skip(begin, p);
		if (p == begin) break;
#endif
		const auto b = bigint_add_detail::token(begin, p);
		bigint_add_detail::skip(begin, p);
		const auto a = bigint_add_detail::token(begin, p);
		*--out = separator;
		if constexpr (divide)
			out = quotient(a, b, out, between, &workspace).quotient;
		else
			out = product(a, b, out);
		bigint_add_detail::skip(begin, p);
	}
	return {out, end};
}
}

[[nodiscard]] inline std::string bigint_multiply_hex(std::string_view a, std::string_view b) {
	std::string result(a.size() + b.size(), '0');
	auto p = bigint_hex_detail::product(a, b, result.data() + result.size());
	result.erase(0, p - result.data());
	return result;
}

[[nodiscard]] inline std::pair<std::string, std::string> bigint_divmod_hex(std::string_view a, std::string_view b) {
	std::string result(a.size() + b.size() + 2, '0');
	auto [q, r] = bigint_hex_detail::quotient(a, b, result.data() + result.size(), ' ');
	return {std::string(q, r - 1), std::string(r, result.data() + result.size())};
}

[[nodiscard]] inline std::string_view bigint_multiply_hex_batch(std::string_view input, std::span<char> buffer,
                                                                char separator = '\n') {
	return bigint_hex_detail::batch<false>(input, buffer, separator, ' ');
}

[[nodiscard]] inline std::string_view bigint_divmod_hex_batch(std::string_view input, std::span<char> buffer, char separator = '\n',
                                                              char between = ' ') {
	return bigint_hex_detail::batch<true>(input, buffer, separator, between);
}

#endif
