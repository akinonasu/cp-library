#ifndef RANGE_AFFINE_HPP
#define RANGE_AFFINE_HPP

#include <type_traits>

namespace range_affine_detail {
template<class Mint>
struct Affine {
	Mint a, b;
	static constexpr unsigned modulus = [] {
		if constexpr (requires { std::integral_constant<unsigned, Mint::mod()>{}; }) return unsigned(Mint::mod());
		else return 0U;
	}();
	static constexpr bool supported = modulus >= 3 && modulus < (1U << 30) && (modulus & 1)
		&& std::is_constructible_v<Mint, unsigned> && requires(Mint value) { unsigned(value.val()); };
	static auto product(const Mint &x, const Mint &y) {
		if constexpr (std::is_unsigned_v<Mint> && sizeof(Mint) < sizeof(unsigned)) return unsigned(x) * y;
		else return x * y;
	}
	static Mint mapping(Affine f, Mint x) { return Mint(product(f.a, x) + f.b); }
	static Affine composition(Affine f, Affine g) { return {Mint(product(f.a, g.a)), Mint(product(f.a, g.b) + f.b)}; }
	static Affine id() { return {Mint(1), Mint(0)}; }
};
}

#endif
