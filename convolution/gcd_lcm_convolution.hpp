#ifndef GCD_LCM_CONVOLUTION_HPP
#define GCD_LCM_CONVOLUTION_HPP

#include "../components/gcd_convolution_mint.hpp"
#include "../components/lcm_convolution_mint.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

namespace gcd_lcm_convolution_detail {

template <bool gcd, class T>
std::vector<T> multiply(std::vector<T> a, std::vector<T> b) {
	if (a.empty() || b.empty()) return {};
	assert(a[0] == T(0) && b[0] == T(0));
	std::size_t n = std::max(a.size(), b.size());
	a.resize(n, T(0));
	b.resize(n, T(0));
	auto ps = prime_sieve(n);
	if constexpr (gcd && std::is_same_v<T, mint_detail::Mint>) {
		if (n >= 4096 && n - 1 <= UINT32_MAX) {
			gcd_convolution_mint_detail::multiply(a, b, ps);
			return a;
		}
	}
	if constexpr (!gcd && std::is_same_v<T, mint_detail::Mint>) {
		if (n > (std::size_t(1) << 19) && n - 1 <= UINT32_MAX) {
			lcm_convolution_mint_detail::multiply(a, b, ps);
			return a;
		}
	}
	divisor_zeta_detail::for_each<false, gcd>(n, ps, ps.size(), [&](std::size_t to, std::size_t from) {
		a[to] += a[from], b[to] += b[from];
	});
	for (std::size_t i = 1; i < n; ++i) a[i] *= b[i];
	divisor_zeta<true, gcd>(a, ps);
	return a;
}
}

template <class T>
std::vector<T> gcd_convolution(std::vector<T> a, std::vector<T> b) {
	return gcd_lcm_convolution_detail::multiply<true>(std::move(a), std::move(b));
}
template <class T>
std::vector<T> lcm_convolution(std::vector<T> a, std::vector<T> b) {
	return gcd_lcm_convolution_detail::multiply<false>(std::move(a), std::move(b));
}

#endif
