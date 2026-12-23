#ifndef CP_BIGINT_BINARY_HPP
#define CP_BIGINT_BINARY_HPP

#include "bigint_division.hpp"
#include "convolution_mod_backend.hpp"
#include <algorithm>
#include <bit>
#include "assert.hpp"
#include <cstdint>
#include <stdexcept>
#include <span>
#include <utility>
#include <vector>

namespace bigint_detail::binary {
using Word = std::uint32_t;
using Wide = std::uint64_t;
using Words = std::vector<Word>;
inline constexpr Word bits = 26, base = 1u << bits, mask = base - 1;
inline constexpr std::size_t limit = 1u << 22;

inline void trim(Words &a) {
	while (!a.empty() && a.back() == 0) a.pop_back();
}

inline int compare(const Words &a, const Words &b) {
	if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
	for (auto i = a.size(); i--;)
		if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
	return 0;
}

inline Words schoolbook(const Words &a, const Words &b) {
	assert(b.size() <= 4096 && a.size() >= b.size());
	const auto n = a.size(), m = b.size();
	Words result(n + m);
	if (m == 1) {
		Wide carry = 0;
		for (std::size_t i = 0; i < n; ++i) {
			carry += Wide(a[i]) * b[0];
			result[i] = carry & mask;
			carry >>= bits;
		}
		result[n] = carry;
	} else {
		std::vector<Wide> raw(n + m - 1);
		for (std::size_t j = 0; j < m; ++j) {
			const Wide value = b[j];
			for (std::size_t i = 0; i < n; ++i) raw[i + j] += value * a[i];
		}
		Wide carry = 0;
		for (std::size_t i = 0; i < raw.size(); ++i) {
			carry += raw[i];
			result[i] = carry & mask;
			carry >>= bits;
		}
		result.back() = carry;
	}
	trim(result);
	return result;
}

inline Words ntt_product(const Words &a, const Words &b) {
	constexpr Word p = 167772161, q = 469762049, r = 754974721;
	constexpr Wide pq = Wide(p) * q;
	static_assert(__uint128_t(pq) * r > __uint128_t(1 << 23) * mask * mask);
	if (a.size() + b.size() - 1 > (1u << 24)) throw std::length_error("Big integer product too long");
	auto [x, y, z] = convolution_mod_detail::multiply_three<convolution_mod_detail::FullBackend, p, 3, q, 3, r, 11>(a, b);
	Words result(x.size() + 1);
	Wide carry = 0;
	for (std::size_t i = 0; i < x.size(); ++i) {
		auto [lo, hi] = convolution_mod_detail::reconstruct<p, q, r>(x[i], y[i], z[i]);
		const auto t = lo + carry + Wide(hi) * (pq & mask);
		result[i] = t & mask;
		carry = (t >> bits) + Wide(hi) * (pq >> bits);
	}
	result.back() = carry;
	trim(result);
	return result;
}

#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
inline bool use_fft() {
	return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST;
}

#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")
struct FftProduct {
	const Word n;
	fps_detail::FpsWords storage;

	explicit FftProduct(Word size)
	    : n(std::max(256u, std::bit_ceil(size + 1))),
	      storage(fps_detail::allocate_fps_words((n < 2048 ? 12 : (std::countr_zero(n) % 2 ? 8 : 10)) * n + 64)) {}

	Word *data() const { return storage.get(); }

