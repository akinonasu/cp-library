#include "math/matrix.hpp"
#include "math/matrix_light.hpp"
#include "math/matrix_mod2.hpp"
#include "math/mint.hpp"
#include "test/fixtures/recurrence_types.hpp"
#include <cassert>
#include <cstdint>
#include <limits>
#include <random>

template<class M>
M reference(M a, std::uint64_t k) {
	M sum(a.rows()), block = M::identity(a.rows());
	while (k) {
		if (k & 1) sum = block + a * sum;
		if (!(k >>= 1)) break;
		block += a * block;
		a *= a;
	}
	return sum;
}

template<class M>
void small(const M &a) {
	M sum(a.rows()), power = M::identity(a.rows());
	for (int k = 0; k <= 70; ++k) {
		assert(a.pow_sum(k) == sum);
		sum += power;
		power *= a;
	}
}

template<class T>
void check() {
	std::mt19937 gen(164);
	for (int n : {1, 15, 16, 17, 32, 64}) {
		Matrix<T> a(n);
		for (int i = 0; i < n * n; ++i) a.data()[i] = T(gen() % T::mod());
		for (std::uint64_t k : {63ULL, 64ULL, 1023ULL, 1024ULL, 1000000000000000000ULL, ~0ULL})
			assert(a.pow_sum(k) == reference(a, k));
	}
	const auto k = std::numeric_limits<std::uint64_t>::max();
	auto a = Matrix<T>::identity(17);
	assert(a.pow_sum(k) == a * T(k % T::mod()));
	for (int i = 0; i < 16; ++i) a(i, i + 1) = 1;
	assert(a.pow_sum(k) == reference(a, k));
	if constexpr (matrix_detail::prime_modulus(T::mod())) {
		using F = matrix_detail::FrobeniusPower<T>;
		typename F::Row r{T::mod() - 1, 2 % T::mod()};
		const auto p = F::power_sum(r, k);
		const T linear = T(k % T::mod()) * T((k / 2) % T::mod());
		assert(T(p[1]) == linear && T(p[0]) == T(k % T::mod()) - linear);
	}
}

int main() {
	std::mt19937 gen(424);
	for (int n : {127, 128, 129}) {
		Matrix<mint> a(n);
		for (int i = 0; i < n * n; ++i) a.data()[i] = gen();
		for (int k : {15, 16, 17, 63}) assert(a.pow_sum(k) == reference(a, k));
	}

	small(Matrix<int>(0));
	small(Matrix<int>{{1, 1}, {0, 1}});
	small(Matrix<double>{{0, -1}, {1, 0}});
	small(LightMatrix<mint>{{1, 2}, {3, 4}});
	small(MatrixMod2{{1, 1}, {1, 0}});
	small(Matrix<mint>(5));
	assert(Matrix<int>{{INT32_MAX}}.pow_sum(1)(0, 0) == 1);
	assert(Matrix<int>{{40000}}.pow_sum(2)(0, 0) == 40001);
	assert(Matrix<int>{{1000}}.pow_sum(4)(0, 0) == 1001001001);
	Matrix<mint> low(33);
	for (int i = 0; i < 33; ++i) for (int j = 0; j < 33; ++j) low(i, j) = (i + 1) * (j + 2);
	const auto k = std::numeric_limits<std::uint64_t>::max();
	assert(low.pow_sum(k) == reference(low, k));
	check<mint>();
	check<RecurrenceModint<2>>();
	check<RecurrenceModint<15>>();
	check<RecurrenceModint<1000000007>>();
}
