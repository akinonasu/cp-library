#ifndef FACTORIAL_MOD_QUERY_HPP
#define FACTORIAL_MOD_QUERY_HPP

#include "../components/barrett32.hpp"
#include "../components/convolution_mod_backend.hpp"
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <vector>

class FactorialMod {
	using U = std::uint32_t;
	using W = std::uint64_t;
	using Values = std::vector<U>;
	Barrett32 prime_;
	U divisor_, step_ = 1;
	Values small_, blocks_;

	static U large_prime(U m) {
		if (!m) throw std::invalid_argument("FactorialMod modulus");
		U p = m;
		for (U i = 2; i <= p / i; i += i == 2 ? 1 : 2)
			while (p % i == 0) p /= i;
		return p > 1024 && p > m / p ? p : 1;
	}
	void build_blocks() {
		const U p = prime_.mod;
		step_ = U(1) << ((std::bit_width(p - 1) + 1) / 2 - 4);
		const U count = (p - 1) / step_;
		Values fac(count, 1), inv(count);
		for (U i = 1; i < count; ++i) fac[i] = prime_.mul(fac[i - 1], i);
		inv.back() = prime_.pow(fac.back(), p - 2);
		for (U i = count - 1; i; --i) inv[i - 1] = prime_.mul(inv[i], i);

		Values values{1, 2};
		auto extend = [&](U length) {
			U d = U(values.size()) - 1;
			Values weights(d + 1), kernel(length - 1);
			for (U i = 0; i <= d; ++i) {
				U w = prime_.mul(values[i], prime_.mul(inv[i], inv[d - i]));
				weights[i] = (d - i) % 2 && w ? p - w : w;
			}
			for (U i = 1; i < length; ++i) kernel[i - 1] = prime_.mul(fac[i - 1], inv[i]);
			auto sums = convolution_mod(weights, kernel, p);
			values.resize(length);
			for (U i = d + 1; i < length; ++i)
				values[i] = prime_.mul(sums[i - 1], prime_.mul(fac[i], inv[i - d - 1]));
		};
		for (U d = 1; d < step_; d *= 2) {
			extend(4 * d + 2);
			for (U i = 0; i <= 2 * d; ++i) values[i] = prime_.mul(values[2 * i], values[2 * i + 1]);
			values.resize(2 * d + 1);
		}
		extend(count);
		blocks_.resize(count + 1);
		blocks_[0] = prime_.pow(divisor_, p - 2);
		for (U i = 0; i < count; ++i) blocks_[i + 1] = prime_.mul(blocks_[i], values[i]);
	}

  public:
	explicit FactorialMod(U modulus) : prime_(large_prime(modulus)), divisor_(modulus / prime_.mod) {
		Barrett32 ring(modulus);
		U value = modulus == 1 ? 0 : 1;
		for (U i = 0; i < divisor_ && value; ++i) {
			small_.push_back(value);
			value = ring.mul(value, i + 1);
		}
		if (prime_.mod > 1) build_blocks();
	}
	U mod() const { return divisor_ * prime_.mod; }
	U fact(W n) const {
		if (n < small_.size()) return small_[n];
		if (n >= prime_.mod || prime_.mod == 1) return 0;
		const U block = U(n) / step_, start = block * step_, length = U(n) - start;
		U a = blocks_[block], b = 1, c = 1, d = 1;
		if (length & 1) a = prime_.mul(a, start + length / 2 + 1);
		if (length >= 2) {
			const W outer = prime_.mul(start + 1, U(n));
			auto pair = [&](U j) {
				W x = outer + j * (length - 1 - j);
				return U(x < prime_.mod ? x : x - prime_.mod);
			};
			U j = 0;
			for (; j + 4 <= length / 2; j += 4) {
				a = prime_.mul(a, pair(j));
				b = prime_.mul(b, pair(j + 1));
				c = prime_.mul(c, pair(j + 2));
				d = prime_.mul(d, pair(j + 3));
			}
			for (; j < length / 2; ++j) a = prime_.mul(a, pair(j));
			a = prime_.mul(prime_.mul(a, b), prime_.mul(c, d));
		}
		return a * divisor_;
	}
	U operator()(W n) const { return fact(n); }
};

#endif
