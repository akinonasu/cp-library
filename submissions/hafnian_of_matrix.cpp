#line 1 "test/hafnian_of_matrix.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/hafnian_of_matrix"
#line 1 "math/hafnian.hpp"



#line 1 "components/square_matrix_view.hpp"



#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 5 "components/square_matrix_view.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace mint_detail { struct Mint; }

namespace matrix_detail {
template <class T>
struct LinearCombination {
	T x, y;
	LinearCombination(T a, T b) : x(a), y(b) {
		if constexpr (std::is_same_v<T, mint_detail::Mint>) {
			if (x.v >= T::mod()) x.v -= T::mod();
			if (y.v >= T::mod()) y.v -= T::mod();
		}
	}
	T operator()(T a, T b) const {
		if constexpr (std::is_same_v<T, mint_detail::Mint>)
			return T::word(T::reduce(std::uint64_t(x.v) * a.v + std::uint64_t(y.v) * b.v));
		else return x * a + y * b;
	}
};

template <class M>
using entry_type = std::remove_cvref_t<decltype(std::declval<const M &>()[0][0])>;

template <class M>
int square_order(const M &a) {
	if constexpr (requires { a.rows(); a.cols(); }) {
		assert(a.rows() == a.cols());
		return a.rows();
	} else {
		assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
#ifndef NDEBUG
		for (const auto &row : a) assert(row.size() == a.size());
#endif
		return int(a.size());
	}
}
}


#line 1 "fps/set_power_series.hpp"



#line 1 "convolution/subset_convolution.hpp"



#include <algorithm>
#include <bit>
#line 7 "convolution/subset_convolution.hpp"
#include <vector>
#line 1 "components/subset_convolution_modular.hpp"



#line 11 "components/subset_convolution_modular.hpp"
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace subset_convolution_detail {
template <class T, class = void>
struct SmallModint : std::false_type {};

template <class T>
struct SmallModint<T, std::void_t<decltype(std::integral_constant<std::uint32_t, T::mod()>{}),
	decltype(std::declval<const T &>().val()), decltype(T::raw(std::uint32_t{}))>>
	: std::bool_constant<(T::mod() > 1 && T::mod() < (std::uint32_t(1) << 30) && (T::mod() & 1))
		&& std::is_convertible_v<decltype(std::declval<const T &>().val()), std::uint32_t>
		&& std::is_same_v<decltype(T::raw(std::uint32_t{})), T>> {};

inline bool avx2() {
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__)) && !defined(SUBSET_CONVOLUTION_DISABLE_AVX2)
	static const bool enabled = __builtin_cpu_supports("avx2");
	return enabled;
#else
	return false;
#endif
}

