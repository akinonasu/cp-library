#include "convolution/convolution_large.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <limits>
#include <random>

template<std::uint32_t Mod, class T>
void check(int n, int m) {
	std::mt19937_64 random(Mod + n + m);
	std::vector<T> a(n), b(m);
	for (auto &x : a) x = T(random());
	for (auto &x : b) x = T(random());
	a.front() = std::numeric_limits<T>::min();
	b.back() = std::numeric_limits<T>::max();
	auto naive = [](const auto &x, const auto &y) {
		std::vector<std::uint32_t> result(x.size() + y.size() - 1);
		for (std::size_t i = 0; i < x.size(); ++i)
			for (std::size_t j = 0; j < y.size(); ++j) {
				__int128_t u = __int128_t(x[i]) % Mod, v = __int128_t(y[j]) % Mod;
				result[i + j] = ((result[i + j] + u * v) % Mod + Mod) % Mod;
			}
		return result;
	};
	auto expected = naive(a, b);
	assert(convolution_large<Mod>(a, b) == expected);
	assert(convolution_large<Mod>(b, a) == expected);
	auto square = naive(a, a);
	assert(convolution_large<Mod>(a, a) == square);
	using M = StaticModint<Mod>;
	std::vector<M> x(a.begin(), a.end()), y(b.begin(), b.end());
	assert(convolution_large(x, y) == std::vector<M>(expected.begin(), expected.end()));
	assert(convolution_large(x, x) == std::vector<M>(square.begin(), square.end()));
}

int main() {
	assert(convolution_large(std::vector<int>{}, std::vector<int>{1}).empty());
	assert((convolution_large(std::vector<int>{-1}, std::vector<int>{2}) == std::vector<std::uint32_t>{998244351}));
	check<3, int>(43, 39);
	check<17, std::int64_t>(49, 128);
	check<257, int>(32, 400);
	check<257, int>(128, 129);
	check<257, std::uint64_t>(129, 129);
	check<257, std::int64_t>(257, 513);
	check<257, int>(1025, 1025);
	check<257, int>(65, 1501);
	check<998244353, std::uint64_t>(513, 512);
	check<1000000007, int>(47, 73);
}
