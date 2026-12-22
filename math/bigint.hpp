#ifndef BIGINT_HPP
#define BIGINT_HPP

#include "../components/bigint_magnitude.hpp"
#include "../components/is_prime_core.hpp"
#include "kth_root.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <ios>
#include <istream>
#include <limits>
#include <ostream>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace bigint_detail {
inline constexpr auto quads = [] {
	std::array<std::array<char, 4>, 10000> table{};
	for (int i = 0; i < 10000; ++i)
		table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
	return table;
}();
}

class [[gnu::warn_unused]] BigInt {
	using Word = bigint_detail::Word;
	using Magnitude = bigint_detail::Magnitude;
	using Wide = __uint128_t;
	static constexpr Word base = bigint_detail::base;
	static constexpr std::uint64_t double_base = std::uint64_t(base) * base;
	static constexpr Wide compact_limit = Wide(double_base) * double_base;
	Wide compact_ = 0;
	Magnitude digits_;
	int sign_ = 0;

	static std::span<const Word> unpack(Wide value, std::array<Word, 5> &words) {
		std::size_t count = 0;
		while (value) {
			words[count++] = Word(value % base);
			value /= base;
		}
		return {words.data(), count};
	}
	void assign(Wide value, int sign) {
		if (value < compact_limit) {
			digits_.clear();
			compact_ = value;
		} else {
			std::array<Word, 5> buffer;
			auto words = unpack(value, buffer);
			digits_.assign(words.begin(), words.end());
			compact_ = 0;
		}
		sign_ = value ? sign : 0;
	}
	void compact_digits() {
		if (digits_.size() > 4) return;
		Wide value = 0;
		for (std::size_t i = digits_.size(); i--;) value = value * base + digits_[i];
		assign(value, sign_);
	}
	[[gnu::noinline]] static std::pair<BigInt, BigInt> divide_large(const BigInt &a, const BigInt &b) {
		if (b.compact() && b.compact_ < double_base) {
			const auto divisor = std::uint64_t(b.compact_);
			Magnitude quotient(a.digits_.size() - 1);
			const auto rem = bigint_detail::block_division::divide_two<base>(
				a.digits_.data(), quotient.data(), quotient.size(), divisor, a.digits_.back());
			bigint_detail::trim(quotient);
			return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(rem, a.sign_)};
		}
		Magnitude b_buffer;
		auto [quotient, remainder] = bigint_detail::divide(a.digits_, b.magnitude(b_buffer));
		return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(std::move(remainder), a.sign_)};
	}
	BigInt(Magnitude digits, int sign) : digits_(std::move(digits)), sign_(sign) { compact_digits(); }
	BigInt(Wide value, int sign) { assign(value, sign); }
	bool compact() const { return digits_.empty(); }
	const Magnitude &magnitude(Magnitude &buffer) const {
		if (!compact()) return digits_;
		std::array<Word, 5> words;
		auto used = unpack(compact_, words);
		buffer.assign(used.begin(), used.end());
		return buffer;
	}
	int compare_magnitude(const BigInt &other) const {
		if (compact() && other.compact()) return (compact_ > other.compact_) - (compact_ < other.compact_);
		if (compact() != other.compact()) return compact() ? -1 : 1;
		return bigint_detail::compare(digits_, other.digits_);
	}
	BigInt &add(const BigInt &other, int factor) {
		int sign = other.sign_ * factor;
		if (!sign) return *this;
		if (!sign_) {
			*this = other;
			sign_ = sign;
		} else if (compact() && other.compact()) {
			if (sign_ == sign) assign(compact_ + other.compact_, sign_);
			else if (compact_ >= other.compact_) assign(compact_ - other.compact_, sign_);
			else assign(other.compact_ - compact_, sign);
		} else if (compact()) {
			BigInt result(other);
			result.sign_ = sign;
			std::array<Word, 5> buffer;
			auto words = unpack(compact_, buffer);
			if (sign_ == sign) bigint_detail::add_words(result.digits_, words);
			else {
				bigint_detail::subtract_words(result.digits_, words);
				result.compact_digits();
			}
			*this = std::move(result);
		} else if (other.compact()) {
			std::array<Word, 5> buffer;
			auto words = unpack(other.compact_, buffer);
			if (sign_ == sign) bigint_detail::add_words(digits_, words);
			else {
				bigint_detail::subtract_words(digits_, words);
				compact_digits();
			}
		} else if (sign_ == sign) bigint_detail::add(digits_, other.digits_);
		else {
			int order = bigint_detail::compare(digits_, other.digits_);
			if (!order) assign(0, 0);
			else if (order > 0) {
				bigint_detail::subtract(digits_, other.digits_);
				compact_digits();
			} else {
				BigInt result(other);
				bigint_detail::subtract(result.digits_, digits_);
				result.sign_ = sign;
				result.compact_digits();
				*this = std::move(result);
			}
		}
		return *this;
	}
	BigInt &step(int direction) {
		if (compact()) {
			if (sign_ == -direction) assign(compact_ - 1, sign_);
			else assign(compact_ + 1, direction);
		} else if (sign_ == -direction) {
			bigint_detail::decrement(digits_);
			compact_digits();
		} else bigint_detail::increment(digits_);
		return *this;
	}
	[[gnu::always_inline]] static Word parse_word(const char *text, std::size_t count) {
		std::size_t i = 0;
		Word value = 0;
		if constexpr (std::endian::native == std::endian::little && '0' == 48) {
			if (count >= 8) {
				std::uint64_t bytes;
				std::memcpy(&bytes, text, 8);
				if (((bytes + 0x4646464646464646ULL) | (bytes - 0x3030303030303030ULL)) & 0x8080808080808080ULL)
					throw std::invalid_argument("BigInt decimal string");
				bytes &= 0x0f0f0f0f0f0f0f0fULL;
				bytes = (bytes * 10 + (bytes >> 8)) & 0x00ff00ff00ff00ffULL;
				bytes = (bytes * 100 + (bytes >> 16)) & 0x0000ffff0000ffffULL;
				value = Word(bytes * 10000 + (bytes >> 32));
				i = 8;
			}
		}
		for (; i < count; ++i) {
			unsigned digit = unsigned(text[i] - '0');
			if (digit > 9) throw std::invalid_argument("BigInt decimal string");
			value = value * 10 + digit;
		}
		return value;
	}
