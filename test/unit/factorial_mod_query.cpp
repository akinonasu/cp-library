#include "math/factorial_mod_query.hpp"
#include "math/factorial_mod.hpp"
#include <cassert>
#include <random>

void check(unsigned mod, unsigned limit) {
	FactorialMod table(mod);
	assert(table.mod() == mod);
	std::uint64_t value = 1 % mod;
	for (unsigned n = 0; n <= limit; ++n) {
		if (n) value = value * n % mod;
		if (n < 3000 || n % 83 == 0 || n == limit) assert(table.fact(n) == value);
	}
	assert(table(mod) == 0 && table(UINT64_MAX) == 0);
}

int main() {
	bool caught = false;
	try {
		FactorialMod invalid(0);
	} catch (const std::invalid_argument &) { caught = true; }
	assert(caught);
	for (unsigned m = 1; m <= 1500; ++m) check(m, m + 1);
	for (unsigned m : {1024u * 1031, 1031u * 1031, 65521u * 65521, 65521u * 65537, 65537u, 1u << 31, UINT32_MAX})
		check(m, 150000);
	for (unsigned m : {2u, 6u, 30u, 1000u}) check(m * 1000003, 1000005);

	FactorialMod prime(1000000007), composite(3000000021u), largest(4294967291u);
	std::mt19937 rng(3516);
	for (const FactorialMod *f : {&prime, &largest}) {
		const auto p = f->mod();
		assert((*f)(p - 1) == p - 1 && (*f)(p - 2) == 1);
		for (int i = 0; i < 200; ++i) {
			unsigned n = rng() % (p - 1);
			std::uint64_t x = (*f)(n);
			assert((*f)(n + 1) == x * (n + 1) % p);
			assert(x * (*f)(p - 1 - n) % p == (n % 2 ? 1 : p - 1));
		}
	}
	for (unsigned i = 0; i < 300; ++i) {
		unsigned n = rng() % prime.mod();
		assert(composite(n) % 3 == (n >= 3 ? 0u : n == 2 ? 2u : 1u));
		assert(composite(n) % prime.mod() == prime(n));
	}
	FactorialMod fixed(998244353);
	for (int i = 0; i < 100; ++i) {
		unsigned n = rng() % fixed.mod();
		assert(fixed(n) == factorial_mod(n).val());
	}
}
