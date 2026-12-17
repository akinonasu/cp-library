#ifndef CONVOLUTION_MOD_2_64_HPP
#define CONVOLUTION_MOD_2_64_HPP

#include "convolution_ntt.hpp"
#include "../components/convolution_mod_2_64_crt.hpp"
#include <concepts>

namespace convolution_mod_2_64_detail {
using Word = std::uint32_t;
using Wide = std::uint64_t;
inline constexpr std::array<Word, 5> primes{998244353, 985661441, 943718401, 935329793, 918552577};
inline constexpr std::size_t max_length = std::size_t(1) << 22;
inline constexpr Wide unit = Wide(1) << 40;

template<std::size_t I>
inline constexpr Word scale = [] {
	constexpr auto p = primes[I];
	Wide x = 1;
	for (auto q : primes) if (q != p) x = x * q % p;
	return ntt_mod_detail::power<p>(x, p - 2);
}();

struct Crt {
	std::array<Wide, 5> place{}, reciprocal{};
	Wide modulus = 1;

	constexpr Crt() {
		for (std::size_t i = 0; i < primes.size(); ++i) {
			auto p = primes[i];
			modulus *= p;
			place[i] = 1;
			reciprocal[i] = unit / p + 1;
			for (auto q : primes) if (p != q) place[i] *= q;
		}
	}
};

inline constexpr Crt crt;
static_assert([] {
	constexpr int shift = 6;
	constexpr auto coefficient_bound = __uint128_t(max_length / 2) << (128 - shift * primes.size());
	__uint128_t modulus_lower_bound = 1;
	Wide error_bound = 0;
	for (auto p : primes) {
		modulus_lower_bound *= p >> shift;
		error_bound += p;
	}
	return coefficient_bound * 16 < modulus_lower_bound * 15 && error_bound * 16 < unit;
}());

template<class T, std::size_t... I>
auto products(const std::vector<T> &a, const std::vector<T> &b, std::index_sequence<I...>) {
	using Backend = convolution_mod_detail::FullBackend;
	auto storage = Backend::workspace<primes[I]...>(a.size(), b.size());
	return std::array{convolution_mod_detail::multiply_as<Backend, primes[I], convolution_mod_detail::ntt_root<primes[I]>()>(
		a, b, scale<I>, storage.get())...};
}

template<std::unsigned_integral T> requires (std::numeric_limits<T>::digits == 64)
std::vector<T> convolution_mod_2_64(const std::vector<T> &a, const std::vector<T> &b) {
	if (a.empty() || b.empty()) return {};
	const std::size_t length = a.size() + b.size() - 1;
	assert(length <= max_length);
	if (std::min(a.size(), b.size()) <= 64) {
		const auto &small = a.size() <= b.size() ? a : b;
		const auto &large = a.size() <= b.size() ? b : a;
		std::vector<T> result(length);
		for (std::size_t i = 0; i < small.size(); ++i)
			for (std::size_t j = 0; j < large.size(); ++j) result[i + j] += small[i] * large[j];
		return result;
	}
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) {
		if (ntt_u64_detail::Product::fits(a.size(), b.size())) {
			ntt_u64_detail::Product product(a.size(), b.size());
			std::copy(a.begin(), a.end(), a.size() >= b.size() ? product.large() : product.small());
			std::copy(b.begin(), b.end(), a.size() >= b.size() ? product.small() : product.large());
			return product.values<T>();
		}
		const auto &large = a.size() >= b.size() ? a : b;
		const auto &small = a.size() >= b.size() ? b : a;
		if (large.size() >= 4096 && small.size() <= 65536 && large.size() >= 8 * small.size())
			return ntt_u64_detail::blocked(large, small);
	}
#endif
	auto residues = products(a, b, std::make_index_sequence<primes.size()>{});
	std::vector<T> result(length);
	for (std::size_t k = 0; k < length; ++k) {
		Wide sum = 0, quotient = 0;
		for (std::size_t i = 0; i < primes.size(); ++i) {
			sum += residues[i][k] * crt.place[i];
			quotient += residues[i][k] * crt.reciprocal[i];
		}
		result[k] = sum - (quotient / unit) * crt.modulus;
	}
	return result;
}
}

using convolution_mod_2_64_detail::convolution_mod_2_64;

#endif
