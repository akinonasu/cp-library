#include "math/matrix.hpp"
#include "math/mint.hpp"
#include "test/fixtures/recurrence_types.hpp"
#include <cassert>
#include <limits>
#include <random>

template <class T>
Matrix<T> reference_product(const Matrix<T> &a, const Matrix<T> &b) {
	Matrix<T> result(a.rows(), b.cols());
	for (int i = 0; i < a.rows(); ++i) for (int j = 0; j < b.cols(); ++j)
		for (int k = 0; k < a.cols(); ++k) result(i, j) += a(i, k) * b(k, j);
	return result;
}

template <class T>
Matrix<T> reference_power(Matrix<T> a, std::uint64_t k) {
	auto result = Matrix<T>::identity(a.rows());
	for (; k; k >>= 1) {
		if (k & 1) result = reference_product(result, a);
		if (k > 1) a = reference_product(a, a);
	}
	return result;
}

template <class T>
void check(const Matrix<T> &a, std::uint64_t k) {
	auto expected = reference_power(a, k);
	assert(a.pow(k) == expected);
	if constexpr (matrix_detail::small_modint<T>) if constexpr (matrix_detail::prime_modulus(T::mod())) {
		if (!a.rows()) return;
		std::vector<T> values(a.data(), a.data() + std::size_t(a.rows()) * a.cols());
		if (auto fast = matrix_detail::FrobeniusPower<T>(values, a.rows()).run(k))
			for (std::size_t i = 0; i < fast->size(); ++i) assert((*fast)[i] == expected.data()[i]);
	}
}

template <class T>
void check_polynomial_square(int d) {
	using Power = matrix_detail::FrobeniusPower<T>;
	std::mt19937 random(271828);
	std::vector<std::uint32_t> r(d);
	for (auto &v : r) v = random() % T::mod();
	std::vector<T> p(d);
	p[0] = 1;
	constexpr std::uint64_t k = 0xf9b0df722e054927ULL;
	for (int bit = 63; bit >= 0; --bit) {
		std::vector<T> q(2 * d);
		const int shift = (k >> bit) & 1;
		for (int i = 0; i < d; ++i)
			for (int j = 0; j < d; ++j) q[i + j + shift] += p[i] * p[j];
		for (int i = 2 * d - 1; i >= d; --i)
			for (int j = 0; j < d; ++j) q[i - d + j] += q[i] * T::raw(r[j]);
		std::copy_n(q.begin(), d, p.begin());
	}
	auto actual = Power::power(r, k);
	assert(int(actual.size()) == d);
	for (int i = 0; i < d; ++i) assert(actual[i] == p[i].val());
}

template <class T>
void modular() {
	std::mt19937_64 coefficients(7365);
	std::mt19937_64 random(9982);
	using Power = matrix_detail::FrobeniusPower<T>;
	using Ops = typename Power::Ops;
	for (int d : {1, 2, Power::count - 1, Power::count, Power::count + 1, 2 * Power::count, 2 * Power::count + 3, 63, 65, 67})
		check_polynomial_square<T>(d);
	for (int d : {1, 2, 4, 9, 15, 16, 17, 31, 32, 33, 64, 65}) {
		std::vector<std::uint32_t> r(d), p(d);
		for (int i = 0; i < d; ++i) r[i] = i % 2 ? T::mod() - 1 : coefficients() % T::mod();
		p[0] = 1;
		for (int k = 0; k <= 4 * d + 1; ++k) {
			assert(Power::power(r, k) == p);
			const auto lead = p.back();
			for (int i = d - 1; i >= 0; --i)
				p[i] = Ops::add(i ? p[i - 1] : 0, Ops::mul(lead, r[i]));
		}
	}
	for (int n : {0, 1, 2, 3, 7, 8, 15, 16, 17, 31, 32, 33}) {
		Matrix<T> a(n);
		for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) a(i, j) = T(random() % T::mod());
		for (std::uint64_t k : {0ULL, 1ULL, 2ULL, 255ULL, 256ULL, 1000000000000000000ULL}) check(a, k);
	}
	for (int kind = 0; kind < 7; ++kind) {
		int n = kind == 6 ? 65 : 17;
		Matrix<T> a(n);
		for (int i = 0; i < n; ++i) {
			if (kind != 0 && kind != 3) a(i, i) = kind == 1 ? T(1) : kind == 2 ? T(i) : T(7);
			if (kind >= 3 && i + 1 < n && (kind == 3 || i % 3)) a(i + 1, i) = 1;
		}
		if (kind == 5) for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) a(i, j) = T(i + 1) * T(j + 1);
		for (int step = 0; step < 2 * n; ++step) {
			int i = random() % n, j = random() % n;
			if (i == j) continue;
			T c = T(random() % T::mod());
			for (int col = 0; col < n; ++col) a(i, col) += c * a(j, col);
			for (int row = 0; row < n; ++row) a(row, j) -= c * a(row, i);
		}
		check(a, kind == 6 ? 1023 : std::numeric_limits<std::uint64_t>::max());
	}
}

