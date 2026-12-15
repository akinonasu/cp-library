#ifndef PRIME_COUNT_HPP
#define PRIME_COUNT_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

namespace prime_count_detail {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using I64 = std::int64_t;

inline constexpr U32 residues[] = {1, 7, 11, 13, 17, 19, 23, 29};
inline constexpr auto masks = [] {
	std::array<U64, 240> a{};
	for (U32 i = 0; i < 64; ++i) a[i / 8 * 30 + residues[i % 8]] = U64(1) << i;
	for (U32 i = 1; i < 240; ++i) a[i] |= a[i - 1];
	return a;
}();
inline constexpr auto pattern = [] {
	std::array<unsigned char, 7 * 11 * 13> a{};
	for (U32 i = 0; i < a.size(); ++i)
		for (U32 j = 0; j < 8; ++j) {
			const U32 v = i * 30 + residues[j];
			if (v % 7 && v % 11 && v % 13) a[i] |= 1u << j;
		}
	return a;
}();

struct Sieve {
	U32 length;
	std::unique_ptr<U64[]> bits;
	std::unique_ptr<U32[]> ranks;

	explicit Sieve(U32 n) : length(n / 240 + 1), bits(new U64[length]), ranks(new U32[length]) {
		auto *bytes = reinterpret_cast<unsigned char *>(bits.get());
		constexpr U32 period = pattern.size();
		for (U32 i = 0; i < length * 8; i += period)
			std::memcpy(bytes + i, pattern.data(), std::min(period, length * 8 - i));
	}

	void build(U32 n) {
		U32 sum = 0, i = 0;
		for (; i + 3 <= n / 240; i += 4) {
			const U32 a = std::popcount(bits[i]), b = std::popcount(bits[i + 1]);
			const U32 c = std::popcount(bits[i + 2]), d = std::popcount(bits[i + 3]);
			ranks[i] = sum;
			ranks[i + 1] = sum + a;
			ranks[i + 2] = sum + (a + b);
			ranks[i + 3] = sum + (a + b) + c;
			sum += (a + b) + (c + d);
		}
		for (; i <= n / 240; ++i) {
			ranks[i] = sum;
			sum += std::popcount(bits[i]);
		}
	}

	U32 count(U32 x) const {
		return ranks[x / 240] + std::popcount(bits[x / 240] & masks[x % 240]);
	}

