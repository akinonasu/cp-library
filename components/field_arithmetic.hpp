#ifndef FIELD_ARITHMETIC_HPP
#define FIELD_ARITHMETIC_HPP

#include "simd_capabilities.hpp"
#include "field_base.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "assert.hpp"
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <utility>
#if CP_GNU_X86
#include <immintrin.h>
#endif

namespace field_detail {
template <class T, class = void>
struct SmallModint : std::false_type {};

template <class T>
struct SmallModint<T, std::void_t<decltype(std::integral_constant<std::uint32_t, T::mod()>{}),
	decltype(std::declval<T>().val()), decltype(T::raw(std::uint32_t{}))>>
	: std::bool_constant<(T::mod() > 1 && T::mod() < (std::uint32_t(1) << 31))
		&& std::is_convertible_v<decltype(std::declval<T>().val()), std::uint32_t>
		&& std::is_same_v<decltype(T::raw(std::uint32_t{})), T>> {};

template <class T>
inline constexpr bool small_modint = SmallModint<T>::value;

inline bool avx2() {
#if CP_GNU_X86 && !defined(FIELD_DISABLE_AVX2) && !defined(MATRIX_DISABLE_AVX2)
	static const bool enabled = __builtin_cpu_supports("avx2");
	return enabled;
#else
	return false;
#endif
}

template <class T>
struct ModularField {
	using V = std::uint32_t;
	static constexpr V mod = T::mod();
	static V add(V a, V b) { V c = a + b; return c < mod ? c : c - mod; }
	static V mul(V a, V b) { return std::uint64_t(a) * b % mod; }
	static V neg(V a) { return a ? mod - a : 0; }
	static V dot(const V *a, const V *b, int n) {
		constexpr int step = mod <= (V(1) << 30) ? 16 : 4;
		std::uint64_t sum = 0;
		for (int i = 0; i < n; i += step) {
			for (int j = i; j < std::min(n, i + step); ++j) sum += std::uint64_t(a[j]) * b[j];
			sum %= mod;
		}
		return sum;
	}
	static V inv(V a) {
		if constexpr (mod % 2 == 0) return (T(1) / T::raw(a)).val();
		static constexpr auto inverse = [] {
			std::array<V, 64> p{1};
			for (int i = 1; i < 64; ++i) p[i] = (p[i - 1] + (p[i - 1] & 1 ? mod : 0)) / 2;
			return p;
		}();
		assert(a);
		int s = std::countr_zero(a);
		V u = a >> s, v = mod, x = 1, y = 0;
		while (u != v) {
			int d = int(u) - int(v), k = std::countr_zero(V(d));
			if (u < v) std::swap(x, y), v = u;
			x -= y;
			y <<= k;
			u = std::abs(d) >> k;
			s += k;
		}
		assert(u == 1);
		return mul(x >> 31 ? x + mod : x, inverse[s]);
	}
	static bool zero(V a, long double) { return !a; }
	static bool better(V, V) { return false; }
	static V product(V a, V x, V q) {
		V r = a * x - V((std::uint64_t(a) * q) >> 32) * mod;
		return r < mod ? r : r - mod;
	}
#if CP_GNU_X86
	template <class Q> [[gnu::always_inline]] static void wide_mul(Q &r, const Q &a, const Q &b) {
#if CP_GCC_X86
		asm("vpmuludq {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(a), "vm"(b));
#else
		r = (a & UINT32_MAX) * (b & UINT32_MAX);
#endif
	}
	template <class D> [[gnu::always_inline]] static void reduce(D &r, V m) {
#if CP_GCC_X86
		asm("vpminud {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(r), "vm"(r - m));
#else
		r = r < r - m ? r : r - m;
#endif
	}
	template <class X>
	[[gnu::always_inline]] static void product_vector(X &a, V x, V q) {
		typedef V D __attribute__((vector_size(sizeof(X))));
		typedef std::uint64_t Q __attribute__((vector_size(sizeof(X))));
		Q even, odd, v = Q(D{} + q);
		wide_mul(even, Q(a), v);
		wide_mul(odd, Q(a) >> 32, v);
		D high = (D(Q{} + UINT32_MAX) ? D(even >> 32) : D(odd));
		D r = D(a) * x - high * mod;
		reduce(r, mod);
		a = X(r);
	}
	template <class X, bool add_to>
	[[gnu::always_inline]] static int apply_vectors(V *a, const V *b, int n, V x, V q) {
		constexpr int width = sizeof(X) / sizeof(V);
		typedef V D __attribute__((vector_size(sizeof(X))));
		int i = 0;
		for (; i + width <= n; i += width) {
			X y;
			__builtin_memcpy(&y, b + i, sizeof(y));
			product_vector(y, x, q);
			if constexpr (add_to) {
				D t;
				__builtin_memcpy(&t, a + i, sizeof(t));
				t += D(y);
				reduce(t, mod);
				y = X(t);
			}
			__builtin_memcpy(a + i, &y, sizeof(y));
		}
		return i;
	}
#if CP_LIBRARY_AVX512
	template <bool add_to>
	[[gnu::target("avx512f")]] static int apply16(V *a, const V *b, int n, V x, V q) {
		return apply_vectors<__m512i, add_to>(a, b, n, x, q);
	}
#endif
	template <bool add_to>
	[[gnu::target("avx2")]] static int apply8(V *a, const V *b, int n, V x, V q) {
		return apply_vectors<__m256i, add_to>(a, b, n, x, q);
	}
#endif
	template <bool add_to>
	static void apply(V *a, const V *b, int n, V x) {
		V q = (std::uint64_t(x) << 32) / mod;
		int i = 0;
#if CP_GNU_X86
#if CP_LIBRARY_AVX512
		if (n >= 64 && avx2() && __builtin_cpu_supports("avx512f")) i = apply16<add_to>(a, b, n, x, q);
		else
#endif
		if (n >= 16 && avx2()) i = apply8<add_to>(a, b, n, x, q);
#endif
		for (; i < n; ++i) {
			V r = product(b[i], x, q);
			if constexpr (add_to) a[i] = add(a[i], r);
			else a[i] = r;
		}
	}
	static void scale(V *a, int n, V x) { apply<false>(a, a, n, x); }
	static void axpy(V *a, const V *b, int n, V x) { apply<true>(a, b, n, x); }
};

}

#endif
