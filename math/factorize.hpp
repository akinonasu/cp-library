#ifndef FACTORIZE_HPP
#define FACTORIZE_HPP

#include "is_prime.hpp"
#include "../components/radix_sort.hpp"
#include "../components/splitmix64.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

namespace factorize_detail {
using U = std::uint64_t;
using W = __uint128_t;

struct Factorizer {
	SplitMix64 rng;
	std::vector<U> result;
	explicit Factorizer(U n) : rng(n ^ 0x9e3779b97f4a7c15ULL) { result.reserve(64); }
	U random() { return rng(); }

	struct RhoArithmetic {
		U mod, inverse, one;
		explicit RhoArithmetic(const Montgomery64 &m) : mod(m.mod), inverse(m.inverse), one(m.one) {}
		U mul(U a, U b) const {
			W x = W(a) * b;
			return U(x >> 64) + mod - U((W(U(x) * inverse) * mod) >> 64);
		}
		U step(U x, U c) const {
			return mul(x, x) + c;
		}
	};

	static U close_factor(U n) {
		U a = U(std::sqrt(static_cast<long double>(n)));
		if (W(a) * a < n) ++a;
		if ((a ^ (n >> 1)) % 2 == 0) ++a;
		U t = a * a - n;
		for (int i = 0; i < 64; ++i, a += 2) {
			if ((0x202021202030213ULL >> (t & 63)) & 1) {
				U b = U(std::sqrt(double(t)));
				if (b * b == t) return a - b;
			}
			t += 4 * a + 4;
		}
		return 0;
	}
	static U root_factor(const Montgomery64 &m) {
		int s = std::countr_zero(m.mod - 1);
		U x = m.pow(m.in(2), (m.mod - 1) >> s);
		for (; s && x != m.one && x != m.mod - m.one; --s) {
			U y = m.mul(x, x);
			if (y == m.one) return std::gcd(x + m.mod - m.one, m.mod);
			x = y;
		}
		return 0;
	}
	static U smooth_factor(const RhoArithmetic &m) {
		static constexpr int bound = 640, limit = 16000, stride = 210;
		static constexpr int giants = (limit + stride / 2) / stride;
		static constexpr auto primes = [] {
			struct Plan {
				int count = 0, first = 0;
				unsigned short value[bound]{};
				struct Pair { unsigned char giant, baby; };
				Pair pairs[limit / 2]{};
			} plan;
			bool marked[limit + 1]{};
			for (int i = 2; i <= limit; ++i) if (!marked[i]) {
				for (int j = i * i; j <= limit; j += i) marked[j] = true;
				if (i <= bound) {
					int v = i;
					while (v <= bound / i) v *= i;
					plan.value[plan.first++] = v;
				} else {
					int j = (i + stride / 2) / stride, d = i - j * stride;
					if (d > 0 && i - 2 * d > bound && !marked[i - 2 * d]) continue;
					plan.pairs[plan.count++] = {std::uint8_t(j), std::uint8_t((d < 0 ? -d : d) / 2)};
				}
			}
			return plan;
		}();
		auto power = [&](U x, unsigned e) {
			U y = x;
			for (int j = int(std::bit_width(e)) - 2; j >= 0; --j) {
				y = m.mul(y, y);
				if ((e >> j) & 1) y = m.mul(y, x);
			}
			return y;
		};
		U x = 2 * m.one;
		for (int i = 0; i < primes.first; ++i) x = power(x, primes.value[i]);
		U g = std::gcd(x + m.mod - m.one, m.mod);
		if (g > 1) return g < m.mod ? g : 0;
		U baby[stride / 4 + 1], giant[giants + 1];
		baby[0] = x;
		U step = power(x, 8), delta = step;
		for (int i = 1; i <= stride / 4; ++i) {
			baby[i] = m.mul(baby[i - 1], delta);
			delta = m.mul(delta, step);
		}
		giant[0] = m.one;
		step = power(x, stride * stride);
		delta = step;
		step = m.mul(step, step);
		for (int i = 1; i <= giants; ++i) {
			giant[i] = m.mul(giant[i - 1], delta);
			delta = m.mul(delta, step);
		}
		U q[4] = {m.one, m.one, m.one, m.one};
		auto difference = [&](int i) {
			auto [j, r] = primes.pairs[i];
			return giant[j] + 2 * m.mod - baby[r];
		};
		int i = 0;
		for (; i + 4 <= primes.count; i += 4)
			for (int k = 0; k < 4; ++k) q[k] = m.mul(q[k], difference(i + k));
		for (; i < primes.count; ++i) q[0] = m.mul(q[0], difference(i));
		g = std::gcd(m.mul(m.mul(q[0], q[1]), m.mul(q[2], q[3])), m.mod);
		if (g < m.mod) return g == 1 ? 0 : g;
		for (auto value : q) {
			g = std::gcd(value, m.mod);
			if (g > 1 && g < m.mod) return g;
		}
		return 0;
	}
	struct MontgomeryCurve {
		const RhoArithmetic &m;
		U numerator, denominator;
		struct Point { U x, z; };
		U diff(U a, U b) const { return a + 2 * m.mod - b; }
		U sq(U a) const { return m.mul(a, a); }
		Point twice(Point p) const {
			U a = sq(p.x + p.z), b = sq(diff(p.x, p.z)), d = diff(a, b);
			U c = m.mul(b, denominator);
			return {m.mul(a, c), m.mul(d, c + m.mul(numerator, d))};
		}
		Point add(Point p, Point q, Point delta) const {
			U a = m.mul(p.x + p.z, diff(q.x, q.z)), b = m.mul(q.x + q.z, diff(p.x, p.z));
			return {m.mul(delta.z, sq(a + b)), m.mul(delta.x, sq(diff(a, b)))};
		}
		Point stage1(Point p) const {
			static constexpr unsigned bound = 155;
			static constexpr auto plan = [] {
				struct Plan {
					unsigned chains[bound]{};
					int count = 0;
				} plan;
				unsigned best[bound + 1]{};
				for (unsigned code = 1; code < 1024; ++code) {
					unsigned a = 1, b = 2;
					for (unsigned c = code; c > 1; c >>= 1) {
						if (c & 1) a += b;
						else b += a;
					}
					if (a + b <= bound && !best[a + b]) best[a + b] = code;
				}
				bool composite[bound + 1]{};
				for (unsigned r = 3; r <= bound; r += 2) if (!composite[r]) {
					for (unsigned j = r * r; j <= bound; j += 2 * r) composite[j] = true;
					unsigned power = r;
					while (power <= bound / r) power *= r;
					plan.chains[plan.count++] = best[power];
				}
				return plan;
			}();
			static_assert(std::all_of(plan.chains, plan.chains + plan.count, [](unsigned c) { return c != 0; }));
			for (unsigned i = 2; i <= bound; i *= 2) p = twice(p);
			for (int k = 0; k < plan.count; ++k) {
				unsigned code = plan.chains[k];
				Point a = p, b = twice(p), d = p;
				for (; code > 1; code >>= 1) {
					Point c = add(a, b, d);
					if (code & 1) d = a, a = c;
					else d = b, b = c;
				}
				p = add(a, b, d);
			}
			return p;
		}
		U stage2(Point p) const {
			static constexpr int offset[] = {1, 7, 11, 13, 17, 19, 23, 29};
			Point baby[30];
			Point two = twice(p);
			baby[1] = p;
			baby[3] = add(p, two, p);
			for (int i = 5; i < 30; i += 2) baby[i] = add(baby[i - 2], two, baby[i - 4]);
			Point step = twice(twice(baby[15])), a = step, b = twice(step);
			U prod[4] = {m.one, m.one, m.one, m.one};
			for (int k = 60; k <= 4320; k += 60) {
#pragma GCC unroll 8
				for (int i = 0; i < 8; ++i) {
					const auto &q = baby[offset[i]];
					prod[i % 4] = m.mul(prod[i % 4], diff(m.mul(a.x, q.z), m.mul(a.z, q.x)));
				}
				Point c = add(b, step, a);
				a = b;
				b = c;
			}
			return std::gcd(m.mul(m.mul(prod[0], prod[1]), m.mul(prod[2], prod[3])), m.mod);
		}
	};
	static U elliptic_factor(const RhoArithmetic &m) {
		for (U sigma = 6; sigma < 28; ++sigma) {
			U u = sigma * sigma - 5, v = 4 * sigma, d = u - v;
			MontgomeryCurve c{m, m.mod - d * d * d * (3 * u + v), 16 * u * u * u * v};
			auto p = c.stage1({u * u * u, v * v * v});
			U g = std::gcd(m.mod, p.z);
			if (g == 1) g = c.stage2(p);
			if (g > 1 && g < m.mod) return g;
		}
		return 0;
	}
	U rho_parallel(const Montgomery64 &original) {
		RhoArithmetic m(original);
		const U n = m.mod;
		bool first = true, tried = n < (U(1) << 50);
		for (;;) {
			U y1 = first ? 1 : random() % n, y2 = first ? 2 : random() % n;
			const U c1 = first ? 1 : (random() & 31) + 1, c2 = first ? 2 : (random() & 31) + 1;
			first = false;
			bool restart = false;
			for (int length = 64; length <= (1 << 18) && !restart; length <<= 1) {
				if (!tried && length >= 256) {
					tried = true;
					if ((n & 3) == 1) {
						if (U d = root_factor(original)) return d;
					}
					if (U d = smooth_factor(m)) return d;
					if (n >= (U(1) << 54) && n < (U(1) << 60)) {
						if (U d = elliptic_factor(m)) return d;
					}
				}
				const U x1 = y1 + 2 * n, x2 = y2 + 2 * n;
				for (int k = 0; k < length; k += 1024) {
					const U saved1 = y1, saved2 = y2;
					U q1 = m.one, q2 = m.one;
					const int count = std::min(1024, length - k);
					y1 = m.step(y1, c1), y2 = m.step(y2, c2);
					for (int i = 0; i < count; ++i) {
						const U d1 = x1 - y1, d2 = x2 - y2;
						y1 = m.step(y1, c1), y2 = m.step(y2, c2);
						q1 = m.mul(q1, d1), q2 = m.mul(q2, d2);
					}
					q1 = m.mul(q1, x1 - y1), q2 = m.mul(q2, x2 - y2);
					const U g = std::gcd(m.mul(q1, q2), n);
					if (g == 1) continue;
					if (g != n) return g;
					const U g1 = std::gcd(q1, n), g2 = std::gcd(q2, n);
					if (g1 > 1 && g1 < n) return g1;
					if (g2 > 1 && g2 < n) return g2;
					U y = g1 == n ? saved1 : saved2;
					const U x = g1 == n ? x1 : x2, c = g1 == n ? c1 : c2;
					for (int i = 0; i <= count; ++i) {
						y = m.step(y, c);
						const U d = std::gcd(x - y, n);
						if (d > 1 && d < n) return d;
						if (d == n) break;
					}
					restart = true;
					break;
				}
			}
		}
	}
	U rho(const Montgomery64 &m) {
		if ((m.mod >> 32) && m.mod < (U(1) << 61)) return rho_parallel(m);
		U n = m.mod;
		for (;;) {
			U y = m.in(random() % (n - 1) + 1), c = m.in(random() % (n - 1) + 1);
			U x = 0, saved = 0, g = 1;
			auto step = [&](U v) { return m.add(m.mul(v, v), c); };
			auto diff = [](U a, U b) { return a < b ? b - a : a - b; };
			for (int length = 1; g == 1 && length <= (1 << 18); length <<= 1) {
				x = y;
				for (int repeat_index = 0; repeat_index < length; ++repeat_index) y = step(y);
				for (int k = 0; k < length && g == 1; k += 128) {
					saved = y;
					U q = m.one;
					for (int repeat_index = 0; repeat_index < std::min(128, length - k); ++repeat_index) {
						y = step(y);
						q = m.mul(q, diff(x, y));
					}
					g = std::gcd(q, n);
				}
			}
			if (g == n)
				for (int repeat_index = 0; repeat_index < 128; ++repeat_index) {
					saved = step(saved);
					g = std::gcd(diff(x, saved), n);
					if (g != 1) break;
				}
			if (g > 1 && g < n) return g;
		}
	}
	void split(U n) {
		if (n < 1681) {
			result.push_back(n);
			return;
		}
		if ((n & 7) == 1) {
			U r = std::sqrt(static_cast<long double>(n));
			r -= W(r) * r > n;
			if (W(r) * r == n) {
				int begin = static_cast<int>(result.size());
				split(r);
				int end = static_cast<int>(result.size());
				for (int i = begin; i < end; ++i) result.push_back(result[i]);
				return;
			}
		}
		Montgomery64 m(n);
		if (is_prime_detail::fast_prime(m)) result.push_back(n);
		else {
			U d = n >= (U(1) << 44) ? close_factor(n) : 0;
			if (!d) d = rho(m);
			split(d);
			split(n / d);
		}
	}
};
}

