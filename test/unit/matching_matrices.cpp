#include "math/hafnian.hpp"
#include "math/permanent.hpp"
#include "math/pfaffian.hpp"
#include "math/matrix_light.hpp"
#include "math/mint.hpp"
#include "math/modint.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <numeric>
#include <random>
#include <vector>

template <class T>
T brute_matching(const Matrix<T> &a, unsigned mask, bool signed_sum) {
	if (!mask) return T(1);
	int i = std::countr_zero(mask);
	mask &= mask - 1;
	bool negative = false;
	T result(0);
	for (unsigned m = mask; m; m &= m - 1) {
		int j = std::countr_zero(m);
		T term = a[i][j] * brute_matching(a, mask ^ (1u << j), signed_sum);
		result += negative ? -term : term;
		negative ^= signed_sum;
	}
	return result;
}

template <class T>
T brute_permanent(const Matrix<T> &a) {
	std::vector<int> p(a.rows());
	std::iota(p.begin(), p.end(), 0);
	T result(0);
	do {
		T product(1);
		for (int i = 0; i < a.rows(); ++i) product *= a[i][p[i]];
		result += product;
	} while (std::next_permutation(p.begin(), p.end()));
	return result;
}

int main() {
	std::mt19937 rng(968);
	for (int n = 0; n <= 12; ++n) for (int t = 0; t < 12; ++t) {
		Matrix<mint> a(n), b(n);
		for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j) {
			mint x = t & 1 ? int(rng() % 3) : rng();
			a[j][i] = a[i][j] = b[j][i] = x;
			b[i][j] = -x;
		}
		assert(hafnian(a) == brute_matching(a, (1u << n) - 1, false));
		auto pf = pfaffian(b);
		assert(pf == brute_matching(b, (1u << n) - 1, true));
		assert(pf * pf == b.det());
		if (n <= 8) {
			for (int i = 0; i < n; ++i) for (auto &x : a[i]) x = rng();
			assert(permanent(a) == brute_permanent(a));
		}
	}
	assert(permanent(std::vector<std::vector<int>>{ {1, 2}, {3, 4} }) == 10);
	assert(hafnian(std::vector<std::vector<int>>{ {0, -2}, {-2, 0} }) == -2);
	using F = StaticModint<2>;
	assert(pfaffian(std::vector<std::vector<F>>{ {0, 1}, {1, 0} }) == F(1));
	for (int n : {6, 12, 16, 18, 24, 32, 34}) {
		using G = StaticModint<998244353>;
		Matrix<mint> a(n);
		std::vector<std::vector<G>> b(n, std::vector<G>(n));
		for (int i = 0; i < n; ++i) for (int j = 0; j <= i; ++j) {
			mint x = mint::word(rng() % (2 * mint::mod()));
			a[i][j] = a[j][i] = x;
			b[i][j] = b[j][i] = x.val();
		}
		assert(hafnian(a).val() == hafnian(b).val());
	}
	for (int n : {18, 24, 28}) {
		Matrix<mint> a(n, n, mint(1));
		for (int i = 0; i < n; ++i) a[i][i] = 0;
		mint expected = 1;
		for (int i = 1; i < n; i += 2) expected *= i;
		assert(hafnian(a) == expected);
	}
}
