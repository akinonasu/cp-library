#ifndef PRIME_SIEVE_HPP
#define PRIME_SIEVE_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include "../components/assert.hpp"
#include <utility>
#include <type_traits>
#if defined(__BMI2__) && defined(__x86_64__)
#include <immintrin.h>
#endif
#include <vector>

namespace prime_sieve_detail {
struct Sample {
	std::size_t skip, stride;
	std::size_t &count;
	std::vector<std::size_t> &values;
	void operator()(std::size_t p) {
		if (skip) --skip;
		else values.push_back(p), skip = stride - 1;
		++count;
	}
	template<class At> void word(std::uint64_t word, At at) {
		unsigned remaining = std::popcount(word);
		count += remaining;
		if (skip >= remaining) { skip -= remaining; return; }
		do {
			const unsigned rank = unsigned(skip);
#if defined(__BMI2__) && defined(__x86_64__)
			word &= -_pdep_u64(std::uint64_t(1) << rank, word);
#else
			for (unsigned i = 0; i < rank; ++i) word &= word - 1;
#endif
			const unsigned bit = std::countr_zero(word);
			values.push_back(at(bit));
			word &= word - 1;
			remaining -= rank + 1;
			skip = stride - 1;
		} while (skip < remaining);
		skip -= remaining;
	}
};
template<class F> inline constexpr bool sampled = std::is_same_v<F, Sample>;
inline std::size_t estimate(std::size_t n) {
	return n < 1024 ? n / 2 : std::size_t(double(n) / (std::log(double(n)) - 1.1));
}
}

inline std::vector<std::size_t> prime_sieve(std::size_t n);

