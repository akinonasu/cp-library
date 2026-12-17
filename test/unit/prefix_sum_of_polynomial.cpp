#include "fps/prefix_sum_of_polynomial.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <random>

template <class T>
void check() {
	using F = FormalPowerSeries<T>;
	std::mt19937 rng(65432);
	for (int n : {0, 1, 2, 3, 4, 5, 6, 16, 32, 64, 65, 128, 129, 257, 512}) {
		F f(n);
		assert(prefix_sum_of_polynomial(f) == F(n + 1));
		for (int k = 0; k < 2; ++k) {
			for (auto &x : f) x = rng();
			if (n && k) f.back() = 0;
			auto g = prefix_sum_of_polynomial(f);
			assert(int(g.size()) == n + 1 && g[0] == T(0));
			T sum = 0;
			for (int i = 0; i <= n + 2; ++i) {
				assert(g.eval(i) == sum);
				sum += f.eval(i);
			}
			for (int i = 0; i < 20; ++i) {
				T x = rng();
				assert(g.eval(x + T(1)) - g.eval(x) == f.eval(x));
			}
		}
	}
}

int main() {
	check<mint>();
	check<StaticModint<998244353>>();
}
