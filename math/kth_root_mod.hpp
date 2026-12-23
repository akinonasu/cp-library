#ifndef CP_LIBRARY_KTH_ROOT_MOD_HPP
#define CP_LIBRARY_KTH_ROOT_MOD_HPP

#include "../components/montgomery.hpp"
#include "../components/montgomery32.hpp"
#include "../components/splitmix64.hpp"
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <vector>

namespace kth_root_mod_detail {
template<class U>
U inverse(U a, U mod) {
	U x = 0, y = 1;
	a %= mod;
	U r = mod;
	bool negative = false;
	while (a) {
		U t = x + r / a * y, s = r % a;
		x = y, y = t;
		r = a, a = s;
		negative = !negative;
	}
	return negative ? x : mod - x;
}

template<class M>
struct Digits {
	using U = typename M::U;
	struct Entry { U key; unsigned exponent; };
	const M &m;
	U q, base, stride = 0;
	std::vector<Entry> table{};
	U correction(U x) {
		if (x == m.one) return 0;
		if (q <= 16) {
			U i = 1;
			while ((x = m.mul(x, base)) != m.one) ++i;
			return i;
		}
		const unsigned bits = std::bit_width(q) / 2;
		const unsigned step = 1u << bits, mask = 4 * step - 1;
		auto locate = [&](U key) -> Entry& {
			unsigned slot = (key * 11995408973635179863ULL) >> (62 - bits);
			while (table[slot].key && table[slot].key != key) slot = (slot + 1) & mask;
			return table[slot];
		};
		if (table.empty()) {
			table.resize(mask + 1);
			stride = m.one;
			for (unsigned i = 0; i < step; ++i) {
				locate(stride) = {stride, i};
				stride = m.mul(stride, base);
			}
		}
		for (U shift = 0; ; shift += step, x = m.mul(x, stride)) {
			const auto &entry = locate(x);
			if (entry.key) return shift >= entry.exponent ? shift - entry.exponent : q - entry.exponent;
		}
	}
};

template<class M, class U>
U extract(const M &m, U a, U q, U power) {
	U s = (m.mod - 1) / power, extra = 1;
	do s /= q, extra *= q; while (s % q == 0);
	const U exponent = s * (power - inverse(s, power));
	U root = m.pow(a, (exponent + 1) / power);
	U error = m.pow(a, exponent);
	if (error == m.one) return root;

	SplitMix64 random(m.mod ^ q);
	U unit, base, candidate = 2;
	do {
		unit = m.pow(m.in(candidate), s);
		base = m.pow(unit, (m.mod - 1) / s / q);
		candidate = U(random() % (m.mod - 2)) + 2;
	} while (base == m.one);
	Digits<M> digits{m, q, base};
	while (error != m.one) {
		extra /= q;
		const U digit = digits.correction(extra == 1 ? error : m.pow(error, extra));
		if (digit) {
			U factor = digit == 1 ? unit : m.pow(unit, digit);
			root = m.mul(root, factor);
			if (extra == 1) break;
			error = m.mul(error, m.pow(factor, power));
		}
		unit = m.pow(unit, q);
	}
	return root;
}

template<class M>
std::optional<std::uint64_t> solve(const M &m, typename M::U a, typename M::U k) {
	using U = typename M::U;
	U g = std::gcd(k, m.mod - 1), d = (m.mod - 1) / g;
	U x = m.in(a);
	if (g > 1 && m.pow(x, d) != m.one) return std::nullopt;
	if (g > 1) {
		U common = std::gcd(g, d);
		auto take = [&](U q) {
			do common /= q; while (common % q == 0);
			U power = 1;
			do k /= q, power *= q; while (k % q == 0);
			x = extract(m, x, q, power);
			d *= power;
		};
		if (common % 2 == 0) take(2);
		for (U q = 3; q * q <= common; q += 2)
			if (common % q == 0) take(q);
		if (common > 1) take(common);
	}
	if (k != 1) x = m.pow(x, inverse(k, d));
	return m.reduce(x);
}
}

inline std::optional<std::uint64_t> kth_root_mod(std::uint64_t a, std::uint64_t k, std::uint64_t prime) {
	assert(prime >= 2 && (prime == 2 || (prime & 1)));
	a %= prime;
	if (a == 1) return 1;
	if (!k) return std::nullopt;
	if (!a || k == 1) return a;
	k %= prime - 1;
	if (!k) return std::nullopt;
	if (prime <= std::numeric_limits<std::uint32_t>::max())
		return kth_root_mod_detail::solve(Montgomery32(std::uint32_t(prime)), a, k);
	return kth_root_mod_detail::solve(Montgomery64(prime), a, k);
}

#endif