template <class T>
void irregular_pivots(int first = 3) {
	using Power = matrix_detail::FrobeniusPower<T>;
	const int n = 3 * Power::count + 3;
	std::vector<int> order(n);
	for (int i = 0; i < n; ++i) order[i] = i;
	for (int i = first; i + 2 < n; i += 4) std::swap(order[i], order[i + 2]);
	Matrix<T> basis(n), a(n);
	for (int i = 0; i < n; ++i) {
		basis(i, order[i]) = 1;
		if (i) for (int j = i + 1; j < n; ++j)
			if (order[i] < order[j]) basis(i, order[j]) = T(i + 2 * j);
	}
	for (int i = n - 1; i >= 0; --i) for (int k = 0; k < n; ++k) {
		T x = basis((i + 1) % n, k);
		for (int j = i + 1; j < n; ++j) x -= basis(i, order[j]) * a(order[j], k);
		a(order[i], k) = x;
	}
	Power power(std::span<const T>(a.data(), n * n), n);
	power.random = 0;
	for (std::uint64_t k : {257ULL, ~0ULL}) {
		auto actual = power.run(k);
		assert(actual && power.pivots == order);
		auto expected = reference_power(a, k % n);
		assert(std::equal(actual->begin(), actual->end(), expected.data()));
	}
}

template<int... Sizes>
void mixed_blocks() {
	constexpr int n = (Sizes + ...);
	Matrix<mint> a(n);
	int pos = 0;
	for (int size : {Sizes...}) {
		for (int i = 0; i < size; ++i) {
			a(pos + i, pos + i) = 7;
			if (i) a(pos + i, pos + i - 1) = 1;
		}
		pos += size;
	}
	std::mt19937 random(826);
	for (int step = 0; step < 4 * n; ++step) {
		int i = random() % n, j = random() % n;
		if (i == j) continue;
		mint c = random();
		for (int k = 0; k < n; ++k) a(i, k) += c * a(j, k);
		for (int k = 0; k < n; ++k) a(k, j) -= c * a(k, i);
	}
	auto k = std::numeric_limits<std::uint64_t>::max();
	auto expected = reference_power(a, k);
	matrix_detail::FrobeniusPower<mint> f({a.data(), n * n}, n);
	auto result = f.run(k);
	assert(result && std::equal(result->begin(), result->end(), expected.data()));
	std::vector<mint> poly{1};
	for (int i = 0; i < n; ++i) {
		poly.push_back(0);
		for (int j = i + 1; j > 0; --j) poly[j] = poly[j - 1] - 7 * poly[j];
		poly[0] *= -7;
	}
	assert(f.characteristic() == poly);
	result = f.run(1);
	assert(result && std::equal(result->begin(), result->end(), a.data()));
	assert(a.pow(k) == expected);
}

