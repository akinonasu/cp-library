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

#if defined(__AVX2__)
void check_step(std::mt19937_64 &random) {
	using W = __uint128_t;
	for (int t = 0; t < 10000; ++t) {
		is_prime_batch_detail::Candidate a[4];
		U x[4], y[4];
		for (int i = 0; i < 4; ++i) {
			U n = ((random() >> 4) | 1);
			if (i == 0) n = (U(1) << 32) + 1;
			if (i == 1) n = (U(1) << 60) - 1;
			if (n < (U(1) << 32)) n += U(1) << 32;
			a[i].init(n, i);
			x[i] = t % 3 == 0 ? 4 * n - 1 : random() % (4 * n);
		}
		is_prime_batch_detail::Base2x4 v;
		v.init(a, 53);
		v.x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(x));
		int bit = t % 57;
		v.step(bit);
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(y), v.x);
		for (int i = 0; i < 4; ++i) {
			U n = a[i].mod;
			assert(y[i] < 4 * n);
			assert((W(y[i]) << 64) % n == ((W(x[i]) * x[i]) << ((a[i].d >> bit) & 1)) % n);
		}
	}
}
#endif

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
#if defined(__AVX2__)
	check_step(random);
#endif
	for (int length = 0; length <= 96; ++length) {
		values.resize(length);
		for (int i = 0; i < length; ++i) {
			constexpr U cases[] = {4294967311, 1152916927853325601, 4294967311, 4294967297, 97, 0};
			values[i] = cases[(i / 8 + length) % 6];
		}
		check(values);
	}
	for (int length : {1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 23, 24, 25, 255, 256, 257, 511, 512, 513, 8191, 8192, 8193}) {
		values.assign(length, 4294967311);
		check(values);
		for (auto &x : values) x = random() >> (random() % 34);
		check(values);
	}
	values.resize(50000);
	for (auto &x : values) x = (random() >> 4) | 1;
	check(values);
}
