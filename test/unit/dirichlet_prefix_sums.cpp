#include "math/dirichlet_prefix_sums.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <cstdint>
#include <random>
#include <vector>

template <class T>
void compare(int n, std::mt19937& random, T first) {
	DirichletPrefixSums<T> sums(n);
	assert(sums.max_n() == std::uint64_t(n));
	std::vector<T> f(n + 1), g(n + 1), h(n + 1), inv(n + 1);
	f[1] = first;
	inv[1] = T(1) / f[1];
	for (int i = 1; i <= n; ++i) {
		if (i > 1) f[i] = T(random());
		g[i] = T(random());
		for (int j = 1; j <= i; ++j)
			if (i % j == 0) {
				h[i] += f[j] * g[i / j];
				if (j > 1) inv[i] -= f[j] * inv[i / j] * inv[1];
			}
	}
	auto table = [&](std::vector<T>& values) {
		for (int i = 1; i <= n; ++i) values[i] += values[i - 1];
		std::vector<T> result;
		for (int i = 1; i <= n; ++i)
			if (n / (n / i) == i) {
				assert(sums.index(i) == result.size());
				assert(sums.quotients()[result.size()] == std::uint64_t(i));
				result.push_back(values[i]);
			}
		assert(result.size() == sums.size());
		return result;
	};
	const auto a = table(f), b = table(g);
	assert(sums.convolution(a, b) == table(h));
	assert(sums.inverse(a) == table(inv));
}

int main() {
	const DirichletPrefixSums<mint> empty;
	assert(empty.size() == 0 && empty.quotients().empty());
	assert(empty.convolution({}, {}).empty() && empty.inverse({}).empty());
	std::mt19937 random(253);
	for (int n = 1; n <= 250; ++n) {
		compare(n, random, mint::raw(1 + random() % (mint::mod() - 1)));
		compare(n, random, StaticModint<12>(5));
	}
	DirichletPrefixSums<long long> sums(10);
	const std::vector<long long> one{1, 2, 3, 5, 10}, divisors{1, 3, 5, 10, 27}, mobius{1, 0, -1, -2, -1};
	assert(sums.convolution(one, one) == divisors);
	assert(sums.inverse(one) == mobius);
	for (std::uint64_t n : {999983ULL, 1000000ULL, 1000001ULL, 1048576ULL}) {
		DirichletPrefixSums<mint> layout(n);
		std::vector<mint> a(layout.size());
		for (auto& v : a) v = mint::raw(random() % mint::mod());
		a[0] = -1;
		const auto b = layout.inverse(a);
		assert(layout.convolution(a, b) == std::vector<mint>(a.size(), mint(1)));
		assert(layout.inverse(b) == a);
	}
}
