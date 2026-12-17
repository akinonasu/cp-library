#ifndef HAFNIAN_HPP
#define HAFNIAN_HPP

#include "../components/square_matrix_view.hpp"
#include <bit>
#include <cstddef>
#include <vector>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace matrix_detail {
template <int Width, class M>
auto hafnian_dp(const M &a, int n) {
	using T = entry_type<M>;
	using Mask = std::size_t;
	using U = std::uint32_t;
	using W = std::uint64_t;
	const Mask size = Mask(1) << (n / 2);
	std::vector<T> f(size / 2, T(0)), path(size * 2, T(0));
	auto word = [](auto x) { return x.v < x.mod() ? x.v : x.v - x.mod(); };
	alignas(64) U matrix[Width][Width]{};
	if constexpr (Width > 1) {
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < n; ++j) matrix[i][j] = word(a[i][j ^ 1]);
	}
	for (Mask mask = 0; mask + 1 < size; ++mask) {
		const Mask rest = size - 1 - mask, bit = rest & -rest;
		const int k = 2 * std::countr_zero(bit);
		const Mask from = mask & -bit;
		const T c = mask & 1 ? f[mask / 2] : T(mask == 0 ? 1 : 0);
		auto row = [&](Mask b) { return path.data() + 2 * (b + (mask & (b - 1))); };
		if constexpr (Width > 1) {
			constexpr U p = T::mod(), radix = (W(1) << 32) % p;
			constexpr W product = W(p - 1) * (p - 1), folded = UINT32_MAX * (W(radix) + 1);
			static_assert(13 * product <= UINT64_MAX - folded);
			static_assert(11 * product + folded < (W(p) << 34) - W(UINT32_MAX) * p);
			alignas(64) W sums[Width];
			const W v = word(c);
			for (int j = 0; j < Width; ++j) sums[j] = v * matrix[k][j];
			int count = 0;
			for (Mask m = from; m; m &= m - 1) {
				const int i = 2 * std::countr_zero(m);
				const T *dp = row(m & -m);
				const W x = dp[0].v, y = dp[1].v;
				for (int j = 0; j < Width; ++j) sums[j] += x * matrix[i][j] + y * matrix[i + 1][j];
				if (++count == 6) {
					for (auto &z : sums) z = U(z) + (z >> 32) * radix;
					count = 0;
				}
			}
			auto reduce = [](W x) {
				U r = T::reduce(x);
				if (r >= 2 * p) r -= 2 * p;
				return T::word(r < p ? r : r - p);
			};
			f[(mask | bit) / 2] += reduce(sums[k]);
			for (Mask to = rest ^ bit; to; to &= to - 1) {
				const int j = 2 * std::countr_zero(to);
				T *next = row(to & -to);
				next[0] = reduce(sums[j]);
				next[1] = reduce(sums[j + 1]);
			}
		} else {
			f[(mask | bit) / 2] += c * a[k][k + 1];
			for (Mask to = rest ^ bit; to; to &= to - 1) {
				const int j = 2 * std::countr_zero(to);
				T *next = row(to & -to);
				next[0] = c * a[k][j + 1];
				next[1] = c * a[k][j];
			}
			for (Mask m = from; m; m &= m - 1) {
				const int i = 2 * std::countr_zero(m);
				const T *dp = row(m & -m);
				const LinearCombination<T> add(dp[0], dp[1]);
				const T *u = a[i].data(), *v = a[i + 1].data();
				f[(mask | bit) / 2] += add(u[k + 1], v[k + 1]);
				for (Mask to = rest ^ bit; to; to &= to - 1) {
					const int j = 2 * std::countr_zero(to);
					T *next = row(to & -to);
					next[0] += add(u[j + 1], v[j + 1]);
					next[1] += add(u[j], v[j]);
				}
			}
		}
	}
	return f.back();
}
}

template <class M>
[[nodiscard]] auto hafnian(const M &a) {
	using T = matrix_detail::entry_type<M>;
	using Mask = std::size_t;
	const int n = matrix_detail::square_order(a);
	if (n & 1) return T(0);
	if (!n) return T(1);
	if (n == 2) return T(a[0][1]);
	if (n == 4) return T(a[0][1] * a[2][3] + a[0][2] * a[1][3] + a[0][3] * a[1][2]);
	assert(n / 2 < std::numeric_limits<Mask>::digits);
	assert((Mask(1) << (n / 2)) <= std::vector<T>().max_size() / 2);
	if constexpr (std::is_same_v<T, mint_detail::Mint>) {
		if (n <= 16) return matrix_detail::hafnian_dp<1>(a, n);
		if (n <= 32) return matrix_detail::hafnian_dp<32>(a, n);
		if (n <= 40) return matrix_detail::hafnian_dp<40>(a, n);
		if (n <= 64) return matrix_detail::hafnian_dp<64>(a, n);
	}
	return matrix_detail::hafnian_dp<1>(a, n);
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
