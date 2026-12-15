#include "convolution/convolution_mod.hpp"
#include <algorithm>
#include <cassert>
#include <random>
#include <vector>

#if CP_GCC_LINUX64
using namespace convolution_mod_detail;

static void check(std::size_t n) {
	if (!mixed::Product::enabled(n)) return;
	std::mt19937 rng(42);
	std::vector<unsigned> a(n), b(n);
	for (auto &x : a) x = rng() % mixed::mod;
	for (auto &x : b) x = rng() % mixed::mod;
	auto data = fps_detail::allocate_fps_words(10 * n);
	auto *left = data.get(), *right = left + n, *out = right + n, *scratch = out + 4 * n;
	auto run = [&](bool expected) {
		std::copy(a.begin(), a.end(), left);
		std::copy(b.begin(), b.end(), right);
		const bool ok = mixed::Product::multiply(left, right, out, scratch, n);
		assert(ok == expected);
		if (!ok) {
			assert(std::equal(a.begin(), a.end(), left));
			assert(std::equal(b.begin(), b.end(), right));
		}
		const auto ref = CrtProduct::run(a, b);
		if (ok) assert(std::equal(ref.begin(), ref.end(), out) && out[2 * n - 1] == 0);
		else assert(convolution_mod(a, b, mixed::mod) == ref);
	};
	a[0] = 0;
	run(true);
	for (auto &x : a) x = mixed::mod / 2 + (x & 1);
	run(true);
	if (n == (1u << 19)) {
		std::fill(b.begin(), b.end(), mixed::mod / 2);
		a[0] = 1;
		run(false);
		std::fill(a.begin(), a.end(), mixed::mod / 4);
		std::fill_n(a.begin(), 4, mixed::mod / 2);
		run(false);
	}
}

[[gnu::target("avx2,fma")]] static void residual() {
	constexpr auto n = 1u << 15;
	auto storage = fps_detail::allocate_fps_words(6 * n);
	auto *out = storage.get(), *scratch = out + 2 * n;
	std::fill_n(out, 6 * n, 0u);
	mixed::fft::Buffer approx{scratch};
	assert(mixed::combine<false>(out, approx, n));
	approx.store(mixed::real(mixed::fft::lanes == 8 ? n * 1e8 : 1e8));
	assert(!mixed::combine<false>(out, approx, n));
}
#endif

int main() {
#if CP_GCC_LINUX64
	if (!__builtin_cpu_supports("avx2") || !__builtin_cpu_supports("fma")) return 0;
	assert(!mixed::Product::enabled(1u << 18));
	assert(!mixed::Product::enabled(1u << 21));
	for (int k : {15, 17, 19}) check(1u << k);
	residual();
	std::vector<long long> a(31051), b(23177);
	std::mt19937 rng(2026);
	for (auto &v : a) v = -static_cast<long long>(rng()) * 1234567;
	for (auto &v : b) v = rng();
	const auto expected = CrtProduct::run(a, b);
	assert(convolution_mod(b, a, mixed::mod) == expected);
	const auto rounding = _MM_GET_ROUNDING_MODE();
	_MM_SET_ROUNDING_MODE(_MM_ROUND_UP);
	assert(convolution_mod(a, b, mixed::mod) == expected);
	_MM_SET_ROUNDING_MODE(rounding);
#endif
}
