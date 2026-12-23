#ifndef CP_CONVOLUTION_MOD_2_64_CRT_HPP
#define CP_CONVOLUTION_MOD_2_64_CRT_HPP
#include "ntt_mod_2_64.hpp"
#include "fps_workspace.hpp"
#include <algorithm>
#include "assert.hpp"
#include <cstring>
#include <new>
#include <utility>
#include <vector>

#if CP_GCC_LINUX64
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_u64_detail {
struct Crt {
	std::array<U, 6> place{};
	std::array<W, 5> rec{};
	W bias = 1u << 25;
	constexpr Crt() {
		for (int i = 0; i < 6; ++i) {
			place[i] = i == 5 ? U(-1) : 1;
			for (int j = 0; j < 5; ++j)
				if (j != i) place[i] *= primes[j].p;
			if (i < 5) {
				rec[i] = (U(1) << 42) / primes[i].p + 1;
				bias += rec[i];
			}
		}
	}
};
inline constexpr Crt crt{};
using Residues = std::array<const W *, 5>;
inline void reconstruct(const Residues &a, U *__restrict__ out, size_t n) {
	for (size_t j = 0; j < n; j += 8) {
		V sum = imm(crt.bias);
		V x[6];
#pragma GCC unroll 5
		for (int i = 0; i < 5; ++i) {
			x[i] = load(a[i] + j);
			sum = add(sum, _mm256_madd_epi16(x[i], imm(crt.rec[i] << 16)));
		}
		x[5] = _mm256_srai_epi32(sum, 26);
		auto lo = _mm256_setzero_si256(), hi = lo, t = lo;
#pragma GCC unroll 6
		for (int i = 0; i < 6; ++i) {
			lo = addq(lo, _mm256_mul_epi32(x[i], imm(W(crt.place[i]))));
			hi = addq(hi, _mm256_mul_epi32(high(x[i]), imm(W(crt.place[i]))));
			t = add(t, prod(x[i], imm(W((crt.place[i] + (1ULL << 31)) >> 32))));
		}
		lo = addq(lo, _mm256_slli_epi64(t, 32));
		hi = addq(hi, _mm256_and_si256(t, _mm256_set1_epi64x(-4294967296LL)));
		const auto x0 = _mm256_unpacklo_epi64(lo, hi), x1 = _mm256_unpackhi_epi64(lo, hi);
		store(out + j, _mm256_permute2x128_si256(x0, x1, 0x20));
		store(out + j + 4, _mm256_permute2x128_si256(x0, x1, 0x31));
	}
}
inline constexpr size_t max_input = 1u << 19;
inline constexpr unsigned norm_limit = 15'300'000;
inline constexpr auto weight = [] {
	std::array<unsigned char, 16> a{};
	for (unsigned i = 0; i < 16; ++i) {
		unsigned z = i < 8 ? i + 1 : 16 - i;
		a[i] = z * z - 1;
	}
	return a;
}();
static_assert([] {
	for (unsigned i = 0; i < 4; ++i) {
		unsigned sum = 0;
		for (unsigned j = i; j < 16; j += 4) sum += 1 + weight[j];
		if (max_input * sum > 4u * norm_limit) return false;
	}
	constexpr U unit = 1u << 26;
	constexpr U sum = crt.bias - unit / 2;
	if (sum * 32769 + unit / 2 >= (1ULL << 31) || 100 * (sum + 5 * 32768) >= unit) return false;
	__uint128_t lower = 1;
	for (auto p : primes) {
		if (p.p >= (1u << 29) || 100ull * (1u << 29) >= 101ull * p.p || (p.p - 1) % (1u << 17)) return false;
		if (power(p.root, (p.p - 1) / 2, p.p) != p.p - 1) return false;
		lower *= p.p >> 5;
	}
	return (__uint128_t(norm_limit) << 95) < (lower / 100) * 48;
}());
inline unsigned norm(const U *a, size_t n, U shift) {
	const auto delta = _mm256_set1_epi64x(shift);
	const auto table = _mm256_broadcastsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i *>(weight.data())));
	V sum = _mm256_setzero_si256();
	size_t i = 0;
	for (; i + 4 <= n; i += 4) {
		const V x = _mm256_sub_epi64(load(a + i), delta);
		sum = addq(sum, _mm256_shuffle_epi8(table, _mm256_srli_epi64(x, 60)));
	}
	alignas(32) U parts[4];
	store(parts, sum);
	unsigned result = n + parts[0] + parts[1] + parts[2] + parts[3];
	for (; i < n; ++i) result += weight[(a[i] - shift) >> 60];
	return result;
}
inline U center(U *a, size_t n) {
	if (n <= norm_limit / 64 || norm(a, n, 0) <= norm_limit) return 0;
	unsigned j = 1;
	while (j < 3 && norm(a, n, U(j) << 62) > norm_limit) ++j;
	const U shift = U(j) << 62;
	for (size_t i = 0; i < n; ++i) a[i] -= shift;
	return shift;
}
class Product {
	static constexpr size_t minimum = 8192;
	size_t n, m, size, len, excess, used;
	fps_detail::FpsWords inputs;
	U *a, *b;
	std::vector<unsigned char> correction;
	static size_t length(size_t n, size_t m) {
		const auto size = n + m - 1, full = std::max(minimum, std::bit_ceil(size)), half = full / 2;
		return half >= minimum && n <= half && size <= half + half / 8 ? half : full;
	}
	size_t capacity(size_t k) const { return k <= len / 2 ? len / 2 : len; }
	void adjust(const U *x, size_t count, U shift) {
		if (!shift) return;
		correction.resize(size);
		const unsigned s = shift >> 62;
		const auto width = size - count + 1;
		for (size_t i = 0; i < count; ++i) correction[i] += s * unsigned(x[i]);
		for (size_t i = 0; i + 1 < count; ++i) correction[i + width] -= s * unsigned(x[i]);
	}
	void center_inputs() {
		const U left = center(a, n), right = center(b, m);
		adjust(a, n, right);
		adjust(b, m, left);
		if (!correction.empty())
			for (size_t i = 1; i < size; ++i) correction[i] += correction[i - 1];
	}
	std::vector<U> prefix() const {
		if (!excess) return {};
		if (excess * excess <= 8 * len) {
			std::vector<U> c(excess);
			for (size_t i = 0; i < excess; ++i)
				for (size_t j = 0; j < excess - i; ++j) c[i + j] += a[i] * b[j];
			return c;
		}
		Product sub(excess, excess);
		std::copy_n(a, excess, sub.large());
		std::copy_n(b, excess, sub.small());
		auto v = sub.values<U>();
		v.resize(excess);
		return v;
	}
	[[gnu::noinline]] Residues transforms(W *tmp) const {
		const auto stride = used + 16;
		W *work = tmp + 4 * stride, *roots = work + stride;
		const bool square = n == m && a[0] == b[0] && a[n - 1] == b[n - 1] && !std::memcmp(a, b, n * sizeof(U));
		Residues y;
		for (unsigned i = 0; i < 5; ++i) {
			Kernel k(primes[i], roots, len);
			W *out = tmp + i * stride;
			out[used] = 0;
			V *other = i == 4 ? reinterpret_cast<V *>(a) : reinterpret_cast<V *>(work);
			if (i != 4) work[used] = 0;
			if (square) k.run<Mode::Square>(a, b, out, other, len, n > len / 2, false, used);
			else k.run(a, b, out, other, len, n > len / 2, m > len / 2, used);
			y[i] = out;
		}
		return y;
	}
	static bool constant(const U *x, size_t n) {
		return n < 2 || (x[0] == x[1] && x[0] == x[n - 1] && !std::memcmp(x, x + 1, (n - 1) * sizeof(U)));
	}
	template <class Emit>
	void uniform(Emit &emit, bool left, bool right) const {
		const U c = left ? a[0] : b[0];
		const U *x = left ? b : a;
		const size_t width = left ? n : m, count = left ? m : n;
		alignas(32) U values[block];
		const U step = a[0] * b[0];
		U sum = 0;
		for (size_t i = 0; i < size; i += block) {
			const size_t end = std::min(size, i + block);
			if (left && right) {
				size_t k = i;
				for (; k < end && k < m; ++k) values[k - i] = (k + 1) * step;
				for (; k < end && k < n; ++k) values[k - i] = m * step;
				for (; k < end; ++k) values[k - i] = (size - k) * step;
			} else {
				for (size_t k = i; k < end; ++k) {
					if (k < count) sum += x[k];
					if (k >= width) sum -= x[k - width];
					values[k - i] = sum * c;
				}
			}
			emit(values, end - i);
		}
	}

public:
	static constexpr size_t block = 8192;
	static bool fits(size_t n, size_t m) {
		return std::min(n, m) > 64 && std::max(n, m) <= max_input && n + m > minimum / 2 + 1 &&
			   std::max(n, m) < 8 * std::min(n, m);
	}
	Product(size_t first, size_t second)
		: n(std::max(first, second)), m(std::min(first, second)), size(n + m - 1), len(length(n, m)),
		  excess(size - std::min(size, len)), used(Kernel::extent(len, size)),
		  inputs(fps_detail::allocate_fps_words(2 * (capacity(n) + capacity(m)))),
		  a(::new(static_cast<void *>(inputs.get())) U[capacity(n) + capacity(m)]), b(a + capacity(n)) {
		assert(m && n <= max_input);
		if (!inputs.get_deleter().region) {
			std::fill(a + n, b, 0);
			std::fill(b + m, b + capacity(m), 0);
		}
	}
	U *large() const { return a; }
	U *small() const { return b; }
	template <class Emit>
	void multiply(Emit emit) {
		const bool left = constant(a, n), right = constant(b, m);
		if (left || right) return uniform(emit, left, right);
		center_inputs();
		auto tail = prefix();
		auto storage = fps_detail::allocate_fps_words(5 * (used + 16) + Kernel::table_size(len));
		auto y = transforms(storage.get());
		for (size_t i = 0; i < size;) {
			const size_t cnt = std::min((i < len ? std::min(size, len) : size) - i, block);
			if (i < len) {
				reconstruct(y, a, cnt);
				for (auto &p : y) p += cnt;
				if (i < excess) {
					for (size_t j = 0; j < std::min(excess - i, cnt); ++j) {
						const U v = tail[i + j];
						tail[i + j] = a[j] - v;
						a[j] = v;
					}
				}
			} else std::copy_n(tail.data() + (i - len), cnt, a);
			if (!correction.empty())
				for (size_t j = 0; j < cnt; ++j) a[j] += U(correction[i + j]) << 62;
			emit(a, cnt);
			i += cnt;
		}
	}
	template <class T>
	std::vector<T> values() {
		std::vector<T> result;
		result.reserve(size);
		multiply([&](const U *v, size_t count) { result.insert(result.end(), v, v + count); });
		return result;
	}
};
template <class T>
inline std::vector<T> blocked(const std::vector<T> &a, const std::vector<T> &b) {
	const size_t n = a.size(), m = b.size();
	const size_t len = std::max<size_t>(8192, (m <= 8192 ? 8 : 4) * std::bit_ceil(m)), stride = len + 16, step = len - m + 1;
	const size_t table = Kernel::table_size(len);
	auto storage = fps_detail::allocate_fps_words(2 * len + 5 * (2 * stride + table));
	W *tmp = storage.get() + 2 * len;
	auto *input = ::new (static_cast<void *>(storage.get())) U[len];
	const std::array<Kernel, 5> plans = [&]<size_t... I>(std::index_sequence<I...>) {
		return std::array{Kernel(primes[I], tmp + 10 * stride + I * table, len)...};
	}(std::make_index_sequence<5>{});
	Residues residues;
	for (unsigned i = 0; i < 5; ++i) {
		residues[i] = tmp + i * stride;
		tmp[i * stride + len] = tmp[(i + 5) * stride + len] = 0;
	}
	std::copy(b.begin(), b.end(), input);
	std::fill(input + m, input + len / 2, 0);
	for (unsigned i = 0; i < 5; ++i) {
		auto *other = reinterpret_cast<V *>(tmp + (i + 5) * stride);
		if (std::countr_zero(len) % 2 == 0) plans[i].split(input, other, len / 64);
		else plans[i].split_four(input, other, len / 32, false);
	}
	std::vector<T> result;
	result.reserve(n + m - 1);
	for (size_t j = 0; j < n; j += step) {
		const size_t take = std::min(n - j, step), count = take + m - 1;
		std::copy_n(a.data() + j, take, input);
		const bool full = take > len / 2;
		std::fill(input + take, input + (full ? len : len / 2), 0);
		for (unsigned i = 0; i < 5; ++i) {
			W *out = tmp + i * stride;
			auto *other = reinterpret_cast<V *>(tmp + (i + 5) * stride);
			if (j) plans[i].run<Mode::Reuse>(input, nullptr, out, other, len, full, false);
			else plans[i].run<Mode::Keep>(input, nullptr, out, other, len, full, false);
		}
		reconstruct(residues, input, count);
		const size_t overlap = j ? m - 1 : 0;
		for (size_t k = 0; k < overlap; ++k) result[j + k] += input[k];
		result.insert(result.end(), input + overlap, input + count);
	}
	return result;
}
}
#pragma GCC pop_options
#endif
#endif
