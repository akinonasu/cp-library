#include "components/mint_factorials.hpp"
#include <cstdint>
#include <vector>

#if CP_X86
[[gnu::target("avx2")]] static void check_chains() {
	using namespace mint_detail;
	constexpr int chunk = 24;
	Ops::U initial[8], factor[8], forward[8 * chunk], reverse[8 * chunk];
	for (int i = 0; i < 8; ++i) {
		initial[i] = Ops::in(i + 1);
		factor[i] = Ops::in(chunk + i);
	}
	factorial_chain<false>(forward, chunk, Ops::load8(initial), Ops::load8(factor));
	factorial_chain<true>(reverse, chunk, Ops::load8(initial), Ops::load8(factor));
	for (int i = 0; i < 8; ++i) {
		mint a = i + 1, b = a;
		for (int j = 0; j < chunk; ++j) {
			assert(mint::word(forward[i * chunk + j]) == a);
			assert(mint::word(reverse[(i + 1) * chunk - 1 - j]) == b);
			a *= chunk + i + j;
			b *= chunk + i - j;
		}
	}
}
#endif

int main() {
#if CP_X86
	if (mint_detail::Ops::vectorized()) check_chains();
#endif
	for (int n : {0, 1, 7, 255, 256, 257, 511, 512, 513, 767, 768, 769, 4095, 4096, 4097, 65537, 500001}) {
		std::vector<mint> fact(n + 2, mint(-1)), invfact(n + 2, mint(-1));
		mint_detail::factorials(fact.data() + 1, invfact.data() + 1, n);
		std::uint64_t expected = 1;
		for (int i = 0; i < n; ++i) {
			if (i) expected = expected * i % mint::mod();
			assert(fact[i + 1].val() == expected && fact[i + 1] * invfact[i + 1] == mint(1));
		}
		assert(fact.front() == mint(-1) && fact.back() == mint(-1));
		assert(invfact.front() == mint(-1) && invfact.back() == mint(-1));
	}
}
