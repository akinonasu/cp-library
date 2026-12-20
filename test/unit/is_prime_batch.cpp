#include "math/is_prime_batch.hpp"
#include "math/is_prime_light.hpp"
#include <cassert>
#include <random>

using U = std::uint64_t;

void check(const std::vector<U> &values) {
	const auto result = is_prime_batch(values);
	assert(result.size() == values.size());
	for (std::size_t i = 0; i < values.size(); ++i) assert(result[i] == light_is_prime(values[i]));
}

int main() {
	U hash = 14695981039346656037ULL;
	for (unsigned i = 0; i < (1u << 17); ++i) {
		const unsigned base = is_prime_batch_detail::high[i >> 4] * 256 + is_prime_batch_detail::low[i >> 8][i & 255];
		hash = (hash ^ base) * 1099511628211ULL;
	}
	assert(hash == 0xdd09f1832ca10d3cULL);
	check({});
	check({0, 1, 2, 3, 4, 97, 97, 3277, 4297753027, 4440974833, 341550071728321,
		1152916927853325601, 3825123056546413051, 18446744073709551557ULL, UINT64_MAX});
	std::vector<U> values;
	for (int bits : {32, 60}) {
		for (int offset = -4096; offset < 4096; ++offset) values.push_back((U(1) << bits) + offset);
	}
	for (int shift = 1; shift < 60; ++shift) {
		for (U k = 1; k <= 127 && k < (U(1) << (60 - shift)); k += 2) {
			values.push_back((k << shift) + 1);
			values.push_back((U(1) << 60) - (k << shift) + 1);
		}
	}
	check(values);
	std::mt19937_64 random(512);
	for (int length : {1, 2, 3, 4, 5, 255, 256, 257, 511, 512, 513, 8191, 8192, 8193}) {
		values.assign(length, 4294967311);
		check(values);
		for (auto &x : values) x = random() >> (random() % 34);
		check(values);
	}
	values.resize(50000);
	for (auto &x : values) x = (random() >> 4) | 1;
	check(values);
}