#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
template <std::uint32_t mod, int Ranks = 20>
struct Modular {
	static_assert(Ranks >= 8 && Ranks <= 20 && Ranks % 4 == 0);
	using V = std::uint32_t;
	static V add(V a, V b) { V c = a + b; return c < mod ? c : c - mod; }
	static V sub(V a, V b) { return a >= b ? a - b : a + mod - b; }
	static constexpr int width = Ranks;
	__attribute__((target("avx2"))) static void transform(V *a, int n) {
		const __m256i p = _mm256_set1_epi32(mod);
		if (n >= 128) {
			int q = n / 4;
			for (int i = 0; i < q; ++i) {
				for (int rank = 0; rank + 7 < width; rank += 8) {
					auto *p0 = reinterpret_cast<__m256i *>(a + std::size_t(i) * width + rank);
					auto *p1 = reinterpret_cast<__m256i *>(a + std::size_t(i + q) * width + rank);
					auto *p2 = reinterpret_cast<__m256i *>(a + std::size_t(i + q * 2) * width + rank);
					auto *p3 = reinterpret_cast<__m256i *>(a + std::size_t(i + q * 3) * width + rank);
					__m256i x0 = _mm256_loadu_si256(p0), x1 = _mm256_loadu_si256(p1), x2 = _mm256_loadu_si256(p2), x3 = _mm256_loadu_si256(p3);
					__m256i u = _mm256_add_epi32(x0, x2), v = _mm256_add_epi32(_mm256_sub_epi32(x0, x2), p);
					x0 = _mm256_min_epu32(u, _mm256_sub_epi32(u, p));
					x2 = _mm256_min_epu32(v, _mm256_sub_epi32(v, p));
					u = _mm256_add_epi32(x1, x3);
					v = _mm256_add_epi32(_mm256_sub_epi32(x1, x3), p);
					x1 = _mm256_min_epu32(u, _mm256_sub_epi32(u, p));
					x3 = _mm256_min_epu32(v, _mm256_sub_epi32(v, p));
					u = _mm256_add_epi32(x0, x1);
					v = _mm256_add_epi32(_mm256_sub_epi32(x0, x1), p);
					x0 = _mm256_min_epu32(u, _mm256_sub_epi32(u, p));
					x1 = _mm256_min_epu32(v, _mm256_sub_epi32(v, p));
					u = _mm256_add_epi32(x2, x3);
					v = _mm256_add_epi32(_mm256_sub_epi32(x2, x3), p);
					x2 = _mm256_min_epu32(u, _mm256_sub_epi32(u, p));
					x3 = _mm256_min_epu32(v, _mm256_sub_epi32(v, p));
					_mm256_storeu_si256(p0, x0);
					_mm256_storeu_si256(p1, x1);
					_mm256_storeu_si256(p2, x2);
					_mm256_storeu_si256(p3, x3);
				}
				if constexpr (width % 8) {
					constexpr int rank = width - 4;
					const __m128i p4 = _mm_set1_epi32(mod);
					auto *p0 = reinterpret_cast<__m128i *>(a + std::size_t(i) * width + rank);
					auto *p1 = reinterpret_cast<__m128i *>(a + std::size_t(i + q) * width + rank);
					auto *p2 = reinterpret_cast<__m128i *>(a + std::size_t(i + q * 2) * width + rank);
					auto *p3 = reinterpret_cast<__m128i *>(a + std::size_t(i + q * 3) * width + rank);
					__m128i x0 = _mm_loadu_si128(p0), x1 = _mm_loadu_si128(p1), x2 = _mm_loadu_si128(p2), x3 = _mm_loadu_si128(p3);
					__m128i u = _mm_add_epi32(x0, x2), v = _mm_add_epi32(_mm_sub_epi32(x0, x2), p4);
					x0 = _mm_min_epu32(u, _mm_sub_epi32(u, p4));
					x2 = _mm_min_epu32(v, _mm_sub_epi32(v, p4));
					u = _mm_add_epi32(x1, x3);
					v = _mm_add_epi32(_mm_sub_epi32(x1, x3), p4);
					x1 = _mm_min_epu32(u, _mm_sub_epi32(u, p4));
					x3 = _mm_min_epu32(v, _mm_sub_epi32(v, p4));
					u = _mm_add_epi32(x0, x1);
					v = _mm_add_epi32(_mm_sub_epi32(x0, x1), p4);
					x0 = _mm_min_epu32(u, _mm_sub_epi32(u, p4));
					x1 = _mm_min_epu32(v, _mm_sub_epi32(v, p4));
					u = _mm_add_epi32(x2, x3);
					v = _mm_add_epi32(_mm_sub_epi32(x2, x3), p4);
					x2 = _mm_min_epu32(u, _mm_sub_epi32(u, p4));
					x3 = _mm_min_epu32(v, _mm_sub_epi32(v, p4));
					_mm_storeu_si128(p0, x0);
					_mm_storeu_si128(p1, x1);
					_mm_storeu_si128(p2, x2);
					_mm_storeu_si128(p3, x3);
				}
			}
			for (int i = 0; i < 4; ++i) transform(a + std::size_t(i) * q * width, q);
			return;
		}
		for (int half = 1; half < n; half *= 2)
			for (int start = 0; start < n; start += 2 * half)
				for (int j = 0; j < half; ++j) {
					for (int rank = 0; rank + 7 < width; rank += 8) {
						auto *left = reinterpret_cast<__m256i *>(a + std::size_t(start + j) * width + rank);
						auto *right = reinterpret_cast<__m256i *>(a + std::size_t(start + half + j) * width + rank);
						__m256i x = _mm256_loadu_si256(left), y = _mm256_loadu_si256(right);
						__m256i u = _mm256_add_epi32(x, y), v = _mm256_add_epi32(_mm256_sub_epi32(x, y), p);
						_mm256_storeu_si256(left, _mm256_min_epu32(u, _mm256_sub_epi32(u, p)));
						_mm256_storeu_si256(right, _mm256_min_epu32(v, _mm256_sub_epi32(v, p)));
					}
					if constexpr (width % 8) {
						constexpr int rank = width - 4;
						const __m128i p4 = _mm_set1_epi32(mod);
						auto *left = reinterpret_cast<__m128i *>(a + std::size_t(start + j) * width + rank);
						auto *right = reinterpret_cast<__m128i *>(a + std::size_t(start + half + j) * width + rank);
						__m128i x = _mm_loadu_si128(left), y = _mm_loadu_si128(right);
						__m128i u = _mm_add_epi32(x, y), v = _mm_add_epi32(_mm_sub_epi32(x, y), p4);
						_mm_storeu_si128(left, _mm_min_epu32(u, _mm_sub_epi32(u, p4)));
						_mm_storeu_si128(right, _mm_min_epu32(v, _mm_sub_epi32(v, p4)));
					}
				}
	}
	static constexpr V inverse = [] {
		V x = 1;
		for (int i = 0; i < 5; ++i) x *= 2 - mod * x;
		return V(0) - x;
	}();
	__attribute__((target("avx2"))) static __m256i reduce(__m256i x) {
		const __m256i p = _mm256_set1_epi64x(mod), inv = _mm256_set1_epi64x(inverse);
		__m256i q = _mm256_mul_epu32(x, inv);
		x = _mm256_srli_epi64(_mm256_add_epi64(x, _mm256_mul_epu32(q, p)), 32);
		x = _mm256_min_epu32(x, _mm256_sub_epi64(x, p));
		return _mm256_min_epu32(x, _mm256_sub_epi64(x, p));
	}
	__attribute__((target("avx2"))) static void product(V *a, const V *b, int n) {
		constexpr V r2 = V((~std::uint64_t(0) % mod + 1) % mod);
		const __m256i p = _mm256_set1_epi64x(mod), scale = _mm256_set1_epi64x(r2);
		for (int pos = 0; pos < n; pos += 4) {
			__m256i x[Ranks], y[Ranks], out[Ranks];
			for (int rank = 0; rank < Ranks; rank += 4) {
				for (int side = 0; side < 2; ++side) {
					const V *v = (side ? b : a) + std::size_t(pos) * width + rank;
					__m128i a0 = _mm_loadu_si128(reinterpret_cast<const __m128i *>(v));
					__m128i a1 = _mm_loadu_si128(reinterpret_cast<const __m128i *>(v + width));
					__m128i a2 = _mm_loadu_si128(reinterpret_cast<const __m128i *>(v + width * 2));
					__m128i a3 = _mm_loadu_si128(reinterpret_cast<const __m128i *>(v + width * 3));
					__m128i u = _mm_unpacklo_epi32(a0, a1), v0 = _mm_unpackhi_epi32(a0, a1), w = _mm_unpacklo_epi32(a2, a3), z = _mm_unpackhi_epi32(a2, a3);
					auto *dest = side ? y : x;
					dest[rank] = _mm256_cvtepu32_epi64(_mm_unpacklo_epi64(u, w));
					dest[rank + 1] = _mm256_cvtepu32_epi64(_mm_unpackhi_epi64(u, w));
					dest[rank + 2] = _mm256_cvtepu32_epi64(_mm_unpacklo_epi64(v0, z));
					dest[rank + 3] = _mm256_cvtepu32_epi64(_mm_unpackhi_epi64(v0, z));
				}
			}
			out[0] = _mm256_setzero_si256();
#pragma GCC unroll 20
			for (int rank = 1; rank < Ranks; ++rank) {
				__m256i value = _mm256_setzero_si256();
				for (int first = 0; first < rank; first += 8) {
					__m256i sum = _mm256_setzero_si256();
					for (int i = first; i < std::min(rank, first + 8); ++i)
						sum = _mm256_add_epi64(sum, _mm256_mul_epu32(x[i], y[rank - i - 1]));
					value = _mm256_add_epi64(value, reduce(sum));
					value = _mm256_min_epu32(value, _mm256_sub_epi64(value, p));
				}
				out[rank] = reduce(_mm256_mul_epu32(value, scale));
			}
			for (int rank = 0; rank < Ranks; rank += 4) {
				__m128i z[4];
				for (int j = 0; j < 4; ++j) z[j] = _mm256_castsi256_si128(_mm256_permutevar8x32_epi32(out[rank + j], _mm256_setr_epi32(0, 2, 4, 6, 0, 2, 4, 6)));
				__m128i u = _mm_unpacklo_epi32(z[0], z[1]), v = _mm_unpackhi_epi32(z[0], z[1]), w = _mm_unpacklo_epi32(z[2], z[3]), zz = _mm_unpackhi_epi32(z[2], z[3]);
				V *dest = a + std::size_t(pos) * width + rank;
				_mm_storeu_si128(reinterpret_cast<__m128i *>(dest), _mm_unpacklo_epi64(u, w));
				_mm_storeu_si128(reinterpret_cast<__m128i *>(dest + width), _mm_unpackhi_epi64(u, w));
				_mm_storeu_si128(reinterpret_cast<__m128i *>(dest + width * 2), _mm_unpacklo_epi64(v, zz));
				_mm_storeu_si128(reinterpret_cast<__m128i *>(dest + width * 3), _mm_unpackhi_epi64(v, zz));
			}
		}
	}
	template <class T>
	__attribute__((target("avx2"))) static std::vector<T> convolution(const std::vector<T> &a, const std::vector<T> &b, int n) {
		int levels = std::bit_width(unsigned(n)) - 1;
		int bottom = n >> (std::min(levels - 3, 2) + 1);
		std::vector<V> x(std::size_t(bottom) * width), y(x.size()), counts(2 * bottom), result(n);
		std::vector<V> aa(n), bb(n);
		for (int i = 0; i < int(a.size()); ++i) aa[i] = a[i].val();
		for (int i = 0; i < int(b.size()); ++i) bb[i] = b[i].val();
		for (int i = 1; i < 2 * bottom; ++i) counts[i] = std::popcount(unsigned(i));
		for (int top = 0; top < n / 2; top += bottom) {
			std::fill(x.begin(), x.end(), 0);
			std::fill(y.begin(), y.end(), 0);
			for (int start = 0; start < n; start += 2 * bottom) {
				bool negative = std::popcount(unsigned((start >> 1) & top)) & 1;
				int count = std::popcount(unsigned(start)) - 1;
				for (int mask = start == 0; mask < 2 * bottom; ++mask) {
					std::size_t index = std::size_t(mask >> 1) * width + count + counts[mask];
					if (negative) x[index] = sub(x[index], aa[start + mask]), y[index] = sub(y[index], bb[start + mask]);
					else x[index] = add(x[index], aa[start + mask]), y[index] = add(y[index], bb[start + mask]);
				}
			}
			transform(x.data(), bottom);
			transform(y.data(), bottom);
			product(x.data(), y.data(), bottom);
			transform(x.data(), bottom);
			for (int start = 0; start < n; start += 2 * bottom) {
				bool negative = std::popcount(unsigned((start >> 1) & top)) & 1;
				int count = std::popcount(unsigned(start)) - 1;
				for (int mask = start == 0; mask < 2 * bottom; ++mask) {
					V value = x[std::size_t(mask >> 1) * width + count + counts[mask]];
					result[start + mask] = negative ? sub(result[start + mask], value) : add(result[start + mask], value);
				}
			}
		}
		V scale = 1;
		for (int i = 1; i < levels; ++i) scale = std::uint64_t(scale) * ((mod + 1) / 2) % mod;
		std::vector<T> out(n, T(0));
		out[0] = T::raw(std::uint64_t(aa[0]) * bb[0] % mod);
		for (int i = 1; i < n; ++i) out[i] = T::raw((std::uint64_t(result[i]) * scale + std::uint64_t(aa[i]) * bb[0] + std::uint64_t(aa[0]) * bb[i]) % mod);
		return out;
	}
};
#endif
}

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC pop_options
#endif


#line 1 "components/subset_convolution_interpolation.hpp"



#line 1 "components/fps_workspace.hpp"



#line 7 "components/fps_workspace.hpp"
#include <memory>
#include <new>
#if defined(__linux__)
#include <sys/mman.h>
#endif

