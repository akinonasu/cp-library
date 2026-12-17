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
			if (mode == 6) v = (5584u << 16) - 1;
			if (mode == 7) v = p - (5583u << 16);
			if (mode == 8) v = 5584u << 16;
			if (mode == 9) v = (&t == &a ? i / k == 63 : i % m == 63) ? p / 2 : 1;
			if (mode == 10) v = &t == &a ? (5584u << 16) - 1 : (i % m == 63 ? p / 2 + 1 : 1);
			if (mode == 11) v = &t == &b ? (5584u << 16) - 1 : (i / k == 63 ? p / 2 + 1 : 1);
			if (mode == 12) v = (5193u << 16) - 1;
			if (mode == 13) v = 5193u << 16;
			if (mode == 14) v = &t == &a ? (i % k < 32 ? p / 2 - 1 : 0) : (i / m < 32 ? p / 2 + 1 : 0);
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
		if (mode >= 6) {
			matrix_detail::winograd::Product<mint> packed(n, k, m);
			packed.left(a.data());
			packed.right(b.data());
			packed.multiply([&](int i, std::span<const unsigned> row) {
				for (int j = 0; j < m; ++j) assert(row[j] < 2 * p && mint::word(row[j]) == c(i, j));
			});
		}
		for (bool left_first : {true, false}) {
			matrix_detail::winograd::Product<unsigned> plan(n, k, m);
			for (bool left : {left_first, !left_first}) {
				auto buffer = plan.buffer(left);
				const auto &values = left ? x : y;
				assert(buffer.size() == values.size());
				std::copy(values.begin(), values.end(), buffer.begin());
				if (left) plan.left(buffer.data());
				else plan.right(buffer.data());
			}
			int rows = 0;
			plan.multiply([&](int i, std::span<const unsigned> row) {
				assert(i == rows++ && int(row.size()) == m);
				for (int j = 0; j < m; ++j) assert(row[j] == c(i, j).val());
			});
			assert(rows == n);
		}
	}
#endif
}

int main() {
	for (auto [n, k, m] : std::array<std::array<int, 3>, 20>{
		std::array{0, 2, 3}, {2, 0, 3}, {2, 3, 0}, {1, 1, 1}, {127, 129, 130}, {128, 128, 128},
		{129, 129, 129}, {130, 191, 145}, {144, 193, 255}, {257, 128, 151}, {129, 385, 128}, {128, 129, 513},
		{128, 129, 128}, {128, 134, 128}, {128, 139, 128}, {253, 255, 241}, {353, 199, 336},
		{192, 192, 384}, {249, 373, 198}, {257, 257, 257}})
		check(n, k, m, 0);
	for (int mode = 1; mode <= 11; ++mode) check(128, 128, 128, mode);
	check(128, 128, 128, 14);
	for (int m : {144, 160, 176}) check(128, 128, m, 6);
	for (int mode : {0, 1, 4, 5, 12, 13}) check(144, 148, 160, mode);
	check(144, 149, 160, 2);
	check(191, 190, 189, 6);
	check(192, 192, 192, 0);
	check(241, 249, 225, 0);
	check(319, 313, 320, 6);
	check(251, 201, 205, 6);
	check(128, 191, 137, 0);
	check(246, 183, 201, 2);
	check(152, 128, 193, 6);
	check(512, 128, 512, 9);
	check(128, 512, 128, 10);
	check(256, 256, 256, 2);
	for (int mode = 1; mode <= 3; ++mode) check(192, 192, 384, mode);
	for (int mode : {1, 4, 5}) check(192, 384, 192, mode);
	Matrix<mint> a(512);
	for (int i = 0; i < 512; ++i) a(i, (i + 1) % 512) = i + 1;
	assert(matrix_product(a, a) == a * a);
}
