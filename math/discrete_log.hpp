#ifndef DISCRETE_LOG_HPP
#define DISCRETE_LOG_HPP

#include "../components/barrett32.hpp"
#include "../components/compiler_features.hpp"
#include "../components/splitmix64.hpp"
#include "factorize.hpp"
#include <bit>
#include <cmath>
#include <numeric>
#include <optional>
#include <vector>
#if CP_GNU_X86
#include <immintrin.h>
#endif

namespace discrete_log_detail {
inline std::uint32_t inverse(std::uint32_t x, std::uint32_t mod) {
	std::int64_t u = 0, v = 1, r = mod, s = x;
	while (s) {
		std::int64_t q = r / s, t = r - q * s;
		r = s, s = t, t = u - q * v, u = v, v = t;
	}
	return std::uint32_t(u < 0 ? u + mod : u);
}

#if CP_GNU_X86
[[gnu::target("avx2")]]
inline std::uint32_t rho(std::uint32_t a, std::uint32_t b, const Barrett32 &m, std::uint32_t order) {
	using U = std::uint32_t;
	using V = __m256i;
	constexpr int groups = 3, lanes = groups * 8;
	struct Hit { U value, exponent, round; };
	Hit table[512]{};
	SplitMix64 rng((std::uint64_t(a) << 32) | b);
	alignas(32) U jump[8], factor[8], quotient[8], values[lanes], powers[lanes];
	for (int i = 0; i < 8; ++i) {
		jump[i] = rng() % order;
		factor[i] = m.mul(b, m.pow(a, jump[i]));
		quotient[i] = (std::uint64_t(factor[i]) << 32) / m.mod;
	}
	for (int i = 0; i < lanes; ++i) {
		values[i] = i ? m.mul(values[i - 1], a) : 1;
		powers[i] = i;
	}
	const U root = std::sqrt(double(order));
	const U interval = std::bit_floor(root / 64);
	const auto mask = _mm256_set1_epi32((interval - 1) * 8);
	const auto p = _mm256_set1_epi32(m.mod), q = _mm256_set1_epi32(order);
	const auto step = _mm256_load_si256(reinterpret_cast<const V *>(jump));
	const auto multipliers = _mm256_load_si256(reinterpret_cast<const V *>(factor));
	const auto quotients = _mm256_load_si256(reinterpret_cast<const V *>(quotient));
	V state[groups], exponent[groups];
	for (int i = 0; i < groups; ++i) {
		state[i] = _mm256_load_si256(reinterpret_cast<const V *>(values + 8 * i));
		exponent[i] = _mm256_load_si256(reinterpret_cast<const V *>(powers + 8 * i));
	}
	const U limit = 5 * root / lanes + 5 * interval;
	for (U t = 1; t <= limit; ++t) {
		U hits = 0;
#pragma GCC unroll 3
		for (int i = 0; i < groups; ++i) {
			auto x = state[i];
			auto r = _mm256_permutevar8x32_epi32(multipliers, x);
			auto s = _mm256_permutevar8x32_epi32(quotients, x);
			auto e = _mm256_add_epi32(exponent[i], _mm256_permutevar8x32_epi32(step, x));
			exponent[i] = _mm256_min_epu32(e, _mm256_sub_epi32(e, q));
			auto even = _mm256_mul_epu32(x, s);
			auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(s, 32));
			auto approx = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
			auto v = _mm256_sub_epi32(_mm256_mullo_epi32(x, r), _mm256_mullo_epi32(approx, p));
			state[i] = _mm256_min_epu32(v, _mm256_sub_epi32(v, p));
			auto hit = _mm256_cmpeq_epi32(_mm256_and_si256(state[i], mask), _mm256_setzero_si256());
			hits |= U(_mm256_movemask_ps(_mm256_castsi256_ps(hit))) << (8 * i);
		}
		if (!hits) continue;
		for (int i = 0; i < groups; ++i) {
			_mm256_store_si256(reinterpret_cast<V *>(values + 8 * i), state[i]);
			_mm256_store_si256(reinterpret_cast<V *>(powers + 8 * i), exponent[i]);
		}
		do {
			int i = std::countr_zero(hits);
			hits &= hits - 1;
			auto &h = table[(values[i] * 0x9e3779b9u) >> 23];
			if (h.value == values[i] && h.round != t) {
				U d = std::uint64_t(h.exponent + order - powers[i]) * inverse(t - h.round, order) % order;
				return m.pow(a, d) == b ? d : 0;
			}
			h = {values[i], powers[i], t};
		} while (hits);
	}
	return 0;
}
#endif

