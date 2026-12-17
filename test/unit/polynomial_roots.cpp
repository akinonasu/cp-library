#include "fps/polynomial_roots.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <random>

int main() {
	assert(polynomial_roots(fps{3}).empty());
	assert(polynomial_roots(fps{5, -5, 0}) == fps{1});
	assert(polynomial_roots(fps{0, 0, 5}) == fps{0});
	assert(polynomial_roots(fps{-3, 0, 1}).empty());
	assert(polynomial_roots(fps{-6, 1, 1}) == fps({2, -3}));
	assert(polynomial_roots(fps{-2, 5, -4, 1}) == fps({1, 2}));
	std::vector<mint> partial;
	assert(!fps_detail::roots::extract(fps{0, -1, 0, 1}, 0, partial));
	assert(partial == fps{0});
	using M = StaticModint<998244353>;
	assert(polynomial_roots(FormalPowerSeries<M>{0, -4, 0, 1}) == std::vector<M>({0, 2, -2}));
	std::mt19937 random(48360);
	for (int n : {3, 4, 7, 8, 9, 31, 32, 33, 63, 64, 65, 128, 129, 257, 501, 1024, 4000}) {
		std::vector<mint> expected;
		fps f{17};
		for (int i = 0; i < n; ++i) {
			mint x = i ? mint(random()) : mint(0);
			expected.push_back(x);
			f.push_back(0);
			for (int j = int(f.size()) - 1; j >= 1; --j) f[j] = f[j - 1] - x * f[j];
			f[0] *= -x;
			if (n <= 257 && i % 3 == 0) f *= fps{-x, 1};
		}
		if (n <= 257) f *= fps{-3, 0, 1} * fps{-3, 0, 1};
		std::sort(expected.begin(), expected.end(), [](mint a, mint b) { return a.val() < b.val(); });
		expected.erase(std::unique(expected.begin(), expected.end()), expected.end());
		assert(polynomial_roots(f) == expected);
	}
}
