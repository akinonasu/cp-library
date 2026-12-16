#define PROBLEM "https://judge.yosupo.jp/problem/pow_of_formal_power_series"
#include "../components/fast_io_residue_input.hpp"
#include "fixtures/fps_bulk_io.hpp"

#if CP_GCC_LINUX64
static bool dense_power(fps_detail::blocked_poly::Arena &arena, fps_detail::Words a, long long exponent) {
	using namespace fps_detail::blocked_poly;
	const std::size_t n = a.size();
	if (exponent == 1) return true;
	const auto last = exponent ? (n - 1) / exponent + 1 : 0;
	std::size_t first = 0;
	while (first < last && !a[first]) ++first;
	if (first == last) {
		std::fill(a.begin(), a.end(), 0u);
		a[0] = exponent == 0;
		return true;
	}
	const std::size_t shift = first * exponent, len = n - shift;
	if (exponent <= 4 || exponent % mint::mod() <= 1 || len < 256 || power_prefix(len) != len) return false;
	std::size_t terms = 0;
	for (auto x : a.subspan(first + 1, len - 1))
		if (x && ++terms > 12) break;
	if (!terms) {
		const unsigned c = fps_detail::blocked_poly::ntt::power(a[first], exponent % (mint::mod() - 1));
		std::fill(a.begin(), a.end(), 0u);
		a[shift] = c;
		return true;
	}
	if (terms <= 12) return false;
	const auto f = a.subspan(first & ~std::size_t(7), len);
	if (first % 8) std::memmove(f.data(), a.data() + first, len * sizeof(unsigned));
	const Transform t(arena, power_log(len));
	const unsigned c = fps_detail::blocked_poly::ntt::power(f[0], exponent % (mint::mod() - 1));
	power(t, f, exponent % mint::mod(), c, f, arena.take(power_scratch(len)));
	if (shift) {
		std::memmove(a.data() + shift, f.data(), len * sizeof(unsigned));
		std::fill_n(a.begin(), shift, 0u);
	}
	return true;
}
#endif

int main() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	int n = 0;
	long long exponent = 0;
	input.read(n), input.read(exponent);
	fps f;
#if CP_GCC_LINUX64
	if (n >= 256 && fps_detail::NTT::vectorized()) {
		using namespace fps_detail::blocked_poly;
		Arena arena(Arena::footprint(n) + Transform::words(power_log(n)) + Arena::footprint(power_scratch(n)));
		auto a = arena.take(n);
		read_unsigned(input, a);
		if (dense_power(arena, a, exponent)) {
			fps_detail::write_coefficients_native(output, a.data(), n);
			return 0;
		}
		fps_detail::append_fps_words<false>(f, a.data(), n);
	} else
#endif
	{
		f.resize(n);
		for (auto &x : f) {
			unsigned value = 0;
			input.read(value);
			x = mint::raw(value);
		}
	}
	write_fps(output, f.pow(exponent));
}