namespace fps_detail {

struct FpsWordsDelete {
	void *region = nullptr;
	std::size_t bytes = 0;
	void operator()(unsigned int *p) const {
#if defined(__linux__)
		if (region) {
			munmap(region, bytes);
			return;
		}
#endif
		::operator delete[](p, std::align_val_t(64));
	}
};

using FpsWords = std::unique_ptr<unsigned int[], FpsWordsDelete>;

inline FpsWords allocate_fps_words(std::size_t count) {
#if defined(__linux__) && defined(MADV_HUGEPAGE)
	constexpr std::size_t page = 1 << 21;
	if (count >= page / sizeof(unsigned int) &&
		count <= (std::numeric_limits<std::size_t>::max() - 2 * page) / sizeof(unsigned int)) {
		const std::size_t bytes = (count * sizeof(unsigned int) + page - 1) / page * page;
		void *region = mmap(nullptr, bytes + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (region != MAP_FAILED) {
			const auto address = (reinterpret_cast<std::uintptr_t>(region) + page - 1) & ~(page - 1);
			auto *p = ::new (reinterpret_cast<void *>(address)) unsigned int[count];
			madvise(p, bytes, MADV_HUGEPAGE);
			return FpsWords(p, FpsWordsDelete{region, bytes + page});
		}
	}
#endif
	return FpsWords(new (std::align_val_t(64)) unsigned int[count]);
}

}


#line 7 "components/subset_convolution_interpolation.hpp"
#include <array>
#line 10 "components/subset_convolution_interpolation.hpp"
#include <cstring>
#line 13 "components/subset_convolution_interpolation.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
namespace mint_detail { struct Mint; }

#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")

namespace subset_convolution_detail::interpolation {
using Word = std::uint32_t;
using Wide = std::uint64_t;
using Vec = __m256i;
inline constexpr Word p = 998244353;
static_assert(8 * __uint128_t(p) * p + (Wide(1) << 32) * p <= ~Wide(0));
inline constexpr Word radix = (Wide(1) << 32) % p;
inline constexpr Word r2 = Wide(radix) * radix % p;
inline Vec splat(Word a) { return _mm256_set1_epi32(a); }
inline Vec low(Vec a, Word q = p) { return _mm256_min_epu32(a, _mm256_sub_epi32(a, splat(q))); }
inline Vec subtract(Vec a, Vec b) {
	Vec d = _mm256_sub_epi32(a, b);
	return _mm256_min_epu32(d, _mm256_add_epi32(d, splat(p)));
}

inline Vec adjust(Vec z) {
	return _mm256_add_epi64(z, _mm256_mul_epu32(_mm256_mul_epu32(z, splat(p - 2)), splat(p)));
}
inline Vec reduce_pair(Vec even, Vec odd) {
	return _mm256_blend_epi32(_mm256_srli_epi64(adjust(even), 32), adjust(odd), 0xaa);
}

inline Vec scale(Vec a, Word factor) {
	const Vec w = splat(factor);
	return low(reduce_pair(_mm256_mul_epu32(a, w), _mm256_mul_epu32(_mm256_srli_epi64(a, 32), w)));
}

inline Vec local(Vec a, Vec b) {
	const Vec ax = _mm256_srli_epi64(a, 32);
	const Vec c = _mm256_slli_si256(a, 8), cx = _mm256_srli_epi64(c, 32);
	const Vec b0 = _mm256_permute4x64_epi64(b, 0), b1 = _mm256_permute4x64_epi64(b, 0x55);
	const Vec b2 = _mm256_permute4x64_epi64(b, 0xaa), b3 = _mm256_permute4x64_epi64(b, 0xff);
	const auto pair = [a, c](Vec x, Vec y) __attribute__((target("avx2"))) {
		return _mm256_add_epi64(_mm256_mul_epu32(a, x), _mm256_mul_epu32(c, y));
	};
	const auto cross = [&](Vec x, Vec y) __attribute__((target("avx2"))) {
		return _mm256_add_epi64(pair(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)),
			_mm256_add_epi64(_mm256_mul_epu32(ax, x), _mm256_mul_epu32(cx, y)));
	};
	const Vec eh = pair(b2, b3), oh = cross(b2, b3);
	const Vec e = _mm256_add_epi64(pair(b0, b1), _mm256_permute2x128_si256(eh, eh, 0x08));
	const Vec o = _mm256_add_epi64(cross(b0, b1), _mm256_permute2x128_si256(oh, oh, 0x08));
	return low(low(reduce_pair(e, o), 2 * p));
}

template<bool Undo>
inline Vec update(Vec x, Vec y) {
	if constexpr (Undo) return subtract(x, y);
	else return low(_mm256_add_epi32(x, y));
}

template<bool Undo, int Bits>
inline void stage(Vec *x, int len) {
	constexpr int width = 1 << Bits;
	for (int i = 0; i < len; ++i) {
		Vec a[width];
#pragma GCC unroll 8
		for (int j = 0; j < width; ++j) a[j] = x[i + len * j];
#pragma GCC unroll 3
		for (int k = 1; k < width; k *= 2)
#pragma GCC unroll 8
			for (int j = 1; j < width; ++j)
				if (j & k) a[j] = update<Undo>(a[j], a[j - k]);
#pragma GCC unroll 8
		for (int j = 1; j < width; ++j) x[i + len * j] = a[j];
	}
}

template<bool Undo>
inline void tile(Vec *x, int n) {
	int len = n;
	for (; len >= 8; len /= 8)
		for (int i = 0; i < n; i += len) stage<Undo, 3>(x + i, len / 8);
	if (len == 4) for (int i = 0; i < n; i += 4) stage<Undo, 2>(x + i, 1);
	if (len == 2) for (int i = 0; i < n; i += 2) stage<Undo, 1>(x + i, 1);
}

inline void cover(Vec *x, Vec *y, int n) {
	if (n <= 512) {
		tile<false>(x, n);
		tile<false>(y, n);
		for (int i = 0; i < n; ++i) x[i] = local(x[i], y[i]);
		return tile<true>(x, n);
	}
	const int len = n / 8;
	stage<false, 3>(x, len);
	stage<false, 3>(y, len);
	for (int i = 0; i < n; i += len) cover(x + i, y + i, len);
	stage<true, 3>(x, len);
}

inline constexpr auto reciprocal = [] {
	std::array<Word, 21> a{0, 1};
	for (int i = 2; i <= 20; ++i) a[i] = p - Wide(p / i) * a[p % i] % p;
	return a;
}();
template <bool Inverse>
inline void weights(Word *out, int d, int skip) {
	out[0] = radix;
	int len = 1;
	for (int j = 0; j < d; ++j) if (j != skip) {
		const int diff = skip > j ? skip - j : j - skip;
		Word w = Inverse ? Wide(diff) * reciprocal[skip + 1] % p : Wide(skip + 1) * reciprocal[diff] % p;
		if (skip < j) w = p - w;
		if (len < 8) {
			for (int k = 0; k < len; ++k) out[k + len] = Wide(out[k]) * w % p;
		} else {
			const Word factor = Wide(w) * radix % p;
			for (int k = 0; k < len; k += 8) {
				const Vec a = _mm256_load_si256(reinterpret_cast<const Vec *>(out + k));
				_mm256_store_si256(reinterpret_cast<Vec *>(out + k + len), scale(a, factor));
			}
		}
		len *= 2;
	}
}
template <class T>
class Source {
	static constexpr bool native = std::is_same_v<T, mint_detail::Mint>;
	using Value = std::conditional_t<native, T, Word>;
	std::vector<Value> padded;
	const Value *data;
public:
	Source(const std::vector<T> &v, int n) {
		if constexpr (native) {
			if (int(v.size()) == n) {
				data = v.data();
				return;
			}
			padded = v;
			padded.resize(n, T(0));
		} else {
			padded.resize(n);
			for (int i = 0; i < int(v.size()); ++i) padded[i] = v[i].val();
		}
		data = padded.data();
	}

	Vec operator()(int i) const {
		Vec x;
		std::memcpy(&x, data + 8 * i, sizeof(x));
		return x;
	}
};

template <class T>
std::vector<T> convolution(const std::vector<T> &a, const std::vector<T> &b, int n) {
	const int count = n / 8, d = std::countr_zero(unsigned(count));
	constexpr bool native = std::is_same_v<T, mint_detail::Mint>;
	auto storage = fps_detail::allocate_fps_words(2 * n + count / 2);
	auto *result = reinterpret_cast<Vec *>(storage.get());
	auto *x = result + count, *y = x + count / 2;
	const Source<T> f(a, n), g(b, n);
	for (int i = 0; i < count; ++i) {
		result[i] = low(f(i));
		x[i] = low(g(i));
	}
	cover(result, x, count);
	auto *w = storage.get() + 2 * n;
	for (int bit = 0; bit < d; ++bit) {
		const int step = 1 << bit;
		weights<false>(w, d, bit);
		for (int k = 0; k < count / 2; ++k) {
			const int at = k + step + (k & -step);
			x[k] = scale(f(at), w[k]);
			y[k] = scale(g(at), w[k]);
		}
		cover(x, y, count / 2);
		weights<true>(w, d, bit);
		for (int k = 0; k < count / 2; ++k) {
			const int at = k + step + (k & -step);
			result[at] = subtract(result[at], scale(x[k], w[k]));
		}
	}
	std::vector<T> answer(n, T(0));
	if constexpr (native) {
		static_assert(sizeof(T) == sizeof(Word) && std::is_trivially_copyable_v<T>);
		std::memcpy(static_cast<void *>(answer.data()), result, n * sizeof(Word));
	} else for (int i = 0; i < count; ++i) {
		alignas(32) Word values[8];
		_mm256_store_si256(reinterpret_cast<Vec*>(values), scale(result[i], r2));
		for (int j = 0; j < 8; ++j) answer[8 * i + j] = T::raw(values[j]);
	}
	return answer;
}
}
#pragma GCC pop_options
#endif

