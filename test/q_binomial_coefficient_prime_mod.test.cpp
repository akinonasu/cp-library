#define PROBLEM "https://judge.yosupo.jp/problem/q_binomial_coefficient_prime_mod"
#include "../math/q_binomial_mod.hpp"
#include "../components/fast_io_bulk.hpp"

int main() {
	FastInput in;
	FastOutput out;
	std::uint32_t t = 0, p = 0, q = 0, limit = 0;
	in.read(t), in.read(p), in.read(q);
	std::vector<std::uint32_t> queries(2 * t);
	read_unsigned(in, queries);
	for (std::uint32_t i = 0; i < 2 * t; i += 2) limit = std::max(limit, queries[i]);
	QBinomialMod choose(p, q, limit);
	for (std::uint32_t i = 0; i < 2 * t; i += 2) out.println(choose(queries[i], queries[i + 1]));
}
