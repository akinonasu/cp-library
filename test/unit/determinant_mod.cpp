#include "math/determinant_mod.hpp"
#include "math/matrix_light.hpp"
#include "math/modint.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

template <class T>
std::uint32_t brute(const Matrix<T> &a, std::uint32_t m) {
	const int n = a.rows();
	std::vector<int> p(n);
	std::iota(p.begin(), p.end(), 0);
	__int128_t sum = 0;
	do {
		__int128_t term = 1;
		for (int i = 0; i < n; ++i) {
			term = term * __int128_t(a[i][p[i]]) % m;
			for (int j = 0; j < i; ++j) if (p[j] > p[i]) term = -term;
		}
		sum += term;
	} while (std::next_permutation(p.begin(), p.end()));
	return (sum % m + m) % m;
}

int main() {
	std::mt19937_64 rng(732);
	for (std::uint32_t m : {1u, 2u, 6u, 12u, 97u, 65536u, 998244353u, 1u << 30, (1u << 30) + 1, 1u << 31, 4294967291u, UINT32_MAX}) {
		using D = DynamicModint<89>;
		D::set_mod(m);
		for (int n = 0; n <= 7; ++n) for (int t = 0; t < 8; ++t) {
			Matrix<std::int64_t> a(n);
			Matrix<std::uint64_t> b(n);
			std::vector<std::vector<D>> c(n, std::vector<D>(n));
			for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
				b[i][j] = rng();
				a[i][j] = t == 0 ? std::numeric_limits<std::int64_t>::min() :
					t == 1 ? 2 * int(rng() % 8) : std::int64_t(b[i][j]);
				c[i][j] = D(a[i][j]);
			}
			auto expected = brute(a, m);
			assert(determinant_mod(a, m) == expected);
			assert(determinant_mod(b, m) == brute(b, m));
			assert(determinant_mod(c).val() == expected);
		}
	}
	Matrix<int> a = { {6, 5}, {4, 3} };
	assert(determinant_mod(a, 12) == 10);
	using Mod = StaticModint<12>;
	assert(determinant_mod(Matrix<Mod>({ {6, 5}, {4, 3} })) == Mod(10));
}
