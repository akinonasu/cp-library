#include "math/matrix_inverse.hpp"
#include <algorithm>
#include <cassert>
#include <random>

static void check(int n, std::mt19937_64& rng) {
	Matrix<mint> a(n), expected(n);
	for (int i = 0; i < n; ++i) {
		a(i, i) = 1 + rng() % (mint::mod() - 1);
		expected(i, i) = a(i, i).inv();
	}
	for (int t = 0; t < 5 * n; ++t) {
		int i = rng() % n, j = rng() % n;
		if (i == j) continue;
		mint x = rng() % mint::mod();
		if (t & 1) for (int k = 0; k < n; ++k) {
			a(i, k) += x * a(j, k);
			expected(k, j) -= x * expected(k, i);
		} else for (int k = 0; k < n; ++k) {
			a(k, i) += x * a(k, j);
			expected(j, k) -= x * expected(i, k);
		}
	}
	auto original = a;
	assert(matrix_inverse(a) == expected);
	assert(a == original);
	if (n > 1) {
		for (int i = 0; i < n; ++i) a(i, n - 1) = a(i, 0);
		assert(!matrix_inverse(a));
	}
}

int main() {
	std::mt19937_64 rng(1729);
	for (int n : {0, 1, 3, 127, 128, 129, 151, 192, 224, 257, 320, 500}) check(n, rng);
	int n = 256;
	Matrix<mint> a(n), expected(n);
	for (int i = 0; i < n; ++i) {
		int j = (i + 1) % n;
		a(i, j) = i + 1;
		expected(j, i) = a(i, j).inv();
	}
	assert(matrix_inverse(a) == expected);
	a(0, 1) = 0;
	assert(!matrix_inverse(a));
	a(0, 2) = 1;
	assert(!matrix_inverse(a));
	for (int k : {1, 64, 128, 255}) {
		a = Matrix<mint>::identity(n);
		a(0, 1) = 7;
		for (int j = 0; j < n; ++j) std::swap(a(0, j), a(k, j));
		auto inverse = matrix_inverse(a);
		assert(inverse && a * *inverse == Matrix<mint>::identity(n));
	}
	for (auto x : {mint::word(mint::mod() / 2), mint::word(mint::mod() / 2 + 1), mint(-1)}) {
		mint y = -x / (1 + n * x);
		for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
			a(i, j) = x + (i == j);
			expected(i, j) = y + (i == j);
		}
		assert(matrix_inverse(a) == expected);
	}
}