	std::span<const Word> run(std::span<const Word> a, std::span<const Word> b) const {
		using Kernel = block_division::Division<8192>;
		using fft_product::Buffer;
		static const fft_product::Table table;
		const Word size = a.size() + b.size();
		assert(a.size() >= b.size() && !b.empty() && n > size && n <= fft_product::max_length);
		const bool odd = std::countr_zero(n) % 2;

		const Buffer work{storage.get()}, out = work + 2 * n;
		const block_division::Engine<8192> eng{work, out};
		if (n < 2048) {
			auto temp = work + 4 * n;
			eng.transform<true>(a.data(), a.size(), n, temp);
			eng.transform<false>(b.data(), b.size(), n, temp);
		} else {
			auto *x = reinterpret_cast<unsigned char *>(out.words), *y = x + 4 * n;
			const bool full = a.size() >= n / 2;
			Kernel::split(a.data(), a.size(), x, full ? n : n / 2);
			Kernel::split(b.data(), b.size(), y, n / 2);
			if (odd)
				fft_product::transform<8>(x, y, out, work, n, full, table);
			else
				fft_product::transform<4>(x, y, out, work, n, full, table);
		}
		Word *result = data();
		Wide carry = Kernel::bias;
		for (Word i = 0; i < size; ++i) result[i] = Kernel::digit(eng.value(i), carry);
		Word length = size;
		while (length && !result[length - 1]) --length;
		return {result, length};
	}
};

#pragma GCC pop_options
#endif

inline Words multiply(const Words &a, const Words &b) {
	if (a.empty() || b.empty()) return {};
	if (a.size() < b.size()) return multiply(b, a);
	if (b.size() <= 96) return schoolbook(a, b);
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	if (a.size() + b.size() < fft_product::max_length && use_fft()) {
		FftProduct work(a.size() + b.size());
		auto v = work.run(a, b);
		return {v.begin(), v.end()};
	}
#endif
	return ntt_product(a, b);
}

inline void subtract(Words &a, const Words &b) {
	Word borrow = 0;
	for (std::size_t i = 0; i < b.size() || borrow; ++i) {
		const Word v = a[i] - borrow - (i < b.size() ? b[i] : 0);
		a[i] = v & mask;
		borrow = v >> 31;
	}
	trim(a);
}

inline Words inverse(const Words &d, Word k) {
	const Word n = d.size();
	assert(n >= 2);
	if (k <= 2) {
		const Word h = std::min(n, 4u);
		__uint128_t t = 0;
		for (Word i = n; i > n - h;) t = (t << bits) + d[--i];
		t += n > h;
		__uint128_t u = __uint128_t(1) << (h * bits);
		__uint128_t z = u / t;
		u %= t;
		for (Word j = 0; j < 2 * k; ++j) {
			u <<= bits / 2;
			z = (z << (bits / 2)) + u / t;
			u %= t;
		}
		Words v;
		while (z) {
			v.push_back(z & mask);
			z >>= bits;
		}
		return v;
	}
	const Word r = k / 2 + 1, h = std::min(n, k + 4);
	auto z = inverse(d, r);
	Words u(h + r + 1);
	u.back() = 2;
	subtract(u, multiply(z, Words(d.end() - h, d.end())));
	auto v = multiply(z, u);
	v.erase(v.begin(), v.begin() + (h + 2 * r - k));
	subtract(v, Words{1});
	return v;
}

inline std::pair<Words, Words> divide_generic(Words a, const Words &d) {
	const Word n = d.size();
	if (n == 1) {
		Wide carry = 0;
		for (Word i = a.size(); i--;) {
			Wide t = (carry << bits) | a[i];
			a[i] = t / d[0];
			carry = t % d[0];
		}
		trim(a);
		return {std::move(a), carry ? Words{Word(carry)} : Words{}};
	}
	const Word count = a.size() - n + 1, width = std::min(count, n);
	const Words y = inverse(d, width + 2);
	Words q(count);
	for (Word pos = count; pos;) {
		const Word k = std::min(pos, width);
		pos -= k;
		Words v(a.begin() + pos, a.end());
		trim(v);
		if (compare(v, d) >= 0) {
			auto digit = multiply(Words(v.begin() + (n - 2), v.end()), y);
			if (digit.size() <= width + 4)
				digit.clear();
			else
				digit.erase(digit.begin(), digit.begin() + (width + 4));
			subtract(v, multiply(digit, d));
			if (compare(v, d) >= 0) {
				subtract(v, d);
				std::size_t i = 0;
				while (i < digit.size() && digit[i] == mask) digit[i++] = 0;
				if (i < digit.size())
					++digit[i];
				else
					digit.push_back(1);
			}
			assert(digit.size() <= k && compare(v, d) < 0);
			std::copy(digit.begin(), digit.end(), q.begin() + pos);
		}
		a.resize(pos + v.size());
		std::copy(v.begin(), v.end(), a.begin() + pos);
	}
	trim(q);
	return {std::move(q), std::move(a)};
}

inline std::pair<Words, Words> divide_impl(Words a, const Words &d, [[maybe_unused]] block_division::Workspace *workspace) {
	if (a.size() > limit || d.size() > limit) throw std::length_error("Big integer division too long");
	if (d.empty()) throw std::domain_error("Division by zero");
	if (compare(a, d) < 0) return {{}, std::move(a)};
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	if (d.size() <= (1u << 18) - 2 && use_fft()) return block_division::Division<8192>::divide(std::move(a), d, workspace);
#endif
	return divide_generic(std::move(a), d);
}

inline std::pair<Words, Words> divide(Words a, const Words &d) {
	return divide_impl(std::move(a), d, nullptr);
}
}
#endif
