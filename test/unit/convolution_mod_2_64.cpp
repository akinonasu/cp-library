#include "convolution/convolution_mod_2_64.hpp"
#include <cassert>
#include <random>

template<class T>
void check(int n, int m) {
	std::mt19937_64 random(1234 + n + m);
	std::vector<T> a(n), b(m);
	for (auto &x : a) x = random();
	for (auto &x : b) x = random();
	a.front() = b.back() = std::numeric_limits<T>::max();
	a.back() = T(1) << 63;
	auto naive = [](const auto &x, const auto &y) {
		std::vector<T> result(x.size() + y.size() - 1);
		for (std::size_t i = 0; i < x.size(); ++i)
			for (std::size_t j = 0; j < y.size(); ++j)
				result[i + j] += T(__uint128_t(x[i]) * y[j]);
		return result;
	};
	auto expected = naive(a, b);
	assert(convolution_mod_2_64(a, b) == expected);
	assert(convolution_mod_2_64(b, a) == expected);
	assert(convolution_mod_2_64(a, a) == naive(a, a));
}

int main() {
	using T = std::uint64_t;
	assert(convolution_mod_2_64(std::vector<T>{}, std::vector<T>{1}).empty());
	check<T>(1, 7);
	check<T>(64, 512);
	check<T>(65, 189);
	check<unsigned long long>(257, 257);
	check<T>(511, 514);
	check<T>(513, 513);
	check<T>(129, 1033);
	std::vector<T> a(4096, ~T(0));
	auto result = convolution_mod_2_64(a, a);
	for (std::size_t i = 0; i < result.size(); ++i)
		assert(result[i] == std::min(i + 1, result.size() - i));
}
