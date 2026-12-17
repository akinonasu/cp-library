#include "fps/shift_of_sampling_points.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <random>

template <class T>
void check() {
	using F = FormalPowerSeries<T>;
	std::mt19937 rng(4724);
	assert(shift_of_sampling_points(F{}, 5).empty());
	for (int n : {1, 2, 15, 16, 17, 24, 32, 63, 64, 129, 258}) {
		F coefficients(n), sample(n);
		for (auto &x : coefficients) x = rng();
		auto evaluate = [&](T x) {
			T y = 0;
			for (int i = n; i--;) y = y * x + coefficients[i];
			return y;
		};
		for (int i = 0; i < n; ++i) sample[i] = evaluate(i);
		assert(shift_of_sampling_points(sample, 0) == sample);
		for (int start : {-1, -17, -64, 0, 1, n - 1, n, n + 1, 123456789}) {
			for (int m : {0, 1, 16, 17, 32, n, n + 90}) {
				auto out = shift_of_sampling_points(sample, start, m);
				assert(int(out.size()) == m);
				for (int i = 0; i < m; ++i) assert(out[i] == evaluate(start + i));
			}
		}
	}
}

int main() {
	check<mint>();
	check<StaticModint<998244353>>();
}