template<class F> void for_each_prime(std::size_t n, F emit) {
	if (n <= 2) return;
	emit(std::size_t(2));
	if (n <= 65537) {
		const std::size_t size = n / 2;
		std::vector<std::uint8_t> prime(size, 1);
		prime[0] = 0;
		for (std::size_t p = 3; p <= (n - 1) / p; p += 2) {
			if (!prime[p / 2]) continue;
			for (std::size_t j = p * p / 2; j < size; j += p) prime[j] = 0;
		}
		std::size_t i = 0;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
		for (; i + 8 <= size; i += 8) {
			std::uint64_t word;
			std::memcpy(&word, prime.data() + i, sizeof(word));
			if constexpr (prime_sieve_detail::sampled<F>) emit.word(word, [&](unsigned bit) { return 2 * (i + bit / 8) + 1; });
			else {
				while (word) {
					emit(2 * (i + (std::countr_zero(word) >> 3)) + 1);
					word &= word - 1;
				}
			}
		}
#endif
		for (; i < size; ++i) if (prime[i]) emit(2 * i + 1);
		return;
	}
	emit(3), emit(5);
	constexpr std::array<unsigned, 8> residues{1, 7, 11, 13, 17, 19, 23, 29};
	constexpr auto index = [&] {
		std::array<unsigned, 30> index{};
		for (unsigned i = 0; i < 8; ++i) index[residues[i]] = i;
		return index;
	}();
	constexpr std::size_t period = 7 * 11 * 13;
	static const auto pattern = [&] {
		std::array<std::uint8_t, period> pattern{};
		for (std::size_t i = 0; i < period; ++i)
			for (unsigned d = 0; d < 8; ++d) {
				const auto x = 30 * i + residues[d];
				pattern[i] |= std::uint8_t(bool(x % 7 && x % 11 && x % 13) << d);
			}
		return pattern;
	}();
	std::size_t root = std::sqrt(static_cast<long double>(n - 1));
	while (root > (n - 1) / root) --root;
	while (root + 1 <= (n - 1) / (root + 1)) ++root;
	const std::size_t blocks = (root + period - 1) / period;
	const std::size_t carry = blocks * period;
	const std::size_t block_size = std::max<std::size_t>(4, (blocks + 7) / 8) * 8 * period;
	const auto primes = prime_sieve(root + 1);
	struct State {
		std::size_t p, next;
		std::array<std::uint32_t, 8> offset;
	};
	std::vector<State> state;
	state.reserve(primes.size());
	for (const auto p : primes) {
		if (p < 17) continue;
		State current;
		current.p = p;
		current.next = p * p / 30;
		for (auto r : residues) {
			const auto x = p * p % 30 + p * ((r + 30 - p % 30) % 30);
			current.offset[index[x % 30]] = x / 30;
		}
		state.push_back(current);
	}
	const std::size_t size = (n - 1) / 30 + 1;
	std::vector<std::uint8_t> prime(std::min(block_size, size) + carry);
	constexpr auto offsets = [&] {
		std::array<unsigned, 64> offsets{};
		for (unsigned i = 0; i < 64; ++i) offsets[i] = 30 * (i / 8) + residues[i % 8];
		return offsets;
	}();
	for (std::size_t base = 0; base < size;) {
		const std::size_t length = std::min(block_size, size - base);
		if (base) std::copy_n(prime.data() + block_size, carry, prime.data());
		for (std::size_t i = base ? carry : 0; i < length + carry; i += period)
			std::copy_n(pattern.data(), std::min(period, length + carry - i), prime.data() + i);
		if (base == 0) {
			prime[0] &= ~1u;
			prime[0] |= (1u << 1) | (1u << 2) | (1u << 3);
		}
		for (auto &current : state) {
			const auto p = current.p;
			const auto offset = current.offset;
			std::size_t j = current.next;
			for (; j < length; j += p) {
				auto *ptr = prime.data() + j;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 8
#endif
				for (unsigned d = 0; d < 8; ++d) ptr[offset[d]] &= ~(1u << d);
			}
			current.next = j - length;
		}
		if (base + length == size) {
			const auto remaining = n - 30 * (size - 1);
			for (unsigned d = 0; d < 8; ++d) if (residues[d] >= remaining) prime[length - 1] &= ~(1u << d);
		}
		std::fill(prime.begin() + length, prime.begin() + ((length + 7) / 8 * 8), 0);
		for (std::size_t i = 0; i < length; i += 8) {
			std::uint64_t word = 0;
			std::memcpy(&word, prime.data() + i, sizeof(word));
			if constexpr (std::endian::native == std::endian::big) word = std::byteswap(word);
			else if constexpr (std::endian::native != std::endian::little) {
				word = 0;
				for (unsigned d = 0; d < 8; ++d) word |= std::uint64_t(prime[i + d]) << (8 * d);
			}
			if constexpr (prime_sieve_detail::sampled<F>) emit.word(word, [&](unsigned bit) { return 30 * (base + i) + offsets[bit]; });
			else {
				while (word) {
					const auto x = 30 * (base + i) + offsets[std::countr_zero(word)];
					emit(x);
					word &= word - 1;
				}
			}
		}
		base += length;
	}
}

inline std::vector<std::size_t> prime_sieve(std::size_t n) {
	std::vector<std::size_t> result;
	if (n >= 1024) result.reserve(prime_sieve_detail::estimate(n));
	for_each_prime(n, [&](std::size_t p) { result.push_back(p); });
	return result;
}

inline std::pair<std::size_t, std::vector<std::size_t>> prime_sieve_sample(std::size_t n, std::size_t stride, std::size_t offset = 0) {
	assert(stride > 0);
	std::pair<std::size_t, std::vector<std::size_t>> result;
	if (n <= 2) return result;
	if (offset < stride) result.second.reserve(prime_sieve_detail::estimate(n) / stride);
	if (stride <= 4) {
		std::size_t skip = offset;
		for_each_prime(n, [&](std::size_t p) {
			if (skip) --skip;
			else result.second.push_back(p), skip = stride - 1;
			++result.first;
		});
		return result;
	}
	for_each_prime(n, prime_sieve_detail::Sample{offset, stride, result.first, result.second});
	return result;
}

#endif
