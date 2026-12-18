#include "fps/compose.hpp"
#include "fps/compositional_inverse.hpp"
#include "fps/power_projection.hpp"
#include <cstdlib>
#include <random>

void require(bool ok) {
	if (!ok) std::abort();
}

#if CP_GCC_LINUX64
[[gnu::target("avx2")]] void check_dot_product() {
	using namespace fps_detail::composition_poly::detail;
	constexpr auto high = std::uint64_t(1) << 63;
	for (int terms : {12, 13, 14, 15, 16}) {
		const auto maximum = std::uint64_t(terms) * kP * (kP - 1);
		const auto worst = ((maximum - kP) >> 32 << 32) + kP;
		alignas(32) std::uint64_t even[] = {0, high - 1, high, maximum};
		alignas(32) std::uint64_t odd[] = {maximum - 1, high + 1, 1, worst};
		const Vec a = _mm256_load_si256(reinterpret_cast<const Vec*>(even));
		const Vec b = _mm256_load_si256(reinterpret_cast<const Vec*>(odd));
		alignas(32) unsigned values[8];
		const Vec sum = dot_product(a, b, terms);
		store(values, sum);
		for (auto x : values) require(x < 4 * kP);
		store(values, reduce(times(sum, Factor(kR)), kP));
		for (int i = 0; i < 4; ++i) {
			require(values[2 * i] == even[i] % kP);
			require(values[2 * i + 1] == odd[i] % kP);
		}
	}
}

void check_direct() {
	using namespace fps_detail::composition_poly;
	Arena arena(Transform::words(Transform::kMinLog));
	const Transform t(arena, Transform::kMinLog);
	for (int n = 0; n <= 32; ++n) for (int m : {0, 1, 2, 3, 8, 17, 32, 35}) {
		std::vector<Word> f(n + 3, kModulus - 1), g(m, kModulus - 1), h(n, ~0u);
		if (m) g[0] = 0;
		fps_detail::composition_poly::compose(t, f, g, h, {});
		for (int i = 0; i < n; ++i) {
			const int r = m > 1 ? i % m : i ? -1 : 0;
			require(h[i] == (r == 0 ? kModulus - 1 : r == 1 ? 1u : 0u));
		}
	}
}

void check_dense_composition(int n) {
	using namespace fps_detail::composition_poly;
	ComposeWorkspace work(n);
	auto f = work.outer(), g = work.inner();
	std::fill(f.begin(), f.end(), kModulus - 1);
	std::fill(g.begin(), g.end(), kModulus - 1);
	g[0] = 0;
	work.run(ConstWords(f), n);
	require(g[0] == kModulus - 1 && g[1] == 1);
	for (int i = 2; i < n; ++i) require(g[i] == 0);
	for (int i = 0; i < n; ++i) f[i] = i + 1;
	g[0] = 0;
	g[1] = kModulus - 1;
	work.run(ConstWords(f), 2);
	for (int i = 0; i < n; ++i) require(g[i] == (i % 2 ? kModulus - (i + 1) : unsigned(i + 1)));
	std::fill(g.begin(), g.end(), 0u);
	g[3] = 7;
	for (int i = 0; i < n; ++i) f[i] = i < n / 4 ? i + 1 : 0;
	work.run(ConstWords(f), n);
	mint power = 1;
	for (int i = 0; i < n; ++i) {
		require(g[i] == (i % 3 == 0 && i / 3 < n / 4 ? (power * (i / 3 + 1)).val() : 0u));
		if (i % 3 == 0) power *= 7;
	}
}

void check_order(int n, int v) {
	using namespace fps_detail::composition_poly;
	fps f(n), g(n), expected(n);
	f[0] = g[v] = expected[0] = 1;
	for (int i = 1; i < n; ++i) {
		f[i] = -13 * f[i - 1];
		if (i > v) g[i] = -7 * g[i - 1];
		if (i > 1) expected[i] = -7 * expected[i - 1];
		if (i >= v) expected[i] -= 13 * expected[i - v];
	}
	require(compose(f, g, n) == expected);
	ComposeWorkspace work(n);
	auto a = work.outer(), b = work.inner();
	for (int i = 0; i < n; ++i) a[i] = f[i].val(), b[i] = g[i].val();
	work.run(ConstWords(a), n);
	for (int i = 0; i < n; ++i) require(b[i] == expected[i].val());
}
#endif