inline std::vector<std::uint64_t> factorize(std::uint64_t n) {
	assert(n > 0);
	if (n < 2) return {};
	factorize_detail::Factorizer f(n);
	for (auto p : is_prime_detail::small_primes)
		while (n % p == 0) f.result.push_back(p), n /= p;
	if (n > 1) f.split(n);
	std::sort(f.result.begin(), f.result.end());
	return std::move(f.result);
}

inline std::vector<std::pair<std::uint64_t, int>> factorize_count(std::uint64_t n) {
	std::vector<std::pair<std::uint64_t, int>> result;
	for (auto p : factorize(n)) {
		if (result.empty() || result.back().first != p) result.emplace_back(p, 1);
		else ++result.back().second;
	}
	return result;
}

inline std::vector<std::uint64_t> divisors(const std::vector<std::pair<std::uint64_t, int>> &factors, bool sorted = true) {
	std::size_t count = 1;
	for (auto [p, e] : factors) {
		assert(p >= 2 && e > 0);
		count *= std::size_t(e) + 1;
	}
	std::vector<std::uint64_t> result{1};
	result.reserve(count);
	for (auto [p, e] : factors) {
		std::size_t size = result.size();
		std::uint64_t power = 1;
		for (int i = 0; i < e; ++i) {
			assert(power <= std::numeric_limits<std::uint64_t>::max() / p);
			power *= p;
			for (std::size_t j = 0; j < size; ++j) {
				assert(result[j] <= std::numeric_limits<std::uint64_t>::max() / power);
				result.push_back(result[j] * power);
			}
		}
	}
	if (sorted && factors.size() > 1) {
		if (result.size() < 2048) std::sort(result.begin(), result.end());
		else stable_radix_sort<11>(result, [](std::uint64_t value) { return value; });
	}
	return result;
}

inline std::vector<std::uint64_t> divisors(std::uint64_t n, bool sorted = true) {
	return divisors(factorize_count(n), sorted);
}

#endif
