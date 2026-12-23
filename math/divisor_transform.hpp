#ifndef DIVISOR_TRANSFORM_HPP
#define DIVISOR_TRANSFORM_HPP

#include "factorize.hpp"
#include "../components/divisor_zeta.hpp"
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

template <class T>
void divisor_zeta_transform(std::vector<T> &a) { divisor_zeta(a); }

template <class T>
void divisor_zeta_transform(std::vector<T> &a, const std::vector<std::size_t> &primes) { divisor_zeta(a, primes); }

template <class T>
void divisor_mobius_transform(std::vector<T> &a) { divisor_zeta<true>(a); }

template <class T>
void divisor_mobius_transform(std::vector<T> &a, const std::vector<std::size_t> &primes) { divisor_zeta<true>(a, primes); }

template <class T>
void multiple_zeta_transform(std::vector<T> &a) { divisor_zeta<false, true>(a); }

template <class T>
void multiple_zeta_transform(std::vector<T> &a, const std::vector<std::size_t> &primes) { divisor_zeta<false, true>(a, primes); }

template <class T>
void multiple_mobius_transform(std::vector<T> &a) { divisor_zeta<true, true>(a); }

template <class T>
void multiple_mobius_transform(std::vector<T> &a, const std::vector<std::size_t> &primes) { divisor_zeta<true, true>(a, primes); }

class DivisorTransform {
	std::vector<std::uint64_t> divisors_;
	std::vector<std::size_t> widths_;

	template <bool inverse, class T>
	void transform(std::vector<T> &a) const {
		assert(a.size() == divisors_.size());
		std::size_t stride = 1;
		for (std::size_t width : widths_) {
			for (std::size_t block = 0; block < a.size(); block += width) {
				if constexpr (inverse) {
					for (std::size_t i = block + width; i > block + stride;) {
						--i;
						a[i] -= a[i - stride];
					}
				} else {
					for (std::size_t i = block + stride; i < block + width; ++i) a[i] += a[i - stride];
				}
			}
			stride = width;
		}
	}

public:
	explicit DivisorTransform(const std::vector<std::pair<std::uint64_t, int>> &factors) : divisors_(::divisors(factors, false)) {
		widths_.reserve(factors.size());
		std::size_t width = 1;
		for (auto [p, e] : factors) {
			width *= std::size_t(e) + 1;
			widths_.push_back(width);
		}
	}

	explicit DivisorTransform(std::uint64_t n) : DivisorTransform(factorize_count(n)) {}

	const std::vector<std::uint64_t> &divisors() const { return divisors_; }

	template <class T>
	void zeta_transform(std::vector<T> &a) const { transform<false>(a); }

	template <class T>
	void mobius_transform(std::vector<T> &a) const { transform<true>(a); }
};

#endif
