#include "components/matrix_elimination_modular.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <numeric>
#include <random>

template <std::uint32_t P>
struct Mod {
	std::uint32_t v = 0;
	Mod() = default;
	Mod(std::uint64_t x) : v(x % P) {}
	static constexpr std::uint32_t mod() { return P; }
	static Mod raw(std::uint32_t x) { Mod r; r.v = x; return r; }
	std::uint32_t val() const { return v; }
	friend Mod operator/(Mod a, Mod b) { Mod r = 1; for (auto e = P - 2; e; e >>= 1, b.v = std::uint64_t(b.v) * b.v % P) if (e & 1) r.v = std::uint64_t(r.v) * b.v % P; r.v = std::uint64_t(r.v) * a.v % P; return r; }
};

template <std::uint32_t P>
void check_inverses() {
	using Ops = matrix_detail::ModularField<Mod<P>>;
	auto test = [](std::uint32_t x) {
		if (std::gcd(x, P) == 1) assert(std::uint64_t(x) * Ops::inv(x) % P == 1);
	};
	for (std::uint32_t x = 1; x < P; x <<= 1) {
		test(x);
		test(P - x);
	}
	std::mt19937 random(P);
	for (int i = 0; i < 4096; ++i) test(random() % P);
}

template <std::uint32_t P>
void wide_panel(int width, int n) {
	using Ops = matrix_detail::ModularField<Mod<P>>;
	using Engine = matrix_detail::ModularElimination<Ops>;
	constexpr int cols = 32;
	std::vector<std::uint32_t> a(n * width);
	const auto scale = Ops::inv((1ULL << 32) % P);
	for (int i = 0; i < n; ++i) {
		for (int j = 0; j < width; ++j) {
			auto &x = a[i * width + j];
			if (j < 16) {
				if (i < 16) x = i == j;
				else if (i >= 20) x = Ops::mul(i % 2 ? P / 2 : P / 2 + 1, scale);
			} else if (i < 16) x = j % 2 ? P / 2 : P / 2 + 1;
			else x = j % 3 ? P - 1 : 0;
		}
	}
	if (!(width & 1)) std::rotate(a.begin(), a.begin() + 11 * width, a.end());
	for (bool reduced : {false, true}) {
		auto b = a, c = a;
		auto x = matrix_detail::eliminate<Ops, true>(b, n, width, cols, reduced, 0);
		auto y = Engine::run(c, n, width, cols, reduced);
		assert(x.pivots == y.pivots && x.determinant == y.determinant && b == c);
	}
}

template <std::uint32_t P>
void check_scaling() {
	using Ops = matrix_detail::ModularField<Mod<P>>;
	std::mt19937 rng(42);
	for (int n : {0, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 129}) {
		std::vector<std::uint32_t> a(n + 2), b(n + 2);
		for (auto &x : a) x = rng() % P;
		for (int i = 0; i < n + 2; ++i) b[i] = i % 2 ? P - 1 : rng() % P;
		for (std::uint32_t c : {0u, 1u, P / 2, P - 1, std::uint32_t(rng() % P)}) {
			auto sum = a, scaled = b;
			Ops::axpy(sum.data() + 1, b.data() + 1, n, c);
			Ops::scale(scaled.data() + 1, n, c);
			for (int i = 0; i < n + 2; ++i) {
				auto v = std::uint64_t(b[i]) * c;
				bool inside = 1 <= i && i <= n;
				assert(sum[i] == (inside ? (a[i] + v) % P : a[i]));
				assert(scaled[i] == (inside ? v % P : b[i]));
			}
		}
	}
}

template <std::uint32_t P>
void check() {
	using Ops = matrix_detail::ModularField<Mod<P>>;
	using Engine = matrix_detail::ModularElimination<Ops>;
	check_scaling<P>();
	std::mt19937 rng(42);
	for (int count = 1; count <= Engine::batch; ++count) for (int length : {0, 1, 7, 8, 15, 16, 17, 31, 32, 33, 64, 127, 129}) {
		std::vector<std::uint32_t> dst(length + 2, 17), expected(dst);
		std::array<std::vector<std::uint32_t>, Engine::batch> rows;
		std::array<const std::uint32_t *, Engine::batch> sources;
		std::array<std::uint32_t, Engine::batch> coefficients;
		for (int k = 0; k < count; ++k) {
			rows[k].resize(length + 2);
			for (auto &x : rows[k]) x = k & 1 ? P - 1 : rng() % P;
			sources[k] = rows[k].data();
			coefficients[k] = k & 1 ? P - 1 : rng() % P;
		}
		for (int j = 1; j <= length; ++j) {
			dst[j] = expected[j] = rng() % P;
			std::uint64_t sum = dst[j];
			for (int k = 0; k < count; ++k) sum += std::uint64_t(rows[k][j]) * coefficients[k];
			expected[j] = sum % P;
		}
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
		if (matrix_detail::avx2()) {
			auto actual = dst;
			Engine::update256(actual.data() + 1, sources.data(), coefficients.data(), count, 1, length);
			assert(actual == expected);
		}
#if CP_LIBRARY_AVX512
		if (matrix_detail::avx512_product()) {
			auto actual = dst;
			Engine::update512(actual.data() + 1, sources.data(), coefficients.data(), count, 1, length);
			assert(actual == expected);
		}
#endif
#endif
		Engine::update(dst.data() + 1, sources.data(), coefficients.data(), count, 1, length);
		assert(dst == expected);
	}
	for (int n : {0, 1, 2, 7, 8, 9, 15, 16, 17, 31, 32, 33, 65}) for (int m : {0, 1, 2, 7, 8, 9, 17, 31, 32, 33, 65, 129}) for (int extra : {0, 1, 7}) for (int kind = 0; kind < 4; ++kind) {
		int stride = m + extra;
		std::vector<std::uint32_t> a(std::size_t(n) * stride);
		for (int i = 0; i < n; ++i) for (int j = 0; j < stride; ++j) {
			if (kind == 0) a[std::size_t(i) * stride + j] = rng() % P;
			if (kind == 1) a[std::size_t(i) * stride + j] = (std::uint64_t(i) * 23 + j * 17) % P;
			if (kind == 2 && j > i) a[std::size_t(i) * stride + j] = P - 1;
			if (kind == 3 && j % 5 != 2 && j / 2 >= n - 1 - i)
				a[std::size_t(i) * stride + j] = j / 2 == n - 1 - i ? 1 : rng() % P;
		}
		for (bool reduced : {false, true}) {
			auto b = a, c = a;
			auto x = matrix_detail::eliminate<Ops, true>(b, n, stride, m, reduced, 0);
			auto y = Engine::run(c, n, stride, m, reduced);
			assert(x.pivots == y.pivots && x.determinant == y.determinant && b == c);
			if (n == m && !reduced) {
				auto d = a;
				auto det = Engine::template run<true>(d, n, stride, m, false);
				assert(det.determinant == (int(x.pivots.size()) == n ? x.determinant : 0u));
			}
		}
	}
}
int main() {
	check_inverses<2>();
	check_inverses<15>();
	check_inverses<65537>();
	check_inverses<998244353>();
	check_inverses<2147483645>();
	check_inverses<2147483647>();
	check<2>();
	check<17>();
	check<998244353>();
	check<1000000007>();
	check<2147483647>();
	for (int width = 528; width <= 543; ++width) for (int n = 48; n <= 51; ++n) {
		wide_panel<998244353>(width, n);
		wide_panel<1073741789>(width, n);
	}
}