struct BabySteps {
	std::vector<std::uint64_t> table;
	std::uint32_t step = 0, mask = 0, filled = 0, next = 1, stride = 0;
	int shift = 0;
	int digits;
	explicit BabySteps(int digits) : digits(digits) {}
	std::uint32_t hash(std::uint32_t x) const { return std::uint32_t((x * 11995408973635179863ULL) >> shift); }
	std::uint64_t lookup(std::uint32_t x) const {
		auto slot = hash(x);
		while (table[slot] && std::uint32_t(table[slot] >> 32) != x) slot = (slot + 1) & mask;
		return table[slot];
	}
};

inline std::optional<std::uint32_t> search(std::uint32_t a, std::uint32_t b, const Barrett32 &m, std::uint32_t order, BabySteps &steps) {
	std::uint32_t value = 1;
	for (std::uint32_t j = 0; j < 32; ++j, value = m.mul(value, a)) {
		if (value == b) return j;
		if (j && value == 1) return std::nullopt;
	}
#if CP_GNU_X86
	if (order >= (1u << 18) && m.mod < (1u << 31) && __builtin_cpu_supports("avx2")) {
		if (auto d = rho(a, b, m, order)) return d;
	}
#endif
	if (steps.table.empty()) {
		const std::uint64_t work = std::uint64_t(order) * steps.digits;
		steps.step = std::sqrt(double(work));
		steps.step = std::min(order, steps.step + (std::uint64_t(steps.step) * steps.step < work));
		std::uint32_t capacity = std::bit_ceil(2 * steps.step);
		steps.mask = capacity - 1;
		steps.shift = 64 - std::countr_zero(capacity);
		steps.table.resize(capacity);
	} else if (auto entry = steps.lookup(b)) return std::uint32_t(entry);
	for (; steps.filled < steps.step; ++steps.filled, steps.next = m.mul(steps.next, a)) {
		if (steps.next == b) return steps.filled;
		if (steps.filled && steps.next == 1) return std::nullopt;
		auto slot = steps.hash(steps.next);
		while (steps.table[slot]) slot = (slot + 1) & steps.mask;
		steps.table[slot] = (std::uint64_t(steps.next) << 32) | steps.filled;
	}
	if (!steps.stride) steps.stride = inverse(steps.next, m.mod);
	std::uint32_t target = b;
	for (std::uint64_t i = steps.step; i < order; i += steps.step) {
		target = m.mul(target, steps.stride);
		if (auto entry = steps.lookup(target)) {
			std::uint64_t answer = i + std::uint32_t(entry);
			if (answer < order) return std::uint32_t(answer);
			break;
		}
	}
	return std::nullopt;
}
}

inline std::optional<std::uint32_t> discrete_log(std::uint64_t a, std::uint64_t b, std::uint32_t mod) {
	assert(mod > 0);
	a %= mod, b %= mod;
	std::uint32_t offset = 0, start = 1 % mod;
	for (;;) {
		if (b == start) return offset;
		std::uint32_t g = std::gcd(std::uint32_t(a), mod);
		if (g == 1) break;
		if (b % g) return std::nullopt;
		b /= g, mod /= g, ++offset;
		start = std::uint64_t(start) * (a / g) % mod;
	}
	if (std::gcd(std::uint32_t(b), mod) != 1) return std::nullopt;
	Barrett32 m(mod);
	a %= mod;
	b = m.mul(b, discrete_log_detail::inverse(start, mod));
	std::uint32_t value = 1;
	for (std::uint32_t j = 0; j < 32; ++j, value = m.mul(value, a)) {
		if (value == b) return offset + j;
		if (j && value == 1) return std::nullopt;
	}
	std::uint32_t order = mod;
	for (auto [p, e] : factorize_count(mod)) order -= order / p;
	auto factors = factorize_count(order);
	for (auto &[p, e] : factors) while (e && m.pow(a, order / p) == 1) order /= p, --e;
	if (m.pow(b, order) != 1) return std::nullopt;
	std::uint64_t answer = 0, period = 1;
	std::uint32_t inverse_a = 0;
	for (auto [p, e] : factors) if (e) {
		discrete_log_detail::BabySteps steps(e);
		std::uint32_t base = m.pow(a, order / p), target = b, residue = 0, power = 1, exponent = order;
		for (int i = 0; i < e; ++i) {
			exponent /= p;
			auto digit = discrete_log_detail::search(base, m.pow(target, exponent), m, p, steps);
			if (!digit) return std::nullopt;
			std::uint32_t term = *digit * power;
			residue += term, power *= p;
			if (i + 1 < e) {
				if (!inverse_a) inverse_a = m.pow(a, order - 1);
				target = m.mul(target, m.pow(inverse_a, term));
			}
		}
		std::uint32_t delta = (std::uint64_t(residue) + power - answer % power) % power;
		delta = std::uint64_t(delta) * discrete_log_detail::inverse(period % power, power) % power;
		answer += period * delta, period *= power;
	}
	return std::uint32_t(answer + offset);
}

#endif