#line 10 "convolution/subset_convolution.hpp"

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template <class T>
std::vector<T> subset_convolution(const std::vector<T> &a, const std::vector<T> &b) {
	if (a.empty() || b.empty()) return {};
	std::size_t n = std::bit_ceil(std::max(a.size(), b.size()));
	if (n <= 128) {
		std::vector<T> result(n, T(0));
		for (std::size_t i = 0; i < a.size(); ++i)
			for (std::size_t j = 0; j < b.size(); j = (j + i + 1) & ~i)
				result[i | j] += a[i] * b[j];
		return result;
	}
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
	if constexpr (subset_convolution_detail::SmallModint<T>::value)
		if (n >= 256 && n <= (std::size_t(1) << 20) && subset_convolution_detail::avx2()) {
#if CP_GCC_LINUX64
			if constexpr (T::mod() == 998244353)
				if (n >= (1u << 13)) return subset_convolution_detail::interpolation::convolution(a, b, int(n));
#endif
			if (n <= (std::size_t(1) << 8)) return subset_convolution_detail::Modular<T::mod(), 8>::convolution(a, b, int(n));
			if (n <= (std::size_t(1) << 12)) return subset_convolution_detail::Modular<T::mod(), 12>::convolution(a, b, int(n));
			if (n <= (std::size_t(1) << 16)) return subset_convolution_detail::Modular<T::mod(), 16>::convolution(a, b, int(n));
			return subset_convolution_detail::Modular<T::mod()>::convolution(a, b, int(n));
		}
#endif
	int levels = std::bit_width(n) - 1, width = levels + 1;
	std::vector<T> x(n * width, T(0)), y(n * width, T(0)), result(n, T(0));
	for (std::size_t i = 0; i < a.size(); ++i) x[i * width + std::popcount(i)] = a[i];
	for (std::size_t i = 0; i < b.size(); ++i) y[i * width + std::popcount(i)] = b[i];
	auto zeta = [&](std::size_t first, std::size_t length, std::size_t half) {
		for (; half < length; half *= 2)
			for (std::size_t start = first; start < first + length; start += 2 * half) {
				int low = std::popcount(start);
				for (std::size_t j = start; j < start + half; ++j)
					for (int k = low, end = std::popcount(j); k <= end; ++k) {
						x[(j + half) * width + k] += x[j * width + k];
						y[(j + half) * width + k] += y[j * width + k];
					}
			}
	};
	std::size_t block = std::min<std::size_t>(n, 256);
	for (std::size_t start = 0; start < n; start += block) zeta(start, block, 1);
	zeta(0, n, block);
	for (std::size_t mask = 0; mask < n; ++mask) {
		int count = std::popcount(mask);
		for (int k = std::min(levels, 2 * count); k >= count; --k) {
			T sum(0);
			for (int i = k - count; i <= count; ++i)
				sum += x[mask * width + i] * y[mask * width + k - i];
			x[mask * width + k] = sum;
		}
	}
	auto mobius = [&](std::size_t first, std::size_t length, std::size_t half) {
		for (; half < length; half *= 2)
			for (std::size_t start = first; start < first + length; start += 2 * half) {
				int low = std::popcount(start) + 1, high = levels - std::countr_zero(half);
				for (std::size_t j = start; j < start + half; ++j) {
					int count = std::popcount(j - start);
					for (int k = low + count; k <= high + count; ++k)
						x[(j + half) * width + k] -= x[j * width + k];
				}
			}
	};
	for (std::size_t start = 0; start < n; start += block) mobius(start, block, 1);
	mobius(0, n, block);
	for (std::size_t mask = 0; mask < n; ++mask) result[mask] = x[mask * width + std::popcount(mask)];
	return result;
}

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC pop_options
#endif


#line 11 "fps/set_power_series.hpp"

template <class T>
std::vector<T> sps_exp(const std::vector<T> &s) {
	assert(std::has_single_bit(s.size()) && s[0] == T(0));
	std::vector<T> result{T(1)};
	result.reserve(s.size());
	for (std::size_t m = 1; m < s.size(); m *= 2) {
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		auto high = subset_convolution(result, block);
		result.insert(result.end(), high.begin(), high.end());
	}
	return result;
}

template <class T>
std::vector<T> sps_log(const std::vector<T> &s) {
	assert(std::has_single_bit(s.size()) && s[0] == T(1));
	std::vector<T> result{T(0)}, inverse{T(1)};
	result.reserve(s.size());
	inverse.reserve(s.size() / 2);
	for (std::size_t m = 1; m < s.size(); m *= 2) {
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		auto high = subset_convolution(inverse, block);
		result.insert(result.end(), high.begin(), high.end());
		if (2 * m < s.size()) {
			auto product = subset_convolution(inverse, high);
			for (const auto &x : product) inverse.push_back(T(0) - x);
		}
	}
	return result;
}

template <class T>
std::vector<T> sps_compose(const std::vector<T> &f, const std::vector<T> &s) {
	assert(std::has_single_bit(s.size()));
	if (f.empty()) return std::vector<T>(s.size(), T(0));
	const int n = std::countr_zero(s.size());
	const int d = std::min<std::size_t>(n, f.size() - 1);
	std::vector<T> coeff(d + 1, T(0));
	if (s[0] == T(0)) std::copy_n(f.begin(), d + 1, coeff.begin());
	else for (auto it = f.rbegin(); it != f.rend(); ++it) {
		for (int j = d; j > 0; --j) coeff[j] = coeff[j] * s[0] + coeff[j - 1];
		coeff[0] = coeff[0] * s[0] + *it;
	}
	if (!d) {
		std::vector<T> result(s.size(), T(0));
		result[0] = coeff[0];
		return result;
	}
	T fact(1);
	for (int j = 1; j <= d; ++j) {
		fact = fact * T(j);
		coeff[j] = coeff[j] * fact;
	}
	std::vector<std::vector<T>> derivative(d);
	for (int j = 0; j < d; ++j) {
		derivative[j].reserve(s.size() >> j);
		derivative[j].push_back(coeff[j]);
	}
	for (int bit = 0; bit < n; ++bit) {
		const std::size_t m = std::size_t(1) << bit;
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		for (int j = 0; j < std::min(d, n - bit); ++j) {
			auto &row = derivative[j];
			if (j + 1 == d) {
				for (const auto &x : block) row.push_back(coeff[d] * x);
			} else {
				auto high = subset_convolution(derivative[j + 1], block);
				row.insert(row.end(), high.begin(), high.end());
			}
		}
	}
	return std::move(derivative[0]);
}

template <class T>
std::vector<T> sps_power_projection(const std::vector<T> &s, const std::vector<T> &w, int deg = -1) {
	assert(std::has_single_bit(s.size()) && w.size() == s.size() && deg >= -1);
	const std::size_t count = deg < 0 ? w.size() : std::size_t(deg);
	if (!count) return {};
	if (count == 1) return {w[0]};
	const int n = std::countr_zero(s.size());
	const int d = std::min<std::size_t>(n, count - 1);
	std::vector<T> coeff(d + 1, T(0));
	coeff[0] = w[0];
	std::vector<std::vector<T>> weight(d);
	for (int bit = n - 1; bit >= 0; --bit) {
		const std::size_t m = std::size_t(1) << bit;
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		for (int j = std::min(d, n - bit); j > 0; --j) {
			const auto &prev = j == 1 ? w : weight[j - 1];
			if (j == d) {
				for (std::size_t k = 0; k < m; ++k) coeff[d] += prev[m + k] * block[k];
			} else {
				const std::vector<T> tail(prev.rend() - 2 * m, prev.rend() - m);
				auto high = subset_convolution(tail, block);
				auto &row = weight[j];
				row.resize(m, T(0));
				for (std::size_t k = 0; k < m; ++k) row[k] += high[m - 1 - k];
			}
		}
	}
	T fact(1);
	for (int j = 1; j <= d; ++j) {
		fact = fact * T(j);
		coeff[j] = (j == d ? coeff[d] : weight[j][0]) * fact;
	}
	if (s[0] == T(0)) {
		coeff.resize(count, T(0));
		return coeff;
	}
	std::vector<T> result;
	result.reserve(count);
	for (std::size_t i = 0; i < count; ++i) {
		result.push_back(coeff[0]);
		if (i + 1 == count) break;
		for (int j = 0; j < d; ++j) coeff[j] = coeff[j] * s[0] + coeff[j + 1];
		coeff[d] = coeff[d] * s[0];
	}
	return result;
}