#if defined(__AVX2__)
	[[gnu::always_inline]] static __m128i parse_pairs(__m128i x) {
		const auto pairs = _mm_maddubs_epi16(x, _mm_set1_epi16(0x010a));
		const auto groups = _mm_madd_epi16(pairs, _mm_set1_epi32(0x00010064));
		return _mm_madd_epi16(_mm_packs_epi32(groups, groups), _mm_set1_epi32(0x00012710));
	}
	[[gnu::always_inline]] static std::uint64_t parse_short(const char *text, std::size_t length) {
		if (length < 8) return parse_word(text, length);
		if (length > 16) return std::uint64_t(parse_word(text, length - 9)) * base + parse_word(text + length - 9, 9);
		const auto zero = _mm_set1_epi8('0');
		const auto head = _mm_sub_epi8(_mm_loadl_epi64(reinterpret_cast<const __m128i *>(text)), zero);
		const auto tail = _mm_sub_epi8(_mm_loadl_epi64(reinterpret_cast<const __m128i *>(text + length - 8)), zero);
		const auto shift = _mm_cvtsi32_si128((16 - length) * 8);
		const auto bytes = _mm_unpacklo_epi64(_mm_sll_epi64(head, shift), tail);
		const auto bad = _mm_subs_epu8(bytes, _mm_set1_epi8(9));
		if (!_mm_testz_si128(bad, bad)) throw std::invalid_argument("BigInt decimal string");
		const auto digits = parse_pairs(bytes);
		return std::uint64_t(_mm_cvtsi128_si32(digits)) * 100000000 + _mm_extract_epi32(digits, 1);
	}
	static void parse_blocks(Word *dst, const char *text, std::size_t n) {
		const auto zero = _mm256_set1_epi8('0'), tens = _mm256_set1_epi16(0x010a);
		auto largest = _mm256_setzero_si256();
		auto extra = _mm_setzero_si128();
		for (; n >= 4; n -= 4, dst += 4) {
			const char *p = text + 9 * (n - 4);
			const auto input = _mm256_loadu2_m128i(reinterpret_cast<const __m128i *>(p + 19), reinterpret_cast<const __m128i *>(p + 1));
			const auto bytes = _mm256_sub_epi8(input, zero);
			largest = _mm256_max_epu8(largest, bytes);
			const auto groups = _mm256_madd_epi16(_mm256_maddubs_epi16(bytes, tens), _mm256_set1_epi32(0x00010064));
			const auto digits = _mm256_madd_epi16(_mm256_packs_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
			const auto x = _mm_unpacklo_epi64(_mm256_castsi256_si128(digits), _mm256_extracti128_si256(digits, 1));
			const auto y = _mm_sub_epi32(_mm_setr_epi32(p[0], p[17], p[18], p[35]), _mm_set1_epi32('0'));
			extra = _mm_max_epu32(extra, y);
			const auto high = _mm_mullo_epi32(x, _mm_setr_epi32(1, 10, 1, 10));
			const auto low = _mm_mullo_epi32(y, _mm_setr_epi32(100000000, 1, 100000000, 1));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(dst), _mm_shuffle_epi32(_mm_add_epi32(high, low), 0x1b));
		}
		const auto bad = _mm256_subs_epu8(largest, _mm256_set1_epi8(9));
		const auto valid = _mm_cmpeq_epi32(_mm_min_epu32(extra, _mm_set1_epi32(9)), extra);
		if (!_mm256_testz_si256(bad, bad) || _mm_movemask_epi8(valid) != 0xffff)
			throw std::invalid_argument("BigInt decimal string");
		for (; n; --n) *dst++ = parse_word(text + 9 * (n - 1), 9);
	}