	void remove(U32 p) {
		auto *bytes = reinterpret_cast<unsigned char *>(bits.get());
		U32 offset[8];
		for (U32 r : residues) {
			const U32 v = p * (p - p % 30 + r + 30 * (r < p % 30));
			offset[std::popcount(masks[v % 30]) - 1] = v / 30;
		}
		U32 i = 0;
		for (; i + p * p / 30 + p < length * 8; i += p) {
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 8
#endif
			for (U32 j = 0; j < 8; ++j) bytes[i + offset[j]] &= ~(1u << j);
		}
		for (U32 j = 0; j < 8; ++j)
			for (U32 k = i + offset[j]; k < length * 8; k += p) bytes[k] &= ~(1u << j);
	}
};

inline U32 isqrt(U64 n) {
	const U32 x = std::sqrt(double(n));
	return x - (U64(x) * x > n) + (U64(x + 1) * (x + 1) <= n);
}

inline U32 icbrt(U64 n) {
	U32 root = 0;
	for (U32 bit = 1u << 14; bit; bit >>= 1) {
		const U64 x = root + bit;
		if (x * x * x <= n) root += bit;
	}
	return root;
}

inline I64 pairs(I64 n) { return n * (n - 1) / 2; }

inline U64 count_leaves(U64 n) {
	const U32 sq = isqrt(n), fourth = isqrt(sq), cube = icbrt(n);
	const U32 y = 5 * cube, z = n / y;
	std::vector<unsigned char> composite(y + 1);
	std::vector<U32> primes{0, 2};
	primes.reserve(y / 6);
	for (U32 p = 3; p <= y; p += 2) {
		if (composite[p]) continue;
		primes.push_back(p);
		if (p <= y / p)
			for (U32 j = p * p; j <= y; j += 2 * p) composite[j] = true;
	}
	const U32 a = primes.size() - 1;
	auto reciprocal = std::make_unique_for_overwrite<U64[]>(a + 1);
	for (U32 i = 1; i <= a; ++i) reciprocal[i] = UINT64_MAX / primes[i] + 1;
	auto divide = [&](U64 x, U32 j) -> U32 { return (__uint128_t(x) * reciprocal[j]) >> 64; };

	Sieve sieve(std::max(z, 30030u));
	sieve.build(30030);
	auto ordinary = [&](auto &&self, U64 x, U32 limit, U32 first) -> I64 {
		I64 sum = x / 30030 * 5760 + sieve.count(x % 30030);
		for (U32 j = first; j <= a && primes[j] <= limit; ++j)
			sum -= self(self, x / primes[j], limit / primes[j], j + 1);
		return sum;
	};
	I64 result = ordinary(ordinary, n, y, 7) + a - 1 - pairs(a);

	auto small = std::make_unique_for_overwrite<std::uint16_t[]>(y / 2 + 1);
	for (U32 j = 1; j < a; ++j)
		std::fill(small.get() + primes[j] / 2, small.get() + primes[j + 1] / 2, j);
	std::fill(small.get() + primes[a] / 2, small.get() + y / 2 + 1, a);
	auto small_pi = [&](U32 x) -> U32 { return small[(x - 1) / 2]; };

	U32 i = 7;
	for (; primes[i] <= fourth; ++i) {
		const U32 p = primes[i];
		const U64 m = n / p;
		sieve.build(std::min<U64>(z, m / p));
		const U32 first = std::max(i, small_pi(y / p)) + 1;
		const U32 last = p * p > y && m / y < y ? small_pi(m / y) : a;
		I64 sum = I64(a - last) * (2 - I64(i)) - I64(last + 1 - first) * (i - 7);
		for (U32 j = last + 1; j <= a; ++j) sum += small_pi(divide(m, j));
		for (U32 j = first; j <= last; ++j) sum += sieve.count(divide(m, j));

		auto products = [&](auto &&self, U32 start, U32 product, int sign) -> void {
			for (U32 j = start; j <= a && primes[j] <= y / product; ++j) {
				const U32 d = product * primes[j];
				if (d > y / p) sum += sign * (I64(sieve.count(m / d)) - (i - 7));
				if (primes[j] <= y / d) self(self, j + 1, d, -sign);
			}
		};
		for (U32 j = i + 1; primes[j] * primes[j] <= y; ++j)
			products(products, j + 1, primes[j], -1);
		result += sum;
		sieve.remove(p);
	}

	for (U32 j = i; primes[j] <= z / primes[j]; ++j) sieve.remove(primes[j]);
	sieve.build(z);
	auto pi = [&](U32 x) { return sieve.count(x) + 5; };
	result += pairs(a - i + 1);
	for (; primes[i] <= cube; ++i) {
		const U32 p = primes[i];
		const U64 m = n / p;
		const U32 t = small_pi(isqrt(m));
		const U32 split = std::max(i, small_pi(m / (y + 1)));
		result += std::min(a, pi(m / p)) - t;
		for (U32 j = i + 1; j <= split; ++j) result += pi(divide(m, j)) + a;
		for (U32 j = split + 1; j <= t; ++j) result += 2 * small_pi(divide(m, j));
		result -= I64(t - i) * (i - 1 + t);
	}

	result += pairs(pi(sq));
	for (U32 w = y / 240; w <= sq / 240; ++w) {
		U64 b = sieve.bits[w];
		if (w == y / 240) b &= ~masks[y % 240];
		if (w == sq / 240) b &= masks[sq % 240];
		for (; b; b &= b - 1) {
			const U32 k = std::countr_zero(b);
			const U32 p = w * 240 + k / 8 * 30 + residues[k % 8];
			result -= pi(n / p);
		}
	}
	return result;
}

template<bool FastDivide>
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((optimize("O3")))
#endif
std::uint64_t compute(std::uint64_t n) {
	if (n < 2) return 0;
	std::uint64_t root = std::sqrt(static_cast<long double>(n));
	while (__uint128_t(root) * root > n) --root;
	while (__uint128_t(root + 1) * (root + 1) <= n) ++root;
	constexpr auto phi = [] {
		std::array<unsigned, 30> values{};
		for (unsigned i = 1; i < 30; ++i) values[i] = values[i - 1] + bool(i % 2 && i % 3 && i % 5);
		return values;
	}();
	auto survivors = [&](std::uint64_t x) { return x / 30 * 8 + phi[x % 30]; };
	const bool wheel = root >= 25;
	std::size_t size = wheel ? survivors(root) : (root + 1) / 2;
	auto small = std::make_unique_for_overwrite<std::uint32_t[]>((root + 1) / 2);
	auto rough = std::make_unique_for_overwrite<std::uint32_t[]>(size);
	auto large = std::make_unique_for_overwrite<std::uint64_t[]>(size);
	auto quotient = std::make_unique_for_overwrite<std::uint64_t[]>(size);
	std::vector<std::uint8_t> removed(root + 1);
	if (wheel) {
		for (std::size_t i = 0; i < (root + 1) / 2; ++i) small[i] = survivors(2 * i + 1) + 1;
		small[0] = 0, small[1] = 1;
		std::size_t k = 0;
		for (std::uint64_t r = 1; r <= root; r += 2) {
			if (r % 3 == 0 || r % 5 == 0) { removed[r] = 1; continue; }
			rough[k] = r;
			if constexpr (FastDivide) quotient[k] = double(n) / r;
			else quotient[k] = n / r;
			large[k] = survivors(quotient[k]) + 1;
			++k;
		}
	} else {
		for (std::size_t i = 0; i < size; ++i) {
			small[i] = i;
			rough[i] = 2 * i + 1;
			if constexpr (FastDivide) quotient[i] = double(n) / rough[i];
			else quotient[i] = n / rough[i];
			large[i] = (quotient[i] - 1) / 2;
		}
	}
	std::uint32_t count = wheel ? 2 : 0;
	for (std::uint64_t p = wheel ? 7 : 3; p * p <= root; p += 2) {
		if (removed[p]) continue;
		removed[p] = 1;
		for (std::uint64_t i = p * p; i <= root; i += 2 * p) removed[i] = 1;
		const std::uint64_t reciprocal = UINT64_MAX / p + FastDivide;
		auto divide = [=](std::uint64_t x) {
			std::uint64_t q = (__uint128_t(x) * reciprocal) >> 64;
			if constexpr (FastDivide) return q;
			else return q + (x - q * p >= p);
		};
		std::size_t next = 0, k = 0;
		for (; k < size && std::uint64_t(rough[k]) * p <= root; ++k) {
			const std::uint32_t r = rough[k];
			if (removed[r]) continue;
			large[next] = large[k] - large[small[r * p / 2] - count] + count;
			quotient[next] = quotient[k];
			rough[next++] = r;
		}
		for (; k < size; ++k) {
			const std::uint32_t r = rough[k];
			if (removed[r]) continue;
			large[next] = large[k] - small[(divide(quotient[k]) - 1) / 2] + count;
			quotient[next] = quotient[k];
			rough[next++] = r;
		}
		size = next;
		std::size_t i = (root - 1) / 2;
		for (std::uint64_t j = (root / p - 1) | 1; j >= p; j -= 2) {
			const std::uint32_t delta = small[j / 2] - count;
			const std::size_t end = j * p / 2;
			for (; i >= end; --i) small[i] -= delta;
		}
		++count;
	}
	std::uint64_t result = 1 + large[0] + std::uint64_t(size) * (size - 1) / 2;
	result += (std::uint64_t(count) - 1) * (size - 1);
	for (std::size_t k = 1; k < size; ++k) result -= large[k];
	for (std::size_t k = 1; k < size; ++k) {
		const std::uint64_t p = rough[k], reciprocal = UINT64_MAX / p + FastDivide;
		auto divide = [=](std::uint64_t x) {
			std::uint64_t q = (__uint128_t(x) * reciprocal) >> 64;
			if constexpr (FastDivide) return q;
			else return q + (x - q * p >= p);
		};
		const std::size_t end = small[(divide(quotient[k]) - 1) / 2] - count;
		if (end <= k) break;
		for (std::size_t j = k + 1; j <= end; ++j)
			result += small[(divide(quotient[j]) - 1) / 2];
		result -= std::uint64_t(end - k) * (count + k - 1);
	}
	return result;
}
}

inline std::uint64_t prime_count(std::uint64_t n) {
	if constexpr (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53) {
		if (n <= (std::uint64_t(1) << 42)) {
			if constexpr (std::endian::native == std::endian::little)
				if (n >= (1u << 20)) return prime_count_detail::count_leaves(n);
			return prime_count_detail::compute<true>(n);
		}
	}
	return prime_count_detail::compute<false>(n);
}

#endif