#line 9 "math/hafnian.hpp"

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template <class M>
[[nodiscard]] auto hafnian(const M &a) {
	using T = matrix_detail::entry_type<M>;
	using Mask = std::size_t;
	const int n = matrix_detail::square_order(a);
	if (n & 1) return T(0);
	assert(n / 2 < std::numeric_limits<Mask>::digits);
	assert(!n || (Mask(1) << (n / 2)) <= std::vector<T>().max_size() / n);
	std::vector<T> cycles(Mask(1) << (n / 2), T(0));
	for (int k = 0; k < n; k += 2) {
		const Mask size = Mask(1) << (k / 2);
		T *cycle = cycles.data() + size;
		cycle[0] = a[k][k + 1];
		std::vector<T> path(size * k, T(0));
		for (int i = 0; i < k; ++i) path[(Mask(1) << (i / 2)) * k + i] = a[i ^ 1][k];
		for (Mask mask = 1; mask < size; ++mask) {
			const T *dp = path.data() + mask * k;
			for (Mask from = mask; from; from &= from - 1) {
				const int i = 2 * std::countr_zero(from);
				const matrix_detail::LinearCombination<T> add(dp[i], dp[i + 1]);
				const T *u = a[i].data(), *v = a[i + 1].data();
				cycle[mask] += add(u[k + 1], v[k + 1]);
				for (Mask to = size - 1 - mask; to; to &= to - 1) {
					const int j = 2 * std::countr_zero(to);
					T *next = path.data() + (mask | (to & -to)) * k + j;
					next[0] += add(u[j + 1], v[j + 1]);
					next[1] += add(u[j], v[j]);
				}
			}
		}
	}
	return sps_exp(cycles).back();
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif


#line 1 "test/fixtures/matrix_light_io.hpp"



#line 1 "components/fast_io_bulk.hpp"



#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 14 "components/fast_io.hpp"
#include <stdexcept>
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t capacity = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buffer;
	const char *current = "", *end = current;
	std::string scratch;
	void *mapping = nullptr;
	std::size_t mapped_size = 0;
	bool refill() {
		if (!file) return false;
		std::size_t n = std::fread(buffer.get(), 1, capacity, file);
		current = buffer.get();
		end = current + n;
		return n;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto spaces = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (spaces) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(spaces) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && static_cast<unsigned char>(*p) > ' ') ++p;
		return p;
	}

public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat status;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &status) && S_ISREG(status.st_mode) && status.st_size > offset) {
			mapped_size = status.st_size;
			mapping = mmap(nullptr, mapped_size, PROT_READ, MAP_PRIVATE, fd, 0);
			if (mapping != MAP_FAILED) {
				current = static_cast<const char *>(mapping) + offset;
				end = static_cast<const char *>(mapping) + mapped_size;
				return;
			}
			mapping = nullptr;
		}
#endif
		file = input;
		buffer = std::make_unique_for_overwrite<char[]>(capacity);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (mapping) munmap(mapping, mapped_size);