template <class T>
void check_functional() {
	using Power = matrix_detail::FrobeniusPower<T>;
	for (int n : {16, 17, 31, 32, 33}) {
		Matrix<T> a(n);
		for (int i = 5; i < n; ++i) if (i % 9) a(i, (i * i + 1) % n) = T(3 * i + 1);
		a(1, 2) = T(1);
		a(2, 3) = T(-1);
		a(3, 1) = T(7);
		a(4, 1) = T(2);
		std::vector<T> values(a.data(), a.data() + n * n);
		for (std::uint64_t k : {0ULL, 1ULL, 2ULL, 7ULL, 256ULL, ~0ULL}) {
			auto expected = reference_power(a, k);
			auto result = Power::functional(values, n, k);
			assert(result && *result == std::vector<T>(expected.data(), expected.data() + n * n));
			assert(a.pow(k) == expected);
		}
		values.back() = values[values.size() - 2] = T(1);
		assert(!Power::functional(values, n, 7));
		std::copy(values.begin(), values.end(), a.data());
		assert(a.pow(257) == reference_power(a, 257));
	}
}

struct CountProducts : matrix_detail::FastMatrixArithmetic<unsigned> {
	inline static int count;
	static std::vector<unsigned> multiply(const std::vector<unsigned> &a, const std::vector<unsigned> &b, int n, int k, int m) {
		++count;
		return FastMatrixArithmetic::multiply(a, b, n, k, m);
	}
};

int main() {
	std::mt19937 gen(275);
	for (int n : {127, 128, 129}) {
		Matrix<mint> a(n);
		for (int i = 0; i < n * n; ++i) a.data()[i] = gen();
		auto base = reference_power(a, 64);
		assert(a.pow(64) == base);
		assert(a.pow(65) == reference_product(base, a));
	}

	Matrix<unsigned, CountProducts> one(1);
	one(0, 0) = 1;
	for (std::uint64_t k : {0ULL, 1ULL, 2ULL, 13ULL, 64ULL, 1ULL << 63, ~0ULL}) {
		CountProducts::count = 0;
		assert(one.pow(k) == one);
		assert(CountProducts::count == (k ? int(std::bit_width(k)) + std::popcount(k) - 2 : 0));
	}
	int calls = 0;
	assert(one.pow(13, [&](auto &) { ++calls; }) == one);
	assert(calls == 8);
	static_assert(matrix_detail::prime_modulus(2));
	static_assert(matrix_detail::prime_modulus(998244353));
	static_assert(matrix_detail::prime_modulus(2147483647));
	static_assert(!matrix_detail::prime_modulus(1));
	static_assert(!matrix_detail::prime_modulus(15));
	static_assert(!matrix_detail::prime_modulus(2147395600));
	check_functional<mint>();
	check_functional<RecurrenceModint<2>>();
	check_functional<RecurrenceModint<15>>();
	irregular_pivots<mint>();
	for (int i : {15, 16, 17, 31, 35}) irregular_pivots<mint>(i);
	irregular_pivots<RecurrenceModint<2147483647>>(9);
	irregular_pivots<RecurrenceModint<2>>();
	irregular_pivots<RecurrenceModint<2147483647>>();
	modular<mint>();
	mixed_blocks<12, 9, 6, 4, 2>();
	mixed_blocks<33, 17, 9, 6, 2>();
	mixed_blocks<17, 17, 17, 8, 8, 1, 1>();
	mixed_blocks<17, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1>();
	modular<RecurrenceModint<2>>();
	modular<RecurrenceModint<3>>();
	modular<RecurrenceModint<1000000007>>();
	modular<RecurrenceModint<2147483647>>();
	std::vector<mint> jordan{1, 0, 1, 1, 1, 0, 0, 0, 1};
	matrix_detail::FrobeniusPower<mint> failed(jordan, 3);
	failed.random = 0;
	assert(!failed.run(3));
	check(Matrix<mint>{ {1, 1}, {0, 1} }, 3);
	Matrix<RecurrenceModint<15>> ring(17);
	for (int i = 0; i < 17; ++i) for (int j = 0; j < 17; ++j) ring(i, j) = i * j + i + j;
	check(ring, 1000000000000000000ULL);
	Matrix<int> integer(17);
	for (int i = 0; i + 1 < 17; ++i) integer(i, i + 1) = 1;
	check(integer, std::numeric_limits<std::uint64_t>::max());
	Matrix<double> real(17);
	for (int i = 0; i < 17; ++i) real(i, i) = i % 2 ? 1 : -1;
	check(real, std::numeric_limits<std::uint64_t>::max());
}
