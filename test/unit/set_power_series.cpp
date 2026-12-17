#include "fps/set_power_series.hpp"
#include "math/mint.hpp"
#include "test/fixtures/recurrence_types.hpp"
#include <bit>
#include <cassert>
#include <cstdint>
#include <random>
#include <vector>

template <class T>
std::vector<T> multiply(const std::vector<T> &a, const std::vector<T> &b) {
	std::vector<T> c(a.size());
	for (std::size_t i = 0; i < c.size(); ++i)
		for (auto j = i;; j = (j - 1) & i) {
			c[i] += a[j] * b[i ^ j];
			if (!j) break;
		}
	return c;
}

template <class T>
void check() {
	using V = std::vector<T>;
	std::mt19937 rng(84519);
	for (int n = 0; n <= 9; ++n) {
		int size = 1 << n;
		for (int trial = 0; trial < 12; ++trial) {
			V s(size), w(size);
			for (auto &x : s) x = T(rng());
			for (auto &x : w) x = T(rng());
			s[0] = 0;
			V e(size);
			e[0] = 1;
			for (int i = 1; i < size; ++i)
				for (int j = i; j; j = (j - 1) & i)
					if (j & (i & -i)) e[i] += s[j] * e[i ^ j];
			assert(sps_exp(s) == e);
			assert(sps_log(e) == s);
			if (trial % 2) s[0] = T(rng());
			int m = trial < 5 ? trial : 2 * n + 3;
			V f(m), composition(size), projection(m), power(size);
			for (auto &x : f) x = T(rng());
			power[0] = 1;
			for (int k = 0; k < m; ++k) {
				for (int i = 0; i < size; ++i) {
					composition[i] += power[i] * f[k];
					projection[k] += power[i] * w[i];
				}
				if (k + 1 < m) power = multiply(power, s);
			}
			assert(sps_compose(f, s) == composition);
			assert(sps_power_projection(s, w, m) == projection);
		}
	}
}

void check_singletons() {
	const int n = 14, size = 1 << n;
	std::vector<mint> s(size), w(size), f(n + 1), fact(n + 1), e(size), c(size), projection(n + 2);
	for (int i = 0; i < n; ++i) s[1 << i] = i + 1;
	fact[0] = 1;
	for (int i = 1; i <= n; ++i) fact[i] = fact[i - 1] * i;
	for (int i = 0; i <= n; ++i) f[i] = i + 1;
	e[0] = 1;
	for (unsigned i = 0; i < size; ++i) {
		if (i) e[i] = e[i & (i - 1)] * s[i & -i];
		w[i] = i + 1;
		int rank = std::popcount(i);
		c[i] = f[rank] * fact[rank] * e[i];
		projection[rank] += w[i] * fact[rank] * e[i];
	}
	assert(sps_exp(s) == e);
	assert(sps_log(e) == s);
	assert(sps_compose(f, s) == c);
	assert(sps_power_projection(s, w, n + 2) == projection);
}

int main() {
	using V = std::vector<long long>;
	const V s{0, 2, 3, 4}, w{1, 1, 1, 1};
	assert(sps_exp(s) == V({1, 2, 3, 10}));
	assert(sps_log(V{1, 2, 3, 10}) == s);
	assert(sps_compose(V{1, 2, 3}, s) == V({1, 4, 6, 44}));
	assert(sps_power_projection(s, w) == V({1, 9, 12, 0}));
	assert(sps_power_projection(V{2}, V{3}, 4) == V({3, 6, 12, 24}));
	assert(sps_compose(V{1, 2, 3}, V{2}) == V({17}));
	check<mint>();
	check<std::uint32_t>();
	check<RecurrenceModint<6>>();
	check_singletons();
}
