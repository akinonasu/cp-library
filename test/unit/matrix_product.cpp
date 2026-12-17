#include "math/matrix_product.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <random>

static void check(int n, int k, int m, int mode) {
	constexpr unsigned p = mint::mod();
	std::mt19937 rng(20261217);
	Matrix<mint> a(n, k), b(k, m);
	std::vector<unsigned> x(std::size_t(n) * k), y(std::size_t(k) * m);
	auto init = [&](Matrix<mint> &t, std::vector<unsigned> &raw) {
		for (std::size_t i = 0; i < raw.size(); ++i) {
			unsigned v = rng() % p;
			if (mode == 1) v = p / 2;
			if (mode == 2) v = p / 2 + (rng() & 1);
			if (mode == 3) v = i % 2 ? 0 : p - 1;
			if (mode == 4) v = p / 2 + (&t == &b);
			if (mode == 5) v = &t == &b ? mint::raw(p / 2 + i % 2).v % p : p / 2;
			t.data()[i] = mint::word(v + (rng() & 1) * p);
			raw[i] = t.data()[i].val();
		}
	};
	init(a, x);
	init(b, y);
	auto c = matrix_product(a, b);
	assert(c.rows() == n && c.cols() == m);
	for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) {
		__uint128_t sum = 0;
		for (int q = 0; q < k; ++q) sum += std::uint64_t(x[i * k + q]) * y[q * m + j];
		assert(c(i, j).val() == sum % p);
	}
#if CP_GCC_LINUX64
	if (matrix_detail::winograd::fits(n, k, m)) {
		matrix_detail::winograd::Product<unsigned> plan(n, k, m);
		auto left = plan.buffer(true);
		std::copy(x.begin(), x.end(), left.begin());
		plan.left(left.data());
		auto right = plan.buffer(false);
		std::copy(y.begin(), y.end(), right.begin());
		plan.right(right.data());
		int rows = 0;
		plan.multiply([&](int i, std::span<const unsigned> row) {
			assert(i == rows++ && int(row.size()) == m);
			for (int j = 0; j < m; ++j) assert(row[j] == c(i, j).val());
		});
		assert(rows == n);
	}
#endif
}

int main() {
	for (auto [n, k, m] : std::array<std::array<int, 3>, 15>{
		std::array{0, 2, 3}, {2, 0, 3}, {2, 3, 0}, {1, 1, 1}, {127, 129, 130}, {128, 128, 128},
		{129, 129, 129}, {130, 191, 145}, {144, 193, 255}, {257, 128, 151}, {129, 385, 128}, {128, 129, 513},
		{192, 192, 384}, {249, 373, 198}, {257, 257, 257}})
		check(n, k, m, 0);
	for (int mode = 1; mode <= 3; ++mode) check(192, 192, 384, mode);
	for (int mode : {1, 4, 5}) check(192, 384, 192, mode);
	Matrix<mint> a(512);
	for (int i = 0; i < 512; ++i) a(i, (i + 1) % 512) = i + 1;
	assert(matrix_product(a, a) == a * a);
}
