#include "fps/polynomial_factorization.hpp"
#include "math/mint.hpp"
#include "math/modint.hpp"
#include <cassert>

template<class T>
std::vector<T> multiply(const std::vector<T> &a, const std::vector<T> &b) {
	std::vector<T> c(a.size() + b.size() - 1);
	for (std::size_t i = 0; i < a.size(); ++i)
		for (std::size_t j = 0; j < b.size(); ++j) c[i + j] += a[i] * b[j];
	return c;
}

using M = DynamicModint<>;
using P = std::vector<M>;

P monic(int degree, int code) {
	P f(degree + 1, 1);
	for (int i = 0; i < degree; ++i) {
		f[i] = code % M::mod();
		code /= M::mod();
	}
	return f;
}

bool divisible(P f, const P &g) {
	while (f.size() >= g.size()) {
		const M c = f.back();
		for (std::size_t j = 0; j < g.size(); ++j) f[f.size() - g.size() + j] -= g[j] * c;
		f.pop_back();
	}
	for (M x : f) if (x != M(0)) return false;
	return true;
}

void exhaustive(int p, int max_degree) {
	M::set_mod(p);
	for (int degree = 0, count = 1; degree <= max_degree; ++degree, count *= p) {
		for (int i = 0; i < count; ++i) {
			auto f = monic(degree, i);
			auto factors = polynomial_factorization(f);
			P product{1};
			for (auto &[g, e] : factors) {
				assert(e > 0 && g.size() > 1 && g.back() == M(1));
				for (int d = 1, limit = p; 2 * d < int(g.size()); ++d, limit *= p)
					for (int j = 0; j < limit; ++j) assert(!divisible(g, monic(d, j)));
				for (int j = 0; j < e; ++j) product = multiply(product, g);
				for (auto &[h, m] : factors) if (&g != &h) assert(g != h);
			}
			assert(product == f);
		}
	}
}

template<class T>
void check_large() {
	using F = std::vector<T>;
	F f{37};
	for (int i = 0; i < 100; ++i) f = multiply(f, F{i / 2, 1});
	f.push_back(0);
	auto factors = polynomial_factorization(f);
	assert(factors.size() == 50);
	for (int i = 0; i < 50; ++i) {
		assert(factors[i].first == F({i, 1}));
		assert(factors[i].second == 2);
	}
}

int main() {
	exhaustive(2, 8);
	exhaustive(3, 5);
	exhaustive(5, 4);
	exhaustive(7, 3);
	M::set_mod(2);
	std::vector<std::pair<P, int>> expected = { {P{0, 1}, 8}, {P{1, 1}, 32}, {P{1, 1, 1}, 30} };
	P f{1};
	for (auto &[g, e] : expected)
		for (int i = 0; i < e; ++i) f = multiply(f, g);
	assert(polynomial_factorization(f) == expected);
	M::set_mod(4294967291u);
	check_large<M>();
	check_large<mint>();
	using T = StaticModint<5>;
	using A = polynomial_detail::FiniteFieldPolynomial<T>;
	assert(A::power_mod({}, 0, {1, 1}) == A::P{1});
	assert(A::gcd({}, {}).empty());
	assert(polynomial_factorization(std::vector<T>{2, 0, 4, 1}) ==
		(std::vector<std::pair<std::vector<T>, int>>{ { {1, 1}, 2}, { {2, 1}, 1} }));
}
