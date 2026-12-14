#ifndef FACTORIAL_MOD_HPP
#define FACTORIAL_MOD_HPP

#include "mint.hpp"
#include "../components/factorial_mod_table.hpp"
#include <algorithm>
#include <cstdint>

inline mint factorial_mod(std::uint64_t n) {
	if (n >= mint::mod()) return 0;
	constexpr std::uint32_t step = 65536;
	std::uint32_t block = std::uint32_t((n + step / 2) / step), anchor = block * step;
	const std::uint32_t first = std::uint32_t(std::min<std::uint64_t>(n, anchor)) + 1;
	const std::uint32_t last = std::uint32_t(std::max<std::uint64_t>(n, anchor));
	const std::uint32_t len = last + 1 - first, half = len / 2;
	const std::uint64_t outer = std::uint64_t(first) * last % mint::mod();
	auto pair = [&](std::uint32_t j) { return outer + j * (len - 1 - j); };
	std::uint64_t a = len & 1 ? first + half : 1, b = 1, c = 1, d = 1;
	std::uint32_t i = 0;
	for (; i + 4 <= half; i += 4) {
		a = a * pair(i) % mint::mod();
		b = b * pair(i + 1) % mint::mod();
		c = c * pair(i + 2) % mint::mod();
		d = d * pair(i + 3) % mint::mod();
	}
	for (; i < half; ++i) a = a * pair(i) % mint::mod();
	mint product = mint::raw(std::uint32_t((a * b % 998244353) * (c * d % 998244353) % 998244353));
	mint result = mint::raw(factorial_mod_detail::table[block]);
	return anchor > n ? result / product : result * product;
}

#endif