#endif
	static void format_word(char *out, Word value) {
		out[0] = char('0' + value / 100000000);
		std::memcpy(out + 1, bigint_detail::quads[value / 10000 % 10000].data(), 4);
		std::memcpy(out + 5, bigint_detail::quads[value % 10000].data(), 4);
	}
	[[gnu::always_inline]] static char *format_high(char *out, Word value) {
		if constexpr (std::endian::native != std::endian::little || '0' != 48)
			return std::to_chars(out, out + 9, value).ptr;
		const Word high = value / 100000000;
		*out = char('0' + high);
		out += high != 0;
		Word a, b;
		std::memcpy(&a, bigint_detail::quads[value / 10000 % 10000].data(), 4);
		std::memcpy(&b, bigint_detail::quads[value % 10000].data(), 4);
		std::uint64_t digits = a | (std::uint64_t(b) << 32);
		const auto nonzero = (digits ^ 0x3030303030303030ULL) | high | 0x0100000000000000ULL;
		const unsigned skip = std::countr_zero(nonzero) / 8;
		digits >>= skip * 8;
		std::memcpy(out, &digits, 8);
		return out + (8 - skip);
	}
	static Magnitude multiply_compact(Wide a, Wide b) {
		const auto a_high = std::uint64_t(a / double_base), a_low = std::uint64_t(a % double_base);
		const auto b_high = std::uint64_t(b / double_base), b_low = std::uint64_t(b % double_base);
		const Wide low = Wide(a_low) * b_low;
		const Wide middle = Wide(a_high) * b_low + Wide(a_low) * b_high + low / double_base;
		const Wide high = Wide(a_high) * b_high + middle / double_base;
		const std::array words{std::uint64_t(low % double_base), std::uint64_t(middle % double_base),
			std::uint64_t(high % double_base), std::uint64_t(high / double_base)};
		Magnitude result(8);
		for (std::size_t i = 0; i < words.size(); ++i) {
			result[2 * i] = Word(words[i] % base);
			result[2 * i + 1] = Word(words[i] / base);
		}
		bigint_detail::trim(result);
		return result;
	}
	static BigInt sum(const BigInt &a, const BigInt &b, int factor) {
		if (a.compact() && b.compact()) {
			const auto value = __int128_t(a.compact_) * a.sign_ + __int128_t(b.compact_) * (factor * b.sign_);
			const auto mask = value >> 127;
			return BigInt(Wide((value ^ mask) - mask), int(mask) | 1);
		}
		return sum_large(a, b, factor);
	}
	static BigInt sum_large(const BigInt &a, const BigInt &b, int factor) {
		const bool subtract = a.sign_ != factor * b.sign_;
		const int order = subtract ? a.compare_magnitude(b) : (a.digits_.size() >= b.digits_.size() ? 1 : -1);
		if (!order) return {};
		const BigInt &x = order > 0 ? a : b, &y = order > 0 ? b : a;
		BigInt result;
		result.sign_ = order > 0 ? a.sign_ : factor * b.sign_;
		result.digits_.reserve(x.digits_.size() + !subtract);
		result.digits_.assign(x.digits_.begin(), x.digits_.end());
		std::array<Word, 5> buffer;
		auto words = y.compact() ? unpack(y.compact_, buffer) : std::span<const Word>(y.digits_);
		if (subtract) {
			bigint_detail::subtract_words(result.digits_, words);
			result.compact_digits();
		} else bigint_detail::add_words(result.digits_, words);
		return result;
	}

	using Limb = std::uint64_t;
	using Binary = std::vector<Limb>;

	static BigInt two_power(Limb k) {
		BigInt x(Wide(1) << (k % 119), 1);
		if (k < 119) return x;
		BigInt factor(Wide(1) << 119, 1);
		for (k /= 119; k; k >>= 1) {
			if (k & 1) x *= factor;
			if (k > 1) factor *= factor;
		}
		return x;
	}
	Binary binary() const {
		if (compact()) {
			if (!compact_) return {};
			if (compact_ <= UINT64_MAX) return {Limb(compact_)};
			return {Limb(compact_), Limb(compact_ >> 64)};
		}
		if (digits_.size() > 256) {
			std::size_t half = digits_.size() / 4;
			auto [hi, lo] = divmod(*this, two_power(64 * half));
			auto result = lo.binary(), upper = hi.binary();
			result.resize(half);
			result.insert(result.end(), upper.begin(), upper.end());
			return result;
		}
		Binary result;
		result.reserve(digits_.size() / 2 + 1);
		for (auto i = digits_.rbegin(); i != digits_.rend(); ++i) {
			Wide carry = *i;
			for (auto &v : result) {
				carry += Wide(v) * base;
				v = Limb(carry);
				carry >>= 64;
			}
			if (carry) result.push_back(Limb(carry));
		}
		return result;
	}
	static BigInt from_binary(std::span<const Limb> words) {
		while (!words.empty() && !words.back()) words = words.first(words.size() - 1);
		if (words.empty()) return {};
		if (words.size() <= 2) return BigInt((Wide(words.size() == 2 ? words[1] : 0) << 64) | words[0], 1);
		if (words.size() > 128) {
			auto half = words.size() / 2;
			return from_binary(words.subspan(half)) * two_power(64 * half) + from_binary(words.first(half));
		}
		Magnitude result;
		result.reserve(3 * words.size());
		for (std::size_t i = words.size(); i--;) {
			for (int shift : {32, 0}) {
				Limb carry = Word(words[i] >> shift);
				for (auto &v : result) {
					carry += Limb(v) << 32;
					v = Word(carry % base);
					carry /= base;
				}
				while (carry) {
					result.push_back(Word(carry % base));
					carry /= base;
				}
			}
		}
		return BigInt(std::move(result), 1);
	}
	template<class Op>
	static BigInt bitwise(const BigInt &a, const BigInt &b, Op op) {
		if (a.compact() && b.compact()) {
			Wide x = a.sign_ < 0 ? -a.compact_ : a.compact_;
			Wide y = b.sign_ < 0 ? -b.compact_ : b.compact_;
			Wide z = op(x, y);
			return z >> 127 ? BigInt(-z, -1) : BigInt(z, 1);
		}
		if (a.compact()) return bitwise(b, a, op);
		if (b.compact() && b.sign_ >= 0) {
			Wide low = 0;
			for (auto i = std::min<std::size_t>(15, a.digits_.size()); i--;) low = low * base + a.digits_[i];
			if (a.sign_ < 0) low = -low;
			Wide result = op(low, b.compact_);
			if (!op(Wide(1), Wide(0))) return BigInt(result, 1);
			return a + (result >= low ? BigInt(result - low, 1) : BigInt(low - result, -1));
		}
		auto x = a.sign_ < 0 ? (a + 1).binary() : a.binary();
		auto y = b.sign_ < 0 ? (b + 1).binary() : b.binary();
		Limb sx = Limb(0) - (a.sign_ < 0), sy = Limb(0) - (b.sign_ < 0), sz = op(sx, sy);
		x.resize(std::max(x.size(), y.size()));
		y.resize(x.size());
		for (std::size_t i = 0; i < x.size(); ++i) x[i] = op(x[i] ^ sx, y[i] ^ sy) ^ sz;
		auto result = from_binary(x);
		if (sz) { ++result; result.sign_ = -1; }
		return result;
	}
	static bool lehmer(BigInt &a, BigInt &b) {
		const auto n = a.digits_.size();
		if (n > b.digits_.size() + 1) return false;
		using I = std::int64_t;
		I x = I(a.digits_.back()) * base + a.digits_[n - 2];
		I y = (n == b.digits_.size() ? I(b.digits_.back()) * base : 0) + b.digits_[n - 2];
		const int shift = std::bit_width(a.digits_.back());
		x = I((Wide(x) * base + a.digits_[n - 3]) >> shift);
		y = I((Wide(y) * base + b.digits_[n - 3]) >> shift);
		I u = 1, v = 0, w = 0, z = 1;
		while (y + w > 0 && y + z > 0) {
			I q = (x + u) / (y + w);
			if (q <= 0 || q != (x + v) / (y + z) || q >= base) break;
			I r = u - q * w, s = v - q * z;
			if (std::abs(r) >= base || std::abs(s) >= base) break;
			u = w, v = z, w = r, z = s;
			I next = x - q * y;
			x = y, y = next;
		}
		if (!v) return false;
		b.digits_.resize(n);
		I first = 0, second = 0;
		for (std::size_t i = 0; i < n; ++i) {
			const I lhs = a.digits_[i], rhs = b.digits_[i];
			const Limb r = Limb(first + u * lhs + v * rhs + I(double_base));
			const Limb s = Limb(second + w * lhs + z * rhs + I(double_base));
			a.digits_[i] = Word(r % base);
			b.digits_[i] = Word(s % base);
			first = I(r / base) - base;
			second = I(s / base) - base;
		}
		assert(!first && !second);
		bigint_detail::trim(a.digits_);
		bigint_detail::trim(b.digits_);
		a.compact_digits();
		b.compact_digits();
		return true;
	}
	static BigInt power(BigInt x, Limb k) {
		BigInt result(1);
		for (; k; k >>= 1) {
			if (k & 1) result *= x;
			if (k > 1) x *= x;
		}
		return result;
	}
	struct ModularPower {
		Binary modulus, one, square, work;
		Binary reciprocal, quotient, correction;
		Limb inverse = 0;
		explicit ModularPower(const BigInt &m) : modulus(m.binary()), work(2 * modulus.size() + 1) {
			const auto n = modulus.size();
			if (!(modulus[0] & 1)) {
				one.resize(n);
				one[0] = 1;
				reciprocal = (two_power(128 * n) / m).binary();
				quotient.resize(2 * n + 3);
				correction.resize(n + 1);
				return;
			}
			inverse = 1;
			for (int i = 0; i < 6; ++i) inverse *= 2 - modulus[0] * inverse;
			inverse = -inverse;
			auto r = two_power(64 * n) % m;
			one = r.binary();
			square = (r * r % m).binary();
			one.resize(n), square.resize(n);
		}
		static void product(Binary &out, std::span<const Limb> a, std::span<const Limb> b) {
			std::fill(out.begin(), out.end(), 0);
			for (std::size_t i = 0; i < a.size() && i < out.size(); ++i) {
				const auto count = std::min(b.size(), out.size() - i);
				Wide carry = 0;
				for (std::size_t j = 0; j < count; ++j) {
					carry = Wide(a[i]) * b[j] + out[i + j] + Limb(carry);
					out[i + j] = Limb(carry);
					carry >>= 64;
				}
				if (i + count < out.size()) out[i + count] = Limb(carry);
			}
		}
		static void subtract(Binary &a, const Binary &b) {
			Limb borrow = 0;
			for (std::size_t i = 0; i < b.size(); ++i) {
				Wide x = Wide(a[i]) - b[i] - borrow;
				a[i] = Limb(x);
				borrow = Limb(x >> 127);
			}
			if (a.size() > b.size()) a[b.size()] -= borrow;
		}
		bool at_least_modulus(const Binary &x) const {
			return !std::lexicographical_compare(x.rbegin(), x.rend(), modulus.rbegin(), modulus.rend());
		}
		void barrett(Binary &a, const Binary &b) {
			const auto n = modulus.size();
			product(work, a, b);
			product(quotient, std::span(work).subspan(n - 1, n + 1), reciprocal);
			product(correction, std::span(quotient).subspan(n + 1), modulus);
			a.assign(work.begin(), work.begin() + n + 1);
			subtract(a, correction);
			while (a.back()) subtract(a, modulus);
			a.pop_back();
			while (at_least_modulus(a)) subtract(a, modulus);
		}
		void multiply(Binary &a, const Binary &b) {
			if (!inverse) return barrett(a, b);
			const auto n = modulus.size();
			std::fill(work.begin(), work.end(), 0);
			for (std::size_t i = 0; i < n; ++i) {
				auto add = [&](Limb x, const Binary &v) {
					Wide carry = 0;
					for (std::size_t j = 0; j < n; ++j) {
						carry = Wide(x) * v[j] + work[i + j] + Limb(carry);
						work[i + j] = Limb(carry);
						carry >>= 64;
					}
					carry += work[i + n];
					work[i + n] = Limb(carry);
					work[i + n + 1] += Limb(carry >> 64);
				};
				add(a[i], b);
				add(work[i] * inverse, modulus);
			}
			std::copy_n(work.data() + n, n, a.data());
			if (work.back() || at_least_modulus(a)) subtract(a, modulus);
		}
		Binary raise(Binary a, const Binary &exponent) {
			a.resize(modulus.size());
			if (inverse) multiply(a, square);
			Binary result = a;
			for (auto i = exponent.rbegin(); i != exponent.rend(); ++i) {
				int bits = i == exponent.rbegin() ? std::bit_width(*i) - 1 : 64;
				while (bits--) {
					multiply(result, result);
					if (*i >> bits & 1) multiply(result, a);
				}
			}
			return result;
		}
	};
