#ifndef CP_IS_PRIME_BATCH_HPP
#define CP_IS_PRIME_BATCH_HPP

#include "is_prime.hpp"
#include "../components/is_prime_batch_bases.hpp"
#include <span>
#include <vector>

namespace is_prime_batch_detail {
using U = std::uint64_t;
using W = __uint128_t;
inline constexpr int lanes = 4;
inline constexpr int block = 256;
static_assert(block % lanes == 0);

struct Candidate {
	using U = std::uint64_t;
	U mod, inverse, one, r2, d;
	int s, index;

	void init(U n, int i) {
		index = i;
		mod = n;
		inverse = (3 * n) ^ 2;
		for (int j = 0; j < 4; ++j) inverse *= 2 - n * inverse;
		one = -n % n;
		r2 = W(one) * one % n;
		s = std::countr_zero(n - 1);
		d = (n - 1) >> s;
	}
	[[gnu::always_inline]] U mul(U a, U b) const {
		W x = W(a) * b;
		return U(x >> 64) + mod - U((W(U(x) * inverse) * mod) >> 64);
	}
	bool passes(U x) const {
		return is_prime_detail::witness(*this, x, s, [&](U a, U b) { return mul(a, b); });
	}
};

inline int filter(const U *values, const int *positions, int size, Candidate *survivors) {
	int count = 0;
	for (int start = 0; start < size; start += lanes) {
		Candidate a[lanes];
		U x[lanes];
#pragma GCC unroll 4
		for (int i = 0; i < lanes; ++i) {
			int j = positions[start + i];
			a[i].init(values[j], j);
			x[i] = a[i].mul(U(1) << (a[i].d >> 53), a[i].r2);
		}
		for (int bit = 52; bit >= 0; --bit) {
#pragma GCC unroll 4
			for (int i = 0; i < lanes; ++i) x[i] = a[i].mul(x[i], x[i] << ((a[i].d >> bit) & 1));
		}
		for (int i = 0; i < lanes; ++i)
			if (a[i].passes(x[i])) survivors[count++] = a[i];
	}
	return count;
}

inline void finish(const Candidate *survivors, int size, std::uint8_t *result) {
	for (int start = 0; start < size; start += lanes) {
		const auto *a = survivors + start;
		U x[lanes], powers[lanes][8];
#pragma GCC unroll 4
		for (int i = 0; i < lanes; ++i) {
			auto *p = powers[i];
			p[0] = a[i].one;
			p[1] = a[i].mul(second_base(a[i].mod), a[i].r2);
#pragma GCC unroll 6
			for (int j = 2; j < 8; ++j) p[j] = a[i].mul(p[j / 2], p[(j + 1) / 2]);
			x[i] = p[a[i].d >> 57];
		}
		for (int bit = 54; bit >= 0; bit -= 3) {
#pragma GCC unroll 3
			for (int j = 0; j < 3; ++j) {
#pragma GCC unroll 4
				for (int i = 0; i < lanes; ++i) x[i] = a[i].mul(x[i], x[i]);
			}
#pragma GCC unroll 4
			for (int i = 0; i < lanes; ++i) x[i] = a[i].mul(x[i], powers[i][(a[i].d >> bit) & 7]);
		}
		for (int i = 0; i < lanes; ++i) result[a[i].index] = a[i].passes(x[i]);
	}
}

inline void solve(const U *values, int size, std::uint8_t *result) {
	int positions[block], count = 0;
	for (int i = 0; i < size; ++i) {
		U n = values[i];
		if (n < (U(1) << 32) || n >= (U(1) << 60)) {
			result[i] = is_prime(n);
			continue;
		}
		if (!(n & 1) || n % 3 == 0 || n % 5 == 0 || n % 7 == 0 || n % 11 == 0 || n % 13 == 0 || n % 17 == 0) continue;
		positions[count++] = i;
	}
	for (int i = count; i % lanes; ++i) positions[i] = positions[0];
	Candidate survivors[block];
	int used = filter(values, positions, count, survivors);
	for (int i = used; i % lanes; ++i) survivors[i] = survivors[0];
	finish(survivors, used, result);
}
}

inline std::vector<std::uint8_t> is_prime_batch(std::span<const std::uint64_t> values) {
	std::vector<std::uint8_t> result(values.size());
	auto out = result.data();
	while (!values.empty()) {
		auto size = std::min<std::size_t>(values.size(), is_prime_batch_detail::block);
		is_prime_batch_detail::solve(values.data(), int(size), out);
		values = values.subspan(size);
		out += size;
	}
	return result;
}

#endif
