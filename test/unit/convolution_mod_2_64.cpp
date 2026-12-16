#include "convolution/convolution_mod_2_64.hpp"
#include <algorithm>
#include <cassert>
#include <random>

#if CP_GCC_LINUX64
static_assert(alignof(ntt_u64_detail::Kernel) >= 32);
#endif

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

void periodic(std::size_t n, std::size_t m, bool constant, bool square = false) {
	using T = std::uint64_t;
	std::mt19937_64 random(n * 7 + m);
	std::vector<T> a(n), b(m);
	const T period[] = {(T(8) << 60) + 37, (T(9) << 60) + 2};
	for (std::size_t i = 0; i < n; ++i) a[i] = period[constant ? 0 : i % 2];
	for (std::size_t j = 0; j < m; ++j) {
		const T top = j % 16 < 7 ? 8 : j % 16 < 14 ? 15 : 11 + j % 2;
		b[j] = (top << 60) | (random() >> 4);
	}
	if (square) b = a;
	const auto c = convolution_mod_2_64(a, b);
	assert(c.size() == n + m - 1);
	auto get = [&](std::size_t i) -> T { return i < m ? b[i] : 0; };
	T sum[2] = {};
	for (std::size_t i = 0; i < c.size(); ++i) {
		sum[i % 2] += a[0] * get(i) + a[1] * get(i - 1);
		sum[i % 2] -= a[n - 2] * get(i - n) + a[n - 1] * get(i - n - 1);
		assert(sum[i % 2] == c[i]);
	}
}

void large_products() {
	using T = std::uint64_t;
	constexpr std::size_t n = 1u << 19, split = (15'300'000 - n) / 63;
	constexpr T large = (T(1) << 63) + 13, small = (T(15) << 60) + 3;
	std::vector<T> a(n, small);
	std::fill_n(a.begin(), split, large);
	for (T sign : {T(1), ~T(0)}) {
		auto b = a;
		std::reverse(b.begin(), b.end());
		for (auto &v : b) v *= sign;
		const auto c = convolution_mod_2_64(a, b);
		assert(c.size() == 2 * n - 1);
		for (std::size_t k = 0; k < n; ++k) {
			const auto d = n - 1 - k;
			const auto x = split - std::min(d, split);
			const auto y = n - split - std::min(d, n - split);
			const T want = sign * (x * large * large + y * small * small + (k + 1 - x - y) * large * small);
			assert(c[k] == want && c[2 * n - 2 - k] == want);
		}
	}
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
	check<unsigned long long>(129, 4103);
	check<unsigned long long>(2049, 2049);
	check<T>(2305, 2048);
	periodic(4096, 4097, false);
	periodic(4851, 4270, false);
	periodic(4117, 5101, false);
	periodic(8193, 2241, false);
	periodic(1931, 4095, true);
	periodic(13337, 8000, true);
	periodic(65537, 100, false);
	periodic(1000, 71013, false);
	periodic(97021, 8700, false);
	periodic(65536, 524288, false);
	periodic(1u << 19, 1u << 19, false);
	for (std::size_t length : {6144, 10240, 12288, 14336}) {
		periodic(length / 2, length / 2, false, true);
		periodic(length / 2, length / 2 + 1, false);
		periodic(length / 2 + 1, length / 2 + 1, false);
		periodic(length * 3 / 4, length / 4 + 1, false);
	}
	large_products();
	std::vector<T> a(4096, ~T(0));
	auto result = convolution_mod_2_64(a, a);
	for (std::size_t i = 0; i < result.size(); ++i)
		assert(result[i] == std::min(i + 1, result.size() - i));
}