#endif
	}
	std::string_view token() {
		while (true) {
			while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
			if (current != end) break;
			if (!refill()) return {};
		}
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buffer.get(), std::size_t(current - buffer.get()));
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			while (true) {
				while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
				if (current != end) break;
				if (!refill()) return false;
			}
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && static_cast<unsigned char>(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (static_cast<unsigned char>(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T parsed{};
			auto result = std::from_chars(current, end, parsed);
			if (result.ec == std::errc{} && (result.ptr != end ? static_cast<unsigned char>(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = parsed;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	std::unique_ptr<char[]> buffer = std::make_unique_for_overwrite<char[]>(1 << 16);
	std::size_t capacity = 1 << 16, length = 0;
	char *reserve(std::size_t n) {
		if (n > capacity - length) {
			if (!flush()) throw std::runtime_error("output failed");
			if (n > capacity) {
				std::size_t next = std::max(n, 2 * capacity);
				buffer = std::make_unique_for_overwrite<char[]>(next);
				capacity = next;
			}
		}
		return buffer.get() + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(buffer.get() + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(buffer.get(), buffer.get() + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t magnitude = __uint128_t(value);
		if (value < 0) write('-'), magnitude = 0 - magnitude;
		write(magnitude);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 8 "components/fast_io_bulk.hpp"
#include <span>
#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * kCapacity);
				unsigned *const out[4] = {scratch.get(), scratch.get() + kCapacity, scratch.get() + 2 * kCapacity, scratch.get() + 3 * kCapacity};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 1 "math/matrix_light.hpp"



#define CP_MATRIX_LIGHT_API 1
#line 1 "components/matrix_core.hpp"



#line 1 "components/matrix_base_arithmetic.hpp"



#line 1 "components/field_base.hpp"



#include <cmath>
#line 6 "components/field_base.hpp"

namespace field_detail {
template <class T>
struct Field {
	using V = T;
	static T add(T a, T b) { return a + b; }
	static T mul(T a, T b) { return a * b; }
	static T neg(T a) { return -a; }
	static T inv(T a) { return T(1) / a; }
	static bool zero(T a, long double eps) {
		if constexpr (std::is_floating_point_v<T>) return std::abs(a) <= eps;
		else { (void)eps; return a == T(0); }
	}
	static bool better(T a, T b) {
		if constexpr (std::is_floating_point_v<T>) return std::abs(a) > std::abs(b);
		else { (void)a; (void)b; return false; }
	}
	static T dot(const T *a, const T *b, int n) {
		T result = 0;
		for (int i = 0; i < n; ++i) result += a[i] * b[i];
		return result;
	}
	static void scale(T *a, int n, T x) { for (int i = 0; i < n; ++i) a[i] *= x; }
	static void axpy(T *a, const T *b, int n, T x) { for (int i = 0; i < n; ++i) a[i] += x * b[i]; }
};

}


#line 13 "components/matrix_base_arithmetic.hpp"

namespace mint_detail { struct Mint; }
namespace matrix_detail {
using std::min, std::int64_t, std::size_t, std::vector, std::int32_t, std::uint32_t, std::uint64_t;

template <class T>
inline constexpr bool integer = std::is_integral_v<T> || std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>;

using field_detail::Field;

template <class Ops>
struct Elimination {
	vector<int> pivots;
	typename Ops::V determinant = 1;
};

template <class Ops, bool exact = false>
Elimination<Ops> eliminate(vector<typename Ops::V> &a, int h, int stride, int columns, bool reduced, long double eps) {
	using V = typename Ops::V;
	Elimination<Ops> result;
	result.pivots.reserve(min(h, columns));
	int rank = 0;
	for (int col = 0; col < columns && rank < h; ++col) {
		int p = -1;
		for (int i = rank; i < h; ++i) {
			V x = a[size_t(i) * stride + col];
			if (!Ops::zero(x, eps) && (p < 0 || Ops::better(x, a[size_t(p) * stride + col]))) {
				p = i;
				if constexpr (!std::is_floating_point_v<V>) break;
			}
		}
		if (p < 0) continue;
		V *row = a.data() + size_t(rank) * stride;
		if (p != rank) {
			std::swap_ranges(row, row + stride, a.data() + size_t(p) * stride);
			result.determinant = Ops::neg(result.determinant);
		}
		result.determinant = Ops::mul(result.determinant, row[col]);
		Ops::scale(row + col + 1, stride - col - 1, Ops::inv(row[col]));
		row[col] = V(1);
		for (int i = rank + 1; i < h; ++i) {
			V *dst = a.data() + size_t(i) * stride;
			V x = dst[col];
			if (!Ops::zero(x, eps)) Ops::axpy(dst + col + 1, row + col + 1, stride - col - 1, Ops::neg(x));
			dst[col] = V(0);
		}
		result.pivots.push_back(col);
		++rank;
	}
	bool full = exact && rank == columns;
	if (reduced) for (int k = rank - 1; k >= 0; --k) {
		int col = result.pivots[k], start = full ? columns : col + 1;
		const V *row = a.data() + size_t(k) * stride;
		for (int i = 0; i < k; ++i) {
			V *dst = a.data() + size_t(i) * stride;
			V x = dst[col];
			if (!Ops::zero(x, eps) && (!full || start < stride)) Ops::axpy(dst + start, row + start, stride - start, Ops::neg(x));
			dst[col] = V(0);
		}
	}
	return result;
}

template <class T>
[[gnu::noinline]] T integer_determinant(const vector<T> &a, int n) {
	static_assert(std::numeric_limits<T>::is_signed);
	using W = __int128_t;
	vector<W> work(a.begin(), a.end());
	W previous = 1, sign = 1;
	if (!n) return T(1);
	for (int k = 0; k + 1 < n; ++k) {
		auto row = [&](int i) { return work.data() + size_t(i) * n; };
		int pivot = k;
		while (pivot < n && !row(pivot)[k]) ++pivot;
		if (pivot == n) return T(0);
		auto *top = row(k);
		if (pivot != k) {
			std::swap_ranges(top + k, top + n, row(pivot) + k);
			sign = -sign;
		}
		for (int i = k + 1; i < n; ++i) {
			auto *dst = row(i);
			for (int j = k + 1; j < n; ++j) {
				W value = dst[j] * top[k] - dst[k] * top[j];
				assert(value % previous == 0);
				dst[j] = value / previous;
			}
		}
		previous = top[k];
	}
	W result = sign * work.back();
	assert(result >= std::numeric_limits<T>::lowest() && result <= std::numeric_limits<T>::max());
	return T(result);
}

template <class T>
vector<T> basic_multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
	vector<T> c(size_t(n) * m, T(0));
	if (!m || !inner) return c;
	if constexpr (std::is_same_v<T, mint_detail::Mint>) if (m == 1) {
		for (int i = 0; i < n; ++i) {
			__uint128_t sum = 0;
			for (int k = 0; k < inner; ++k) sum += uint64_t(a[size_t(i) * inner + k].v) * b[k].v;
			c[i] = T::word(T::reduce(sum % T::mod()));
		}
		return c;
	}
	for (int i = 0; i < n; ++i) for (int k = 0; k < inner; ++k) {
		const T &x = a[size_t(i) * inner + k];
		for (int j = 0; j < m; ++j) c[size_t(i) * m + j] += x * b[size_t(k) * m + j];
	}
	return c;
}
}


#line 1 "components/matrix_series.hpp"



#line 6 "components/matrix_series.hpp"

namespace matrix_detail {
template <class M>
M binary_sum(const M &a, std::uint64_t k) {
	if (!k) return M(a.rows());
	M sum = M::identity(a.rows());
	if (k == 1) return sum;
	sum += a;
	if (k == 2) return sum;
	M power = a * a;
	auto bit = std::bit_floor(k) >> 1;
	if (k & bit) {
		sum += power;
		if (bit == 1) return sum;
		power *= a;
	}
	for (bit >>= 1; bit > 1; bit >>= 1) {
		sum += power * sum;
		power *= power;
		if (k & bit) {
			sum += power;
			power *= a;
		}
	}
	if (k & 1) sum += power * (sum + power);
	else sum += power * sum;
	return sum;
}
}


#line 10 "components/matrix_core.hpp"
#include <initializer_list>
#line 12 "components/matrix_core.hpp"
#include <optional>
#line 17 "components/matrix_core.hpp"

template <class T>
struct LinearSolution {
	std::vector<T> particular;
	std::vector<std::vector<T>> basis;
};

namespace matrix_detail {
template <class T>
std::optional<std::pair<T, std::vector<T>>> block_inverse(const std::vector<T> &a, int n, bool adjugate);

template <class T> struct FastMatrixArithmetic;
template <class T> struct PlainMatrixArithmetic;
#ifdef CP_MATRIX_LIGHT_API
template <class T> using DefaultMatrixArithmetic = PlainMatrixArithmetic<T>;
#else
template <class T> using DefaultMatrixArithmetic = FastMatrixArithmetic<T>;
#endif
}

template <class T, class Arithmetic = matrix_detail::DefaultMatrixArithmetic<T>>
class [[nodiscard, gnu::warn_unused]] Matrix {
	static_assert(!std::is_same_v<T, bool>);
	using Vec = std::vector<T>;
	friend std::optional<std::pair<T, Vec>> matrix_detail::block_inverse<T>(const Vec &, int, bool);
	int h = 0, w = 0;
	Vec a;
	Matrix(Vec &&values, int rows, int cols) : h(rows), w(cols), a(std::move(values)) {}
	std::pair<T, std::vector<int>> reduce(int columns, bool reduced, long double eps) {
		assert(eps >= 0);
		return Arithmetic::field(a, [&]<class Ops>(auto &work) {
			auto res = [&] {
				if constexpr (requires { Arithmetic::template eliminate<Ops>(work, h, w, columns, reduced, eps); })
					return Arithmetic::template eliminate<Ops>(work, h, w, columns, reduced, eps);
				else return matrix_detail::eliminate<Ops, Arithmetic::modular>(work, h, w, columns, reduced, eps);
			}();
			return std::pair{T(res.determinant), std::move(res.pivots)};
		});
	}
	static std::vector<Vec> nullspace(const Matrix &r, const std::vector<int> &piv, int vars) {
		std::vector<bool> pivot(vars);
		for (int p : piv) pivot[p] = true;
		std::vector<Vec> basis;
		basis.reserve(vars - piv.size());
		for (int col = 0; col < vars; ++col) if (!pivot[col]) {
			Vec v(vars, T(0));
			v[col] = T{1};
			for (int i = 0; i < int(piv.size()); ++i) v[piv[i]] = -r(i, col);
			basis.push_back(std::move(v));
		}
		return basis;
	}
	Matrix augment() const {
		static_assert(!matrix_detail::integer<T>);
		assert(h == w && w <= std::numeric_limits<int>::max() / 2);
		Matrix work(h, w * 2);
		for (int i = 0; i < h; ++i) {
			std::copy((*this)[i].begin(), (*this)[i].end(), work[i].begin());
			work(i, w + i) = T{1};
		}
		return work;
	}

	template <bool det_only = false>
	std::pair<T, int> summary(long double eps) const {
		assert(eps >= 0);
		if constexpr (requires { Arithmetic::template summary<det_only>(a, h, w); })
			return Arithmetic::template summary<det_only>(a, h, w);
		else if constexpr (requires { Arithmetic::summary(a, h, w); }) return Arithmetic::summary(a, h, w);
		else {
			auto [d, piv] = Matrix(*this).reduce(w, false, eps);
			return {d, int(piv.size())};
		}
	}
	std::pair<Matrix, std::vector<int>> echelon(bool reduced, long double eps) const {
		Matrix work = *this;
		auto piv = work.reduce(w, reduced, eps).second;
		return {std::move(work), std::move(piv)};
	}

  public:
	using value_type = T;
	using Solution = LinearSolution<T>;
	static constexpr long double default_epsilon = std::is_floating_point_v<T> ? 1e-12L : 0;
	Matrix() = default;
	explicit Matrix(int n) : Matrix(n, n) {}
	Matrix(int rows, int columns, T value = T(0)) : h(rows), w(columns) {
		assert(rows >= 0 && columns >= 0);
		a.assign(std::size_t(h) * w, value);
	}
	Matrix(std::initializer_list<std::initializer_list<T>> values) : Matrix(int(values.size()), values.size() ? int(values.begin()->size()) : 0) {
		int i = 0;
		for (const auto &row : values) {
			assert(int(row.size()) == w);
			std::copy(row.begin(), row.end(), (*this)[i++].begin());
		}
	}
	[[nodiscard]] explicit Matrix(const std::vector<Vec> &values) : Matrix(int(values.size()), values.empty() ? 0 : int(values[0].size())) {
		for (int i = 0; i < h; ++i) {
			assert(int(values[i].size()) == w);
			std::copy(values[i].begin(), values[i].end(), (*this)[i].begin());
		}
	}
	Matrix(const Matrix &) = default;
	Matrix &operator=(const Matrix &) = default;
	Matrix(Matrix &&other) noexcept { swap(other); }
	Matrix &operator=(Matrix &&other) noexcept {
		if (this != &other) { Matrix next(std::move(other)); swap(next); }
		return *this;
	}
	void swap(Matrix &other) noexcept { std::swap(h, other.h); std::swap(w, other.w); a.swap(other.a); }
	[[nodiscard]] int rows() const { return h; }
	[[nodiscard]] int cols() const { return w; }
	[[nodiscard]] bool empty() const { return !h || !w; }
	[[nodiscard]] T *data() { return a.data(); }
	[[nodiscard]] const T *data() const { return a.data(); }
	[[nodiscard]] std::span<T> operator[](int i) { assert(0 <= i && i < h); return {w ? a.data() + std::size_t(i) * w : a.data(), std::size_t(w)}; }
	[[nodiscard]] std::span<const T> operator[](int i) const { assert(0 <= i && i < h); return {w ? a.data() + std::size_t(i) * w : a.data(), std::size_t(w)}; }
	[[nodiscard]] T &operator()(int i, int j) { assert(0 <= i && i < h && 0 <= j && j < w); return a[std::size_t(i) * w + j]; }
	[[nodiscard]] const T &operator()(int i, int j) const { assert(0 <= i && i < h && 0 <= j && j < w); return a[std::size_t(i) * w + j]; }
	[[nodiscard]] bool operator==(const Matrix &) const = default;
	static Matrix identity(int n) {
		Matrix res(n);
		for (int i = 0; i < n; ++i) res(i, i) = T{1};
		return res;
	}
	void fill(T value) { std::fill(a.begin(), a.end(), value); }
	Matrix transpose() const {
		Matrix res(w, h);
		for (int i = 0; i < h; i += 32) for (int j = 0; j < w; j += 32)
			for (int x = i; x < std::min(h, i + 32); ++x) for (int y = j; y < std::min(w, j + 32); ++y) res(y, x) = (*this)(x, y);
		return res;
	}
	Matrix submatrix(int row_l, int row_r, int col_l, int col_r) const {
		assert(0 <= row_l && row_l <= row_r && row_r <= h && 0 <= col_l && col_l <= col_r && col_r <= w);
		Matrix res(row_r - row_l, col_r - col_l);
		for (int i = row_l; i < row_r; ++i) std::copy((*this)[i].begin() + col_l, (*this)[i].begin() + col_r, res[i - row_l].begin());
		return res;
	}
	Matrix operator-() const { Matrix res = *this; for (auto &x : res.a) x = -x; return res; }
	Matrix &operator+=(const Matrix &b) { assert(h == b.h && w == b.w); for (std::size_t i = 0; i < a.size(); ++i) a[i] += b.a[i]; return *this; }
	Matrix &operator-=(const Matrix &b) { assert(h == b.h && w == b.w); for (std::size_t i = 0; i < a.size(); ++i) a[i] -= b.a[i]; return *this; }
	Matrix &operator*=(const Matrix &b) { return *this = *this * b; }
	Matrix &operator*=(T x) { for (auto &v : a) v *= x; return *this; }
	Matrix &operator/=(T x) { static_assert(!matrix_detail::integer<T>); assert(x != T(0)); return *this *= T{1} / x; }
	friend Matrix operator+(Matrix a, const Matrix &b) { a += b; return a; }
	friend Matrix operator-(Matrix a, const Matrix &b) { a -= b; return a; }
	friend Matrix operator*(const Matrix &a, const Matrix &b) {
		assert(a.w == b.h);
		return Matrix(Arithmetic::multiply(a.a, b.a, a.h, a.w, b.w), a.h, b.w);
	}
	friend Matrix operator*(Matrix a, T x) { a *= x; return a; }
	friend Matrix operator*(T x, Matrix a) { a *= x; return a; }
	friend Matrix operator/(Matrix a, T x) { a /= x; return a; }
	[[nodiscard]] Vec operator*(const Vec &v) const {
		assert(int(v.size()) == w);
		return Arithmetic::multiply(a, v, h, w, 1);
	}
	Matrix pow(std::uint64_t k) const {
		assert(h == w);
		if (!k) return identity(h);
		if (k == 1) return *this;
		if (auto power = Arithmetic::power(a, h, k)) {
			return Matrix(std::move(*power), h, h);
		}
		Matrix x = *this;
		for (; !(k & 1); k >>= 1) x *= x;
		if (k == 1) return x;
		Matrix res = x;
		for (k >>= 1; k; k >>= 1) {
			x *= x;
			if (k & 1) res *= x;
		}
		return res;
	}
	Matrix pow_sum(std::uint64_t k) const {
		assert(h == w);
		if (auto sum = Arithmetic::power(a, h, k, true)) return Matrix(std::move(*sum), h, h);
		return matrix_detail::binary_sum(*this, k);
	}
	template <class Normalize>
	Matrix pow(std::uint64_t exponent, Normalize normalize) const {
		assert(h == w);
		Matrix res = identity(h), x = *this;
		normalize(res);
		normalize(x);
		while (exponent) {
			if (exponent & 1) {
				res *= x;
				normalize(res);
			}
			exponent >>= 1;
			if (exponent) {
				x *= x;
				normalize(x);
			}
		}
		return res;
	}
	[[nodiscard]] T trace() const { assert(h == w); T res = T(0); for (int i = 0; i < h; ++i) res += (*this)(i, i); return res; }
	[[nodiscard]] T det(long double eps = default_epsilon) const {
		assert(h == w);
		if constexpr (matrix_detail::integer<T>) {
			return matrix_detail::integer_determinant(a, h);
		} else {
			auto [value, r] = summary<true>(eps);
			return r == h ? value : T(0);
		}
	}
	[[nodiscard]] int rank(long double eps = default_epsilon) const { return summary(eps).second; }
	[[nodiscard]] std::pair<Matrix, std::vector<int>> row_echelon(long double eps = default_epsilon) const { return echelon(false, eps); }
	[[nodiscard]] std::pair<Matrix, std::vector<int>> rref(long double eps = default_epsilon) const { return echelon(true, eps); }

	[[nodiscard]] std::optional<Matrix> inverse(long double eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::inverse(a, h, false); }) if (auto fast = Arithmetic::inverse(a, h, false)) {
			if (fast->second.empty()) return std::nullopt;
			return Matrix(std::move(fast->second), h, h);
		}
		auto res = gaussian<false>(eps).second;
		if (res.h != h) return std::nullopt;
		return res;
	}
	[[nodiscard]] std::vector<Vec> kernel(long double eps = default_epsilon) const {
		auto [work, piv] = rref(eps);
		return nullspace(work, piv, w);
	}
	[[nodiscard]] std::optional<LinearSolution<T>> solve(const Vec &b, long double eps = default_epsilon) const {
		assert(int(b.size()) == h && w < std::numeric_limits<int>::max());
		Matrix work(h, w + 1);
		for (int i = 0; i < h; ++i) {
			std::copy((*this)[i].begin(), (*this)[i].end(), work[i].begin());
			work(i, w) = b[i];
		}
		auto piv = work.reduce(w, true, eps).second;
		for (int i = int(piv.size()); i < h; ++i) if (!matrix_detail::Field<T>::zero(work(i, w), eps)) return std::nullopt;
		LinearSolution<T> res{Vec(w, T(0)), nullspace(work, piv, w)};
		for (int i = 0; i < int(piv.size()); ++i) res.particular[piv[i]] = work(i, w);
		return res;
	}
	[[nodiscard]] Vec characteristic_polynomial(long double eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::characteristic(a, h); })
			if (auto res = Arithmetic::characteristic(a, h)) return std::move(*res);
		auto work = a;
		return Arithmetic::field(work, [&]<class Ops>(auto &b) {
			using V = typename Ops::V;
			auto at = [&](int i, int j) -> V& { return b[std::size_t(i) * w + j]; };
			std::vector<V> factors(Arithmetic::modular ? h : 0);
			for (int k = 1; k < h; ++k) {
				int pivot = -1;
				for (int i = k; i < h; ++i) if (!Ops::zero(at(i, k - 1), eps)
					&& (pivot < 0 || Ops::better(at(i, k - 1), at(pivot, k - 1)))) pivot = i;
				if (pivot < 0) continue;
				if (pivot != k) {
					for (int j = 0; j < w; ++j) std::swap(at(k, j), at(pivot, j));
					for (int i = 0; i < h; ++i) std::swap(at(i, k), at(i, pivot));
				}
				V inverse = Ops::inv(at(k, k - 1));
				[[maybe_unused]] bool any = false;
				for (int i = k + 1; i < h; ++i) {
					V factor = Ops::mul(at(i, k - 1), inverse);
					if constexpr (Arithmetic::modular) factors[i] = factor;
					if (Ops::zero(factor, eps)) continue;
					any = true;
					Ops::axpy(b.data() + std::size_t(i) * w + k, b.data() + std::size_t(k) * w + k, w - k, Ops::neg(factor));
					at(i, k - 1) = V(0);
					if constexpr (!Arithmetic::modular)
						for (int j = 0; j < h; ++j) at(j, k) = Ops::add(at(j, k), Ops::mul(factor, at(j, i)));
				}
				if constexpr (Arithmetic::modular) if (any)
					for (int j = 0; j < h; ++j)
						at(j, k) = Ops::add(at(j, k), Ops::dot(&at(j, k) + 1, factors.data() + k + 1, h - k - 1));
			}
			std::vector<std::vector<V>> p(h + 1);
			p[0] = {V(1)};
			for (int n = 1; n <= h; ++n) {
				p[n].assign(n + 1, V(0));
				std::copy(p[n - 1].begin(), p[n - 1].end(), p[n].begin() + 1);
				Ops::axpy(p[n].data(), p[n - 1].data(), n, Ops::neg(at(n - 1, n - 1)));
				V product = 1;
				for (int i = n - 2; i >= 0; --i) {
					product = Ops::mul(product, at(i + 1, i));
					V factor = Ops::mul(product, at(i, n - 1));
					Ops::axpy(p[n].data(), p[i].data(), i + 1, Ops::neg(factor));
				}
			}
			Vec res(h + 1);
			for (int i = 0; i <= h; ++i) res[i] = T(p[h][i]);
			return res;
		});
	}
	Matrix adjugate(long double eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::inverse(a, h, true); }) if (auto fast = Arithmetic::inverse(a, h, true)) {
			return Matrix(std::move(fast->second), h, h);
		}
		return gaussian<true>(eps).second;
	}
  private:
	template <bool Adj>
	std::pair<T, Matrix> gaussian(long double eps) const {
		auto work = augment();
		auto [det, piv] = work.reduce(w, true, eps);
		if (int(piv.size()) == h) {
			auto res = work.submatrix(0, h, w, w * 2);
			if constexpr (Adj) res *= det;
			return {det, std::move(res)};
		}
		if constexpr (!Adj) return {T(0), Matrix()};
		else {
			Matrix res(h);
			if (int(piv.size()) + 1 == h) {
				int col = 0;
				while (col < h - 1 && piv[col] == col) ++col;
				if ((h - 1 - col) & 1) det = -det;
				for (int i = 0; i < h; ++i) {
					T x = i == col ? det : -work(i - (i > col), col) * det;
					for (int j = 0; j < w; ++j) res(i, j) = x * work(h - 1, w + j);
				}
			}
			return {T(0), std::move(res)};
		}
	}
};


#line 6 "math/matrix_light.hpp"

namespace matrix_detail {
template <class T>
struct PlainMatrixArithmetic {
	static constexpr bool modular = false;
	template <class F>
	static auto field(vector<T> &a, F &&f) {
		static_assert(!integer<T>);
		return f.template operator()<Field<T>>(a);
	}
	static vector<T> multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
		if constexpr (std::is_same_v<T, mint_detail::Mint>) if (m >= 8 && inner >= 4) {
			constexpr uint64_t residue = (uint64_t(1) << 32) % T::mod();
			constexpr uint64_t limit = 2 * T::mod() - 1;
			static_assert(4 * limit * limit <= UINT64_MAX - UINT32_MAX * (residue + 1));
			static_assert(residue + 1 < T::mod());
			vector<T> c(size_t(n) * m);
			for (int i = 0; i < n; ++i) for (int j = 0; j < m;) {
				int width = std::min(32, m - j);
				uint64_t sums[32]{};
				for (int k = 0; k < inner;) {
					int end = k + std::min(4, inner - k);
					for (; k < end; ++k) {
						uint64_t x = a[size_t(i) * inner + k].v;
						const T *row = b.data() + size_t(k) * m + j;
						for (int t = 0; t < width; ++t) sums[t] += x * row[t].v;
					}
					for (int t = 0; t < width; ++t) sums[t] = (sums[t] >> 32) * residue + uint32_t(sums[t]);
				}
				for (int t = 0; t < width; ++t) c[size_t(i) * m + j + t] = T::word(T::reduce(sums[t]));
				j += width;
			}
			return c;
		}
		return basic_multiply(a, b, n, inner, m);
	}
	static std::optional<vector<T>> power(const vector<T> &, int, uint64_t, bool = false) { return std::nullopt; }
};
}

template <class T>
using LightMatrix = Matrix<T, matrix_detail::PlainMatrixArithmetic<T>>;


#line 1 "math/mint.hpp"


#line 5 "math/mint.hpp"
#include <istream>
#include <ostream>
#line 8 "math/mint.hpp"

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace mint_detail {
template <class I>
constexpr bool mint_integral = std::is_integral_v<I>
#if defined(__SIZEOF_INT128__)
							   || std::is_same_v<I, __int128> || std::is_same_v<I, unsigned __int128>
#endif
	;
struct [[gnu::warn_unused]] Mint {
	using mint = Mint;
	unsigned v = 0;
	[[nodiscard]] static constexpr unsigned mod() { return 998244353; }
	[[nodiscard, gnu::always_inline]] static unsigned reduce(unsigned long long x) {
		return (x + (unsigned long long)(unsigned(x) * 998244351u) * mod()) >> 32;
	}
	[[gnu::always_inline]] Mint() = default;
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	Mint(I x) {
		long long r = x % (long long)mod();
		if (r < 0) r += mod();
		v = reduce((unsigned long long)r * 932051910);
	}
	[[nodiscard, gnu::always_inline]] static Mint raw(unsigned x) {
		return word(reduce((unsigned long long)x * 932051910));
	}
	[[nodiscard, gnu::always_inline]] static Mint word(unsigned x) {
		Mint a;
		a.v = x;
		return a;
	}
	[[nodiscard, gnu::always_inline]] unsigned val() const {
		unsigned r = reduce(v);
		return r < mod() ? r : r - mod();
	}
	friend std::istream &operator>>(std::istream &is, Mint &x) {
		long long value;
		if (is >> value) x = Mint(value);
		return is;
	}
	friend std::ostream &operator<<(std::ostream &os, const Mint &x) {
		return os << x.val();
	}
	[[gnu::always_inline]] Mint &operator+=(Mint b) {
		v += b.v;
		if (v >= 2 * mod()) v -= 2 * mod();
		return *this;
	}
	[[gnu::always_inline]] Mint &operator-=(Mint b) {
		v -= b.v;
		if (v >> 31) v += 2 * mod();
		return *this;
	}
	[[gnu::always_inline]] Mint &operator*=(Mint b) {
		v = reduce((unsigned long long)v * b.v);
		return *this;
	}
	Mint &operator/=(Mint b) { return *this *= b.inv(); }
	Mint &operator++() { return *this += 1; }
	Mint &operator--() { return *this -= 1; }
	Mint operator++(int) {
		Mint a = *this;
		++*this;
		return a;
	}
	Mint operator--(int) {
		Mint a = *this;
		--*this;
		return a;
	}
	[[nodiscard, gnu::always_inline]] Mint operator+() const { return *this; }
	[[nodiscard, gnu::always_inline]] Mint operator-() const { return word(v ? 2 * mod() - v : 0); }
	[[nodiscard, gnu::always_inline]] Mint operator+(Mint b) const { return Mint(*this) += b; }
	[[nodiscard, gnu::always_inline]] Mint operator-(Mint b) const { return Mint(*this) -= b; }
	[[nodiscard, gnu::always_inline]] Mint operator*(Mint b) const { return Mint(*this) *= b; }
	[[nodiscard]] Mint operator/(Mint b) const { return Mint(*this) /= b; }
	[[nodiscard, gnu::always_inline]] bool operator==(Mint b) const { return (v < mod() ? v : v - mod()) == (b.v < mod() ? b.v : b.v - mod()); }
	[[nodiscard, gnu::always_inline]] bool operator!=(Mint b) const { return !(*this == b); }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator+(I a, Mint b) { return Mint(a) + b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator-(I a, Mint b) { return Mint(a) - b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator*(I a, Mint b) { return Mint(a) * b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator/(I a, Mint b) { return Mint(a) / b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator==(I a, Mint b) { return Mint(a) == b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator!=(I a, Mint b) { return Mint(a) != b; }
	[[nodiscard]] Mint pow(long long n) const {
		if (!n) return 1;
		unsigned long long k = n;
		Mint r(1), a = *this;
		if (n < 0) a = inv(), k = -k;
		for (; k > 1; k >>= 1, a *= a)
			if (k & 1) r *= a;
		return r * a;
	}
	[[nodiscard, gnu::noinline]] Mint inv() const {
		assert(*this != Mint(0));
		Mint a2 = *this * *this, a3 = a2 * *this;
		Mint a7 = a3 * a3 * *this;
		Mint a31 = a7;
		for (int i = 0; i < 2; ++i) a31 *= a31;
		a31 *= a3;
		Mint r = a7;
		for (int i = 0; i < 3; ++i) r *= r;
		r *= a3;
		r *= r;
		for (int j = 0; j < 4; ++j) {
			for (int i = 0; i < 5; ++i) r *= r;
			r *= a31;
		}
		for (int i = 0; i < 3; ++i) r *= r;
		return r * a7;
	}
};
} // namespace mint_detail

using mint = mint_detail::Mint;
using fps_mint = mint;

#if CP_GCC_X86
#pragma GCC pop_options
#endif


#line 7 "test/fixtures/matrix_light_io.hpp"

inline Matrix<mint> read_light_matrix(FastInput &input, int n, int m) {
	Matrix<mint> result(n, m);
	auto *next = result.data();
	read_unsigned_blocks(input, std::size_t(n) * m, [&](const std::uint32_t *values, std::size_t count) {
		for (std::size_t i = 0; i < count; ++i) next[i] = mint::raw(values[i]);
		next += count;
	});
	return result;
}

inline void write_light_matrix(FastOutput &output, const Matrix<mint> &matrix) {
	for (int i = 0; i < matrix.rows(); ++i) for (int j = 0; j < matrix.cols(); ++j) {
		output.write(matrix(i, j).val());
		output.write(j + 1 == matrix.cols() ? '\n' : ' ');
	}
}


#line 4 "test/hafnian_of_matrix.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	out.println(hafnian(read_light_matrix(in, n, n)).val());
}
