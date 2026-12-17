#include "fps/multipoint_eval_geometric.hpp"
#include "fps/interpolate_geometric.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <random>

template<class T>
void check_geometric() {
	using F = FormalPowerSeries<T>;
	std::mt19937 random(589734);
	auto evaluate = [](const F &f, T a, T r, int m) {
		std::vector<T> ys(m);
		for (T &y : ys) {
			for (auto it = f.rbegin(); it != f.rend(); ++it) y = y * a + *it;
			a *= r;
		}
		return ys;
	};
	assert(multipoint_eval_geometric(F{1, 2, 3}, 1, 2, 3) == F({6, 17, 57}));
	assert(interpolate_geometric(F{6, 17, 57}, 1, 2) == F({1, 2, 3}));
	assert(interpolate_geometric(F{}, 0, 0).empty());
	assert(interpolate_geometric(F{15}, 0, 0) == F{15});
	assert(interpolate_geometric(F{19, 7}, 3, 0) == F({7, 4}));
	for (int n : {0, 1, 2, 3, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65, 128, 129, 257, 1024}) {
		F f(n);
		for (auto &x : f) x = random();
		for (int m : {0, 1, 8, 9, 15, 32, 64, 127, 257}) {
			for (T r : {T(0), T(1), T(-1), T(random())}) {
				T a = random();
				assert(multipoint_eval_geometric(f, a, r, m) == evaluate(f, a, r, m));
			}
			assert(multipoint_eval_geometric(f, 0, 3, m) == evaluate(f, 0, 3, m));
		}
		T a = random(), r = T(3);
		if (n && !(n & (n - 1))) r = r.pow((T::mod() - 1) / n);
		assert(interpolate_geometric(evaluate(f, a, r, n), a, r) == f);
		assert(interpolate_geometric(F(n), a, r) == F(n));
		f.resize(n + 3);
		assert(interpolate_geometric(evaluate(f, a, 3, n + 3), a, 3) == f);
	}
}

int main() {
	check_geometric<mint>();
	check_geometric<StaticModint<998244353>>();
}
