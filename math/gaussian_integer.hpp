#ifndef CP_LIBRARY_GAUSSIAN_INTEGER_HPP
#define CP_LIBRARY_GAUSSIAN_INTEGER_HPP

#include "../components/compiler_features.hpp"
#include "../components/assert.hpp"
#include <span>
#include <vector>
#if CP_GNU_X86
#include <immintrin.h>
#endif
#include <cstdint>
#include <utility>

struct GaussianInteger {
	using Int = std::int64_t;
	using Wide = __int128_t;

	Int x = 0, y = 0;

	constexpr bool operator==(const GaussianInteger &) const = default;
	constexpr GaussianInteger operator-() const { return {-x, -y}; }
	constexpr GaussianInteger conj() const { return {x, -y}; }
	constexpr Wide norm() const { return Wide(x) * x + Wide(y) * y; }
	constexpr GaussianInteger canonical() const {
		if (x > 0 && y >= 0) return *this;
		if (y > 0 && x <= 0) return {y, -x};
		if (x < 0 && y <= 0) return -*this;
		return {-y, x};
	}
	constexpr GaussianInteger operator+(GaussianInteger b) const { return {x + b.x, y + b.y}; }
	constexpr GaussianInteger operator-(GaussianInteger b) const { return {x - b.x, y - b.y}; }
	constexpr GaussianInteger operator*(GaussianInteger b) const {
		return {Int(Wide(x) * b.x - Wide(y) * b.y), Int(Wide(x) * b.y + Wide(y) * b.x)};
	}
	constexpr GaussianInteger operator/(GaussianInteger b) const {
		const Wide n = b.norm();
		assert(n != 0);
		auto nearest = [n](Wide a) {
			const Wide q = a / n, r = a % n, half = (n + 1) / 2;
			return Int(q + (r >= half) - (r <= -half));
		};
		return {nearest(Wide(x) * b.x + Wide(y) * b.y), nearest(Wide(y) * b.x - Wide(x) * b.y)};
	}
	constexpr GaussianInteger operator%(GaussianInteger b) const {
		const auto q = *this / b;
		return {Int(x - Wide(q.x) * b.x + Wide(q.y) * b.y), Int(y - Wide(q.x) * b.y - Wide(q.y) * b.x)};
	}
	constexpr GaussianInteger &operator+=(GaussianInteger b) { return *this = *this + b; }
	constexpr GaussianInteger &operator-=(GaussianInteger b) { return *this = *this - b; }
	constexpr GaussianInteger &operator*=(GaussianInteger b) { return *this = *this * b; }
	constexpr GaussianInteger &operator/=(GaussianInteger b) { return *this = *this / b; }
	constexpr GaussianInteger &operator%=(GaussianInteger b) { return *this = *this % b; }
};

constexpr GaussianInteger gaussian_gcd(GaussianInteger a, GaussianInteger b) {
	while (b.x || b.y) {
		a %= b;
		std::swap(a, b);
	}
	return a.canonical();
}

namespace gaussian_integer_detail {
using G = GaussianInteger;
using Query = std::pair<G, G>;

#if CP_GNU_X86
[[gnu::target("avx2")]] inline void batch(const Query *queries, G *out) {
	alignas(32) double x[8], y[8], u[8], v[8];
	for (int j = 0; j < 8; ++j) {
		const auto &[a, b] = queries[j];
		constexpr G::Int limit = G::Int(1) << 31;
		auto fits = [](G::Int t) { return -limit <= t && t <= limit; };
		if (!fits(a.x) || !fits(a.y) || !fits(b.x) || !fits(b.y)) {
			for (int k = 0; k < 8; ++k) out[k] = gaussian_gcd(queries[k].first, queries[k].second);
			return;
		}
		x[j] = double(a.x), y[j] = double(a.y), u[j] = double(b.x), v[j] = double(b.y);
	}
	__m256d ax[2], ay[2], bx[2], by[2];
	for (int i = 0; i < 2; ++i) {
		ax[i] = _mm256_load_pd(x + 4 * i), ay[i] = _mm256_load_pd(y + 4 * i);
		bx[i] = _mm256_load_pd(u + 4 * i), by[i] = _mm256_load_pd(v + 4 * i);
	}
	const auto one = _mm256_set1_pd(1);
	for (;;) {
		auto any = _mm256_setzero_pd();
#pragma GCC unroll 2
		for (int i = 0; i < 2; ++i) {
			const auto norm = _mm256_add_pd(_mm256_mul_pd(bx[i], bx[i]), _mm256_mul_pd(by[i], by[i]));
			const auto active = _mm256_cmp_pd(norm, _mm256_setzero_pd(), _CMP_GT_OQ);
			any = _mm256_or_pd(any, active);
			const auto inv = _mm256_div_pd(one, _mm256_max_pd(one, norm));
			const auto dot = _mm256_add_pd(_mm256_mul_pd(ax[i], bx[i]), _mm256_mul_pd(ay[i], by[i]));
			const auto cross = _mm256_sub_pd(_mm256_mul_pd(ay[i], bx[i]), _mm256_mul_pd(ax[i], by[i]));
			const auto q = _mm256_round_pd(_mm256_mul_pd(dot, inv), _MM_FROUND_NINT);
			const auto r = _mm256_round_pd(_mm256_mul_pd(cross, inv), _MM_FROUND_NINT);
			const auto rx = _mm256_sub_pd(ax[i], _mm256_sub_pd(_mm256_mul_pd(q, bx[i]), _mm256_mul_pd(r, by[i])));
			const auto ry = _mm256_sub_pd(ay[i], _mm256_add_pd(_mm256_mul_pd(q, by[i]), _mm256_mul_pd(r, bx[i])));
			ax[i] = _mm256_blendv_pd(ax[i], bx[i], active), ay[i] = _mm256_blendv_pd(ay[i], by[i], active);
			bx[i] = _mm256_and_pd(active, rx), by[i] = _mm256_and_pd(active, ry);
		}
		if (!_mm256_movemask_pd(any)) break;
	}
	for (int i = 0; i < 2; ++i) {
		_mm256_store_pd(x + 4 * i, ax[i]);
		_mm256_store_pd(y + 4 * i, ay[i]);
	}
	for (int j = 0; j < 8; ++j) out[j] = G{G::Int(x[j]), G::Int(y[j])}.canonical();
}
#endif
}

inline std::vector<GaussianInteger> gaussian_gcd(std::span<const std::pair<GaussianInteger, GaussianInteger>> queries) {
	std::vector<GaussianInteger> out(queries.size());
	std::size_t i = 0;
#if CP_GNU_X86
	if (__builtin_cpu_supports("avx2"))
		for (; i + 8 <= queries.size(); i += 8) gaussian_integer_detail::batch(queries.data() + i, out.data() + i);
#endif
	for (; i < queries.size(); ++i) out[i] = gaussian_gcd(queries[i].first, queries[i].second);
	return out;
}

#endif