public:
	BigInt() = default;
	BigInt(const BigInt &) = default;
	BigInt &operator=(const BigInt &) = default;
	BigInt(BigInt &&other) noexcept : compact_(std::exchange(other.compact_, 0)), digits_(std::move(other.digits_)), sign_(std::exchange(other.sign_, 0)) { other.digits_.clear(); }
	BigInt &operator=(BigInt &&other) noexcept {
		if (this != &other) {
			digits_ = std::move(other.digits_);
			compact_ = std::exchange(other.compact_, 0);
			sign_ = std::exchange(other.sign_, 0);
			other.digits_.clear();
		}
		return *this;
	}
	template <class T> requires (std::numeric_limits<T>::is_integer && sizeof(T) <= 16)
	BigInt(T value) {
		using U = std::conditional_t<(sizeof(T) <= 8), std::uint64_t, __uint128_t>;
		U magnitude = U(value);
		if constexpr (std::numeric_limits<T>::is_signed)
			if (value < 0) magnitude = U(0) - magnitude, sign_ = -1;
		assign(magnitude, sign_ ? sign_ : 1);
	}
	explicit BigInt(std::string_view text) {
		if (text.empty()) throw std::invalid_argument("BigInt decimal string");
		std::size_t first = text.front() == '+' || text.front() == '-';
		if (first == text.size()) throw std::invalid_argument("BigInt decimal string");
		bool negative = text.front() == '-';
		while (first < text.size() && text[first] == '0') ++first;
		if (first == text.size()) return;
		const auto length = text.size() - first;
		const auto leading = (length - 1) % 9 + 1;
#if defined(__AVX2__)
		if (length <= 18) {
			compact_ = parse_short(text.data() + first, length);
			sign_ = negative ? -1 : 1;
			return;
		}
#endif
		if (length <= 36) {
			compact_ = parse_word(text.data() + first, leading);
			for (std::size_t i = first + leading; i < text.size(); i += 9)
				compact_ = compact_ * base + parse_word(text.data() + i, 9);
		} else {
			const auto count = (length - 1) / 9;
			digits_.resize(count + 1);
#if defined(__AVX2__)
			parse_blocks(digits_.data(), text.data() + first + leading, count);
#else
			for (std::size_t i = 0; i < count; ++i)
				digits_[i] = parse_word(text.data() + text.size() - 9 * (i + 1), 9);
#endif
			digits_.back() = parse_word(text.data() + first, leading);
		}
		sign_ = negative ? -1 : 1;
	}
	[[nodiscard]] int sign() const { return sign_; }
	[[nodiscard]] explicit operator bool() const { return sign_ != 0; }
	[[nodiscard]] std::size_t decimal_capacity() const {
		return compact() ? 37 : 1 + 9 * digits_.size();
	}
	[[nodiscard]] char *to_chars(char *output) const {
		char *end = output;
		if (!sign_) { *end++ = '0'; return end; }
		*end = '-';
		end += sign_ < 0;
		if (compact()) {
			if (compact_ < base) end = std::to_chars(end, output + 37, Word(compact_)).ptr;
			else if (compact_ < double_base) {
				const auto value = std::uint64_t(compact_);
				end = format_high(end, Word(value / base));
				format_word(end, Word(value % base));
				end += 9;
			} else {
				const std::uint64_t higher = compact_ / double_base, lower = compact_ % double_base;
				if (higher < base) end = format_high(end, Word(higher));
				else {
					end = format_high(end, Word(higher / base));
					format_word(end, Word(higher % base));
					end += 9;
				}
				format_word(end, Word(lower / base));
				format_word(end + 9, Word(lower % base));
				end += 18;
			}
			return end;
		}
		end = format_high(end, digits_.back());
		for (std::size_t i = digits_.size() - 1; i; --i) {
			format_word(end, digits_[i - 1]);
			end += 9;
		}
		return end;
	}
	[[nodiscard]] std::string to_string() const {
		if (compact()) {
			char output[37];
			return std::string(output, to_chars(output));
		}
		std::string result(decimal_capacity(), '0');
		result.resize(to_chars(result.data()) - result.data());
		return result;
	}
	[[nodiscard]] BigInt operator+() const { return *this; }
	[[nodiscard]] BigInt operator-() const {
		BigInt result(*this);
		result.sign_ = -result.sign_;
		return result;
	}
	BigInt &operator+=(const BigInt &other) { return add(other, 1); }
	BigInt &operator-=(const BigInt &other) { return add(other, -1); }
	BigInt &operator*=(const BigInt &other) { return *this = *this * other; }
	BigInt &operator/=(const BigInt &other) { return *this = divmod(*this, other).first; }
	BigInt &operator%=(const BigInt &other) { return *this = *this % other; }
	BigInt &operator++() { return step(1); }
	BigInt &operator--() { return step(-1); }
	BigInt operator++(int) { BigInt old(*this); ++*this; return old; }
	BigInt operator--(int) { BigInt old(*this); --*this; return old; }
	[[nodiscard]] friend BigInt operator+(const BigInt &a, const BigInt &b) { return sum(a, b, 1); }
	[[nodiscard]] friend BigInt operator-(const BigInt &a, const BigInt &b) { return sum(a, b, -1); }
	[[nodiscard]] friend BigInt operator+(BigInt &&a, const BigInt &b) { BigInt result(std::move(a)); result += b; return result; }
	[[nodiscard]] friend BigInt operator-(BigInt &&a, const BigInt &b) { BigInt result(std::move(a)); result -= b; return result; }
	[[nodiscard]] friend BigInt operator*(const BigInt &a, const BigInt &b) {
		if (!a || !b) return {};
		if (a.compact() && b.compact()) {
			if ((a.compact_ | b.compact_) <= UINT64_MAX)
				return BigInt(Wide(std::uint64_t(a.compact_)) * std::uint64_t(b.compact_), a.sign_ * b.sign_);
			Wide product;
			if (!__builtin_mul_overflow(a.compact_, b.compact_, &product)) return BigInt(product, a.sign_ * b.sign_);
			return BigInt(multiply_compact(a.compact_, b.compact_), a.sign_ * b.sign_);
		}
		if (a.compact() && !b.compact() && a.compact_ < base) return BigInt(bigint_detail::multiply_word(b.digits_, Word(a.compact_)), a.sign_ * b.sign_);
		if (b.compact() && !a.compact() && b.compact_ < base) return BigInt(bigint_detail::multiply_word(a.digits_, Word(b.compact_)), a.sign_ * b.sign_);
		if (a.compact() || b.compact()) {
			std::array<Word, 5> a_buffer, b_buffer;
			std::span<const Word> x = a.compact() ? unpack(a.compact_, a_buffer) : std::span<const Word>(a.digits_);
			std::span<const Word> y = &a == &b ? x : b.compact() ? unpack(b.compact_, b_buffer) : std::span<const Word>(b.digits_);
			return BigInt(bigint_detail::multiply_schoolbook<std::uint64_t>(x, y), a.sign_ * b.sign_);
		}
		return BigInt(bigint_detail::multiply(a.digits_, b.digits_), a.sign_ * b.sign_);
	}
	[[nodiscard]] friend BigInt operator/(const BigInt &a, const BigInt &b) { return divmod(a, b).first; }
	[[nodiscard]] friend BigInt operator%(const BigInt &a, const BigInt &b) {
		if (!a.compact() && b.compact() && b.compact_ && b.compact_ < base) {
			return BigInt(bigint_detail::remainder_word(a.digits_, Word(b.compact_)), a.sign_);
		}
		return divmod(a, b).second;
	}
	[[nodiscard]] friend std::pair<BigInt, BigInt> divmod(const BigInt &a, const BigInt &b) {
		if (!b) throw std::domain_error("BigInt division by zero");
		if (a.compact()) {
			if (!b.compact()) return {BigInt(), a};
			if (a.compact_ <= UINT64_MAX) {
				auto x = std::uint64_t(a.compact_), y = std::uint64_t(b.compact_);
				if (b.compact_ > UINT64_MAX) return {BigInt(), a};
				return {BigInt(Wide(x / y), a.sign_ * b.sign_), BigInt(Wide(x % y), a.sign_)};
			}
			return {BigInt(a.compact_ / b.compact_, a.sign_ * b.sign_), BigInt(a.compact_ % b.compact_, a.sign_)};
		}
		if (b.compact() && b.compact_ < base) {
			auto quotient = a.digits_;
			auto rem = bigint_detail::divide_word(quotient, Word(b.compact_));
			return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(rem, a.sign_)};
		}
		return divide_large(a, b);
	}
	[[nodiscard]] friend BigInt sqrt(const BigInt &a) {
		if (a.sign_ < 0) throw std::domain_error("BigInt square root of negative number");
		if (a.compact()) return BigInt(bigint_detail::sqrt_compact(a.compact_), 1);
		return BigInt(bigint_detail::sqrt_words(a.digits_), 1);
	}
	[[nodiscard]] friend BigInt abs(BigInt value) { if (value.sign_ < 0) value.sign_ = 1; return value; }
	[[nodiscard]] friend BigInt gcd(BigInt a, BigInt b) {
		if (a.sign_ < 0) a.sign_ = 1;
		if (b.sign_ < 0) b.sign_ = 1;
		if (a < b) std::swap(a, b);
		while (b && !a.compact()) {
			if (lehmer(a, b)) continue;
			a %= b;
			std::swap(a, b);
		}
		if (!b) return a;
		Wide x = a.compact_, y = b.compact_;
		while (y) { Wide t = x % y; x = y; y = t; }
		return BigInt(x, 1);
	}
	[[nodiscard]] friend BigInt lcm(const BigInt &a, const BigInt &b) {
		if (!a || !b) return {};
		return abs((a / gcd(a, b)) * b);
	}
	[[nodiscard]] friend BigInt kth_root(const BigInt &a, std::uint64_t k) {
		if (!k || a.sign_ < 0) throw std::domain_error("BigInt root");
		if (k == 1 || !a) return a;
		if (k == 2) return sqrt(a);
		if (a.compact() && a.compact_ <= UINT64_MAX) return ::kth_root(Limb(a.compact_), k);
		Magnitude buffer;
		const auto &v = a.magnitude(buffer);
		if (k >= 30 * v.size()) return 1;
		const std::size_t n = v.size() - 1;
		const long double top = v[n] + static_cast<long double>(v[n - 1]) / base;
		const auto shift = n / k;
		const long double fraction = (std::log(top) + (n % k) * std::log(static_cast<long double>(base))) / k;
		const Wide leading = Wide(std::exp(fraction) * (shift ? base : 1)) + 1;
		BigInt root(leading, 1);
		if (shift > 1) {
			Magnitude scale(shift);
			scale.back() = 1;
			root *= BigInt(std::move(scale), 1);
		}
		for (bool first = true;; first = false) {
			auto q = a / power(root, k - 1);
			if (q >= root) {
				if (!first || power(root + 1, k) > a) return root;
				root += (q - root) / k;
			} else {
				root -= (root - q + (k - 1)) / k;
			}
		}
	}
	[[nodiscard]] friend BigInt operator<<(const BigInt &a, std::uint64_t k) {
		if (!a || !k) return a;
		if (k >= Limb(60) * (Limb(1) << 24)) throw std::length_error("BigInt shift length");
		if (k < 30 && !a.compact()) return BigInt(bigint_detail::multiply_word(a.digits_, Word(1) << k), a.sign_);
		return a * two_power(k);
	}
	[[nodiscard]] friend BigInt operator>>(const BigInt &a, std::uint64_t k) {
		if (!a || !k) return a;
		if (k >= (a.compact() ? 128 : 30 * a.digits_.size())) return a.sign_ < 0 ? -1 : 0;
		if (a.compact()) return BigInt(a.sign_ < 0 ? ((a.compact_ - 1) >> k) + 1 : a.compact_ >> k, a.sign_);
		auto [q, r] = divmod(a, two_power(k));
		if (r.sign_ < 0) --q;
		return q;
	}
	[[nodiscard]] friend BigInt operator&(const BigInt &a, const BigInt &b) { return bitwise(a, b, std::bit_and<>{}); }
	[[nodiscard]] friend BigInt operator|(const BigInt &a, const BigInt &b) { return bitwise(a, b, std::bit_or<>{}); }
	[[nodiscard]] friend BigInt operator^(const BigInt &a, const BigInt &b) { return bitwise(a, b, std::bit_xor<>{}); }
	BigInt &operator<<=(std::uint64_t k) { return *this = *this << k; }
	BigInt &operator>>=(std::uint64_t k) { return *this = *this >> k; }
	BigInt &operator&=(const BigInt &b) { return *this = *this & b; }
	BigInt &operator|=(const BigInt &b) { return *this = *this | b; }
	BigInt &operator^=(const BigInt &b) { return *this = *this ^ b; }
	[[nodiscard]] friend BigInt pow_mod(BigInt a, const BigInt &e, const BigInt &m) {
		if (m.sign_ <= 0 || e.sign_ < 0) throw std::domain_error("BigInt modular power");
		if (m == 1) return 0;
		if (!e) return 1;
		a %= m;
		if (a.sign_ < 0) a += m;
		if (!a || a == 1 || e == 1) return a;
		auto exponent = e.binary();
		if (m.compact() && m.compact_ <= UINT64_MAX) {
			Limb r = 1, p = Limb(m.compact_), x = Limb(a.compact_);
			for (auto i = exponent.rbegin(); i != exponent.rend(); ++i)
				for (int j = i == exponent.rbegin() ? std::bit_width(*i) : 64; j--;) {
					r = Wide(r) * r % p;
					if (*i >> j & 1) r = Wide(r) * x % p;
				}
			return r;
		}
		if ((e.compact() && e.compact_ < 8) || (m.digits_.size() >= 96 && (!(m.digits_.front() & 1) || m.digits_.size() >= 192))) {
			BigInt result = a;
			for (auto i = exponent.rbegin(); i != exponent.rend(); ++i) {
				int bits = i == exponent.rbegin() ? std::bit_width(*i) - 1 : 64;
				while (bits--) {
					result = result * result % m;
					if (*i >> bits & 1) result = result * a % m;
				}
			}
			return result;
		}
		ModularPower ring(m);
		auto result = ring.raise(a.binary(), exponent);
		if (ring.inverse) {
			Binary unit(result.size());
			unit[0] = 1;
			ring.multiply(result, unit);
		}
		return from_binary(result);
	}
	[[nodiscard]] friend bool is_prime(const BigInt &a, int rounds = 32) {
		if (rounds <= 0) throw std::invalid_argument("BigInt primality rounds");
		if (a.sign_ <= 0) return false;
		if (a.compact() && a.compact_ <= UINT64_MAX)
			return is_prime_detail::check(Limb(a.compact_), [](const auto &m) { return is_prime_detail::prime(m); });
		for (auto p : is_prime_detail::small_primes) if (!(a % p)) return false;
		ModularPower ring(a);
		const auto minus_one = a - 1;
		const auto words = minus_one.binary();
		std::size_t s = 0;
		while (!words[s / 64]) s += 64;
		s += std::countr_zero(words[s / 64]);
		const auto exponent = (minus_one >> s).binary();
		auto negative = (a - from_binary(ring.one)).binary();
		negative.resize(ring.one.size());
		std::random_device random;
		std::uniform_int_distribution<Limb> sample;
		const auto mask = UINT64_MAX >> std::countl_zero(words.back());
		Binary base(words.size());
		auto upper = (a - 2).binary();
		upper.resize(words.size());
		for (int i = 0; i < rounds; ++i) {
			do {
				for (auto &x : base) x = sample(random);
				base.back() &= mask;
			} while (std::lexicographical_compare(upper.rbegin(), upper.rend(), base.rbegin(), base.rend()) ||
				(base[0] < 2 && std::all_of(base.begin() + 1, base.end(), [](Limb x) { return !x; })));
			auto x = ring.raise(base, exponent);
			if (x == ring.one || x == negative) continue;
			for (std::size_t j = 1; j < s; ++j) {
				ring.multiply(x, x);
				if (x == negative || x == ring.one) break;
			}
			if (x != negative) return false;
		}
		return true;
	}
	[[nodiscard]] friend bool operator==(const BigInt &a, const BigInt &b) { return a.sign_ == b.sign_ && a.compact_ == b.compact_ && a.digits_ == b.digits_; }
	[[nodiscard]] friend std::strong_ordering operator<=>(const BigInt &a, const BigInt &b) {
		if (a.sign_ != b.sign_) return a.sign_ <=> b.sign_;
		return (a.sign_ * a.compare_magnitude(b)) <=> 0;
	}
	friend std::ostream &operator<<(std::ostream &out, const BigInt &value) { return out << value.to_string(); }
	friend std::istream &operator>>(std::istream &in, BigInt &value) {
		std::string text;
		if (!(in >> text)) return in;
		try { value = BigInt(text); }
		catch (const std::invalid_argument &) { in.setstate(std::ios::failbit); }
		return in;
	}
};

#endif