int main() {
	{
		fps f(90), g(90), expected(65);
		f[0] = 3;
		f[7] = 5;
		f[8] = 11;
		g[9] = 2;
		g[65] = 1;
		expected[0] = 3;
		expected[63] = 640;
		require(compose(f, g, 65) == expected);
		g[10] = 1;
		expected[64] = 2240;
		require(compose(f, g, 65) == expected);
	}
#if CP_GCC_LINUX64
	if (fps_detail::NTT::vectorized()) {
		using fps_detail::composition_poly::compose_scratch;
		for (int lg = 8; lg < 22; ++lg) require(compose_scratch(1 << lg) <= compose_scratch(2 << lg));
		check_dot_product();
		check_direct();
		for (int n : {33, 256, 257, 512, 1023, 4097, 8000, 16384, 131072}) check_dense_composition(n);
		for (int v : {1, 2, 3, 4, 5, 7, 8, 15, 16, 30, 31, 32, 56, 57, 170, 171, 256, 257, 512}) check_order(513, v);
		for (int v : {1310, 1311}) check_order(32768, v);
	}
#endif
	std::mt19937 random(20261019);
	for (int n : {33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513, 1025, 2048, 4097, 8192, 16385}) {
		require(power_projection(fps{}, n - 1) == fps(n));
		for (int size : {3, 9, n - 1, n}) {
			fps f(n), g(size), weights(n), identity(n);
			for (auto &x : f) x = random();
			for (auto &x : g) x = random();
			for (auto &x : weights) x = random();
			g[0] = 0;
			if (g[1] == mint(0)) g[1] = 1;
			const auto before_f = f, before_g = g, before_weights = weights;
			auto h = compose(f, g, n), projection = power_projection(g, weights, n);
			mint lhs = 0, rhs = 0;
			for (int i = 0; i < n; ++i) lhs += f[i] * projection[i], rhs += weights[i] * h[i];
			require(lhs == rhs);
			require(f == before_f && g == before_g && weights == before_weights);
			if (size == 3) {
				auto inverse = compositional_inverse(g, n);
				identity[1] = 1;
				require(compose(g, inverse, n) == identity);
				require(compose(inverse, g, n) == identity);
			}
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
			if (fps_detail::NTT::vectorized()) {
				using namespace fps_detail::composition_poly;
				const int lg = std::max(compose_log(n), projection_log(n) + 1);
				const std::size_t total = std::max(compose_scratch(n), projection_scratch(n) + Arena::footprint(6 * detail::projection_length(n)));
				Arena arena(Transform::words(lg) + 3 * Arena::footprint(n) + Arena::footprint(total));
				const Transform t(arena, lg);
				auto a = arena.take(n), b = arena.take(n), c = arena.take(n), scratch = arena.take(total);
				for (int i = 0; i < n; ++i) a[i] = f[i].val(), b[i] = i < size ? g[i].val() : 0;
				std::fill(c.begin(), c.end(), 0xfdfdfdfdu);
				std::fill(scratch.begin(), scratch.end(), 0xfdfdfdfdu);
				fps_detail::composition_poly::compose(t, a, b, c, scratch.first(compose_scratch(n)));
				for (int i = 0; i < n; ++i) require(c[i] == h[i].val());
				ComposeWorkspace packed(n);
				auto result = packed.inner();
				std::copy_n(b.begin(), size, result.begin());
				packed.run(ConstWords(a), size);
				for (int i = 0; i < n; ++i) require(result[i] == c[i]);
				auto unit = power_projection(g, n - 1);
				std::fill(scratch.begin(), scratch.end(), 0xfdfdfdfdu);
				fps_detail::composition_poly::power_projection(t, b, c, scratch.first(projection_scratch(n)));
				for (int i = 0; i < n; ++i) require(c[i] == unit[i].val());
				for (int i = 0; i < n; ++i) a[i] = weights[i].val();
				std::fill(scratch.begin(), scratch.end(), 0xfdfdfdfdu);
				fps_detail::composition_poly::weighted_projection(t, b, a, c, scratch);
				for (int i = 0; i < n; ++i) require(c[i] == projection[i].val());
			}
#endif
		}
	}
}
