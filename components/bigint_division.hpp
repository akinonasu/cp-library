#ifndef CP_BIGINT_DIVISION_HPP
#define CP_BIGINT_DIVISION_HPP

#include "bigint_fft.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <utility>
#include <vector>

namespace bigint_detail::block_division {
using Word = std::uint32_t;
using Wide = std::uint64_t;
using Words = std::vector<Word>;

template <Word R>
inline Word divide_one(const Word *a, Word *q, std::size_t count, Word divisor, Wide rem) {
	static_assert(1 < R && R <= 1000000000);
	if (divisor == 1) {
		if (q != a) std::copy_n(a, count, q);
		return 0;
	}
	const unsigned shift = std::bit_width(divisor) - 2;
	const Wide inv = ((__uint128_t(1) << (64 + shift)) - 1) / divisor + 1;
	for (std::size_t i = count; i--;) {
		const Wide t = rem * R + a[i];
		const Wide high = (__uint128_t(t) * inv) >> 64;
		const Wide digit = high >> shift;
		q[i] = digit;
		rem = Word(t) - Word(digit) * divisor;
	}
	return Word(rem);
}

template <Word R>
inline Wide divide_two(const Word *a, Word *q, std::size_t count, Wide divisor, Wide rem) {
	static_assert(1 < R && R <= 1000000000);
	const Wide inv = ((__uint128_t(R) << 64) - 1) / divisor;
	for (std::size_t i = count; i--;) {
		const Wide digit = (__uint128_t(rem) * inv) >> 64;
		const Wide t = rem * R + a[i] - digit * divisor;
		const bool up = t >= divisor;
		q[i] = digit + up;
		rem = up ? t - divisor : t;
	}
	return rem;
}

struct Workspace {
	fps_detail::FpsWords data;
	std::size_t capacity = 0;

	unsigned *get(std::size_t count) {
		if (capacity < count) {
			data = fps_detail::allocate_fps_words(count);
			capacity = count;
		}
		return data.get();
	}
};

inline std::pair<std::string_view, std::string_view> split_digits(std::string_view a, std::string_view b) {
	if (a.size() < b.size()) return {"0", a};
	if (a.size() == b.size()) {
		const int order = a.compare(b);
		if (order < 0) return {"0", a};
		if (!order) return {"1", "0"};
	}
	if (b.front() != '1' || b.find_first_not_of('0', 1) != b.npos) return {};
	const auto cut = a.size() - b.size() + 1;
	const auto first = a.find_first_not_of('0', cut);
	return {a.substr(0, cut), first == a.npos ? std::string_view("0") : a.substr(first)};
}

#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")

namespace kernel = convolution_mod_detail::mixed::fft;
using kernel::Buffer;
using kernel::Complex;
using kernel::lanes;
using kernel::Table;
using kernel::Vec;
using Signed = std::int64_t;

struct SmallTable {
	kernel::Factors data[512 / lanes];

	SmallTable() {
		for (unsigned i = 0; i < 512; i += lanes) {
			auto build = [&](kernel::Root kernel::Roots::*p) {
				Complex s{};
				for (unsigned j = 0; j < lanes; ++j) {
					auto q = kernel::direct[i + j].*p;
					s.r[j] = q.r;
					s.i[j] = q.i;
				}
				return s;
			};
			data[i / lanes] = {build(&kernel::Roots::a), build(&kernel::Roots::b), build(&kernel::Roots::c)};
		}
	}
};

inline kernel::Factors group_roots(const Table &t, unsigned j) {
	if (j >= 512) return t.group(j);
	static const SmallTable small;
	return small.data[j / lanes];
}

template <bool prepare>
[[gnu::always_inline]] inline void leaf(Buffer x, Buffer y, unsigned j, const Table &p) {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	auto a = blend(p.at(j), p.at(j + 1)), b = group_roots(p, 4 * j);
	auto q = forward(transpose(forward(split(get4(x, 16)), a)), b);
	if constexpr (prepare)
		put4(x, 16, q);
	else
		put4(x, 16, merge(inverse(transpose(inverse(mult(q, get4(y, 16)), b)), a)));
#else
	auto a = p.at(j), b = group_roots(p, 4 * j);
	auto q = forward(transpose(forward(get4(x, 8), a)), b);
	if constexpr (prepare)
		put4(x, 8, q);
	else
		put4(x, 8, inverse(transpose(inverse(mult(q, get4(y, 8)), b)), a));
#endif
}

template <unsigned n, bool prepare>
inline void subtransform(Buffer x, Buffer y, unsigned j, const Table &t) {
	auto roots = t.at(j);
	forward_stage(x, n, roots);
	for (unsigned i = 0; i < 4; i += n == 64 ? lanes / 4 : 1) {
		const unsigned offset = i * (n / 2);
		if constexpr (n == 64)
			leaf<prepare>(x + offset, y + offset, 4 * j + i, t);
		else
			subtransform<n / 4, prepare>(x + offset, y + offset, 4 * j + i, t);
	}
	if constexpr (!prepare) inverse_stage(x, n, roots);
}

template <bool prepare>
void stage(Buffer x, Buffer y, unsigned j, unsigned n, const Table &t) {
	if (n == 4096) return subtransform<4096, prepare>(x, y, j, t);
	if (n == 1024) return subtransform<1024, prepare>(x, y, j, t);
	if (n == 256) return subtransform<256, prepare>(x, y, j, t);
	if (n == 64) return subtransform<64, prepare>(x, y, j, t);
	const auto roots = t.at(j);
	forward_stage(x, n, roots);
	for (unsigned i = 0; i < 4; ++i) {
		const unsigned offset = i * (n / 2);
		stage<prepare>(x + offset, y + offset, 4 * j + i, n / 4, t);
	}
	if constexpr (!prepare) inverse_stage(x, n, roots);
}

struct Triple {
	Complex a, b, c;
};

template <bool reverse>
[[gnu::always_inline]] inline Triple butterfly3(Triple x, Complex w) {
	const auto k = kernel::broadcast(0.86602540378443864676), half = kernel::broadcast(0.5);
	if constexpr (reverse) {
		x.b = mul_conj(x.b, w);
		x.c = multiply(x.c, w);
	}
	const auto s = x.b + x.c, d = x.b - x.c;
	const Complex z{x.a.r - half * s.r, x.a.i - half * s.i};
	const Complex u{z.r - k * d.i, z.i + k * d.r}, v{z.r + k * d.i, z.i - k * d.r};
	if constexpr (reverse) return {x.a + s, v, u};
	else return {x.a + s, multiply(u, w), mul_conj(v, w)};
}

template <bool odd, bool prepare>
void transform_radix3(const unsigned char *a, Buffer x, Buffer y, Buffer out, unsigned n, bool full, const Table &table) {
	static const auto roots = [] {
		std::array<Complex, 3> t{};
		constexpr double k = 0.86602540378443864676;
		for (unsigned j = 0; j < 3; ++j) {
			for (unsigned i = 0; i < lanes; ++i) {
				const unsigned p = (j * lanes + i) * (odd ? 2 : 1) % 3;
				t[j].r[i] = p ? -0.5 : 1.;
				t[j].i[i] = p == 0 ? 0. : (p == 1 ? k : -k);
			}
		}
		return t;
	}();
	const unsigned step = n / 3;
	for (unsigned j = 0; j < step; j += lanes) {
		auto read = [&](unsigned k) __attribute__((always_inline, target("avx2,fma"))) {
			return fft_product::load_digits(a + 2 * (j + k * step));
		};
		const Triple v{ {read(0), full ? -read(3) : Vec{}},
		                {full ? read(4) : Vec{}, read(1)},
		                {-read(2), full ? read(5) : Vec{}} };
		const auto z = butterfly3<false>(v, roots[j / lanes % 3]);
		put(x + 2 * j, z.a);
		put(x + 2 * (j + step), z.b);
		put(x + 2 * (j + 2 * step), z.c);
	}
	const auto k = kernel::broadcast(0.7071067811865475244);
	for (unsigned t = 0; t < 3; ++t) {
		auto u = x + 2 * step * t, v = y + 2 * step * t;
		if constexpr (!odd) stage<prepare>(u, v, 1, step, table);
		else {
			for (unsigned j = 0; j < step; j += 2 * lanes) {
				const auto a = get(u + j), b = get(u + step + j);
				const Complex r{(b.r - b.i) * k, (b.r + b.i) * k};
				put(u + j, a + r);
				put(u + step + j, a - r);
			}
			stage<prepare>(u, v, 2, step / 2, table);
			stage<prepare>(u + step, v + step, 3, step / 2, table);
			if constexpr (!prepare) {
				for (unsigned j = 0; j < step; j += 2 * lanes) {
					const auto a = get(u + j), b = get(u + step + j), d = a - b;
					put(u + j, a + b);
					put(u + step + j, {(d.r + d.i) * k, (d.i - d.r) * k});
				}
			}
		}
	}
	if constexpr (!prepare) {
		const auto bias = kernel::broadcast(fft_product::rounding_bias), scale = kernel::broadcast(1. / n);
		for (unsigned j = 0; j < step; j += lanes) {
			const Triple v{get(x + 2 * j), get(x + 2 * (j + step)), get(x + 2 * (j + 2 * step))};
			const auto z = butterfly3<true>(v, roots[j / lanes % 3]);
			(out + j).store(bias + scale * z.a.r);
			(out + j + step).store(bias + scale * z.b.i);
			(out + j + 2 * step).store(bias - scale * z.c.r);
			(out + j + 3 * step).store(bias - scale * z.a.i);
			(out + j + 4 * step).store(bias + scale * z.b.r);
			(out + j + 5 * step).store(bias + scale * z.c.i);
		}
	}
}

template <unsigned blocks, bool prepare>
void transform_blocks(const unsigned char *a, Buffer work, Buffer constant, Buffer out, unsigned n, bool full, const Table &table) {
	constexpr unsigned halves = blocks / 4;
	const unsigned step = n / blocks;
	constexpr double c = 0.7071067811865475244;
	for (unsigned i = 0; i < halves; ++i) {
		const auto roots = table.at(halves + i);
		const auto d = kernel::broadcast(i ? -c : c);
		const auto x = work + 2 * (n / halves) * i;
		const auto y = constant + 2 * (n / halves) * i;
		if (full)
			fft_product::start<blocks, true>(a, x, n, roots, d);
		else
			fft_product::start<blocks, false>(a, x, n, roots, d);
		for (unsigned t = 0; t < 4; ++t) {
			const unsigned offset = 2 * step * t;
			stage<prepare>(x + offset, y + offset, blocks + 4 * i + t, step, table);
		}
		if constexpr (!prepare) inverse_stage(x, n / halves, roots);
	}
	if constexpr (!prepare) {
		auto scale = kernel::broadcast(1. / n), bias = kernel::broadcast(fft_product::rounding_bias);
		if constexpr (blocks == 8) {
			auto k = kernel::broadcast(c / n);
			for (unsigned j = 0; j < n / 2; j += lanes) {
				const auto x = get(work + 2 * j), y = get(work + n + 2 * j);
				const auto u = x + y, v = x - y;
				(out + j).store(u.r * scale + bias);
				(out + j + n).store(u.i * scale + bias);
				(out + j + n / 2).store((v.r + v.i) * k + bias);
				(out + j + n + n / 2).store((v.i - v.r) * k + bias);
			}
		} else {
			for (unsigned j = 0; j < n; j += lanes) {
				const auto x = get(work + 2 * j);
				(out + j).store(x.r * scale + bias);
				(out + j + n).store(x.i * scale + bias);
			}
		}
	}
}

template <unsigned radix>
struct Engine {
	static constexpr unsigned B = radix, R = B * B;
	static constexpr Wide bias = 2000000000;

	static_assert((fft_product::max_length + 1ULL) * (B / 2) * (B / 2) * (B + 1) < bias * (R - 1));
	Buffer work, out;

	static void split(const Word *a, Word count, unsigned char *p, Word capacity) {
		assert(count < capacity);
		int carry = 0;
		Word i = 0;
		for (; i + 8 <= count; i += 8) {
			auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + i));
			__m256i digits;
			if constexpr (B == 10000) {
				constexpr Wide factor = ((1ull << 45) + 9999) / 10000;
				const auto mult = _mm256_set1_epi32(int(factor));
				const auto even = _mm256_mul_epu32(x, mult), odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), mult);
				const auto high = _mm256_blend_epi16(_mm256_srli_epi64(even, 45), _mm256_srli_epi64(odd, 13), 0xcc);
				digits = _mm256_add_epi32(x, _mm256_mullo_epi32(high, _mm256_set1_epi32(65536 - 10000)));
			} else {
				constexpr auto shift = std::countr_zero(B);
				digits = _mm256_or_si256(_mm256_and_si256(x, _mm256_set1_epi32(B - 1)),
				                         _mm256_slli_epi32(_mm256_srli_epi32(x, shift), 16));
			}
			auto mask = _mm256_cmpgt_epi16(digits, _mm256_set1_epi16(B / 2 - 1));
			auto centered = _mm256_sub_epi16(digits, _mm256_and_si256(mask, _mm256_set1_epi16(B)));
			auto prior = _mm256_permute2x128_si256(mask, mask, 8);
			auto prev = _mm256_alignr_epi8(mask, prior, 14);
			prev = _mm256_insert_epi16(prev, -carry, 0);
			_mm256_storeu_si256(reinterpret_cast<__m256i *>(p + 4 * i), _mm256_sub_epi16(centered, prev));
			carry = _mm256_extract_epi16(mask, 15) & 1;
		}
		for (; i < count; ++i) {
			unsigned a0 = a[i] % B, a1 = a[i] / B;
			int c0 = a0 >= B / 2, c1 = a1 >= B / 2;
			std::int16_t d[2] = {std::int16_t(a0 + carry - B * c0), std::int16_t(a1 + c0 - B * c1)};
			std::memcpy(p + 4 * i, d, 4);
			carry = c1;
		}
		std::memcpy(p + 4 * count, &carry, 4);
		std::memset(p + 4 * count + 4, 0, 4 * (capacity - count - 1));
	}

	template <bool prepare>
	void transform(const Word *a, Word count, Word n, Buffer data) const {
		static const Table table;
		assert(n >= 256 && std::has_single_bit(n) && n <= (1u << 18));
		bool full = count >= n / 2;
		auto p = reinterpret_cast<unsigned char *>(out.words);
		split(a, count, p, full ? n : n / 2);
		auto x = prepare ? data : work;
		if (std::countr_zero(n) & 1)
			transform_blocks<8, prepare>(p, x, data, out, n, full, table);
		else
			transform_blocks<4, prepare>(p, x, data, out, n, full, table);
	}

	Signed value(Word i) const {
		constexpr Wide off = std::bit_cast<Wide>(fft_product::rounding_bias);
		Wide v[2];
		std::memcpy(v, out.words + 4 * i, sizeof v);
		return Signed((v[0] - off) + (v[1] - off) * B);
	}
};

template <unsigned B>
struct Division : Engine<B> {
	static_assert(B == 10000 || B == 8192);
	using E = Engine<B>;
	using E::bias;
	using E::R;
	using E::value;
	Buffer divisor_fft, inverse_fft;

	static const Table &factors() {
		static const Table table;
		return table;
	}

	template <bool prepare>
	void transform(const Word *a, Word count, Word n, Buffer data) const {
		if (std::has_single_bit(n)) return E::template transform<prepare>(a, count, n, data);
		assert(n >= 3072 && n <= (1u << 18) && n % 3 == 0 && std::has_single_bit(n / 3));
		auto p = reinterpret_cast<unsigned char *>(this->out.words);
		const bool full = count >= n / 2;
		E::split(a, count, p, full ? n : n / 2);
		auto x = prepare ? data : this->work;
		if (std::countr_zero(n) & 1) return transform_radix3<true, prepare>(p, x, data, this->out, n, full, factors());
		transform_radix3<false, prepare>(p, x, data, this->out, n, full, factors());
	}

	static void decrement(Word *v) {
		while (!*v) *v++ = R - 1;
		--*v;
	}

	static void increment(Word *v) {
		while (*v == R - 1) *v++ = 0;
		++*v;
	}

	static int compare(const Word *a, const Word *b, Word n) {
		while (n--)
			if (a[n] != b[n]) return a[n] > b[n] ? 1 : -1;
		return 0;
	}

	static void trim(Words &v) {
		while (!v.empty() && !v.back()) v.pop_back();
	}

	template <bool large = false>
	static void divide_delayed(Word *a, Word *q, const Word *d, Word n, Word count) {
		assert(count <= 256 && n >= 2);
		alignas(64) Signed scratch[768];
		Signed *v = scratch + 1;
		const Word split = large ? n - 4 : 0;
		const Word top = n - split;
		assert(large ? n >= 512 && count <= 48 : n + count < 768);
		v[-1] = 0;
		for (Word i = 0; i < top + count; ++i) v[i] = a[split + i];
		const double inv = 1. / (d[n - 1] * double(R) + d[n - 2] + (n >= 3 ? double(d[n - 3]) / R : 0.));
		for (Word j = count; j--;) {
			const Signed high = v[j + top] * R + v[j + top - 1];
			const double num = double(high) * R + double(v[j + top - 2]) + double(v[Signed(j) + top - 3]) * (1. / R);
			const int digit = _mm_cvtsd_si32(_mm_set_sd(num * inv));
			assert(digit >= -int(R) && digit <= int(R));
			q[j] = Word(digit);
			v[j + top - 1] = high - Signed(digit) * d[n - 1];
			if (!digit) continue;
			const Word first = large ? split - j : 0;
			Signed *dst = v + (large ? 0 : j);
			const Word *src = d + first;
#pragma GCC ivdep
			for (Word i = 0; i < n - 1 - first; ++i) dst[i] -= Signed(digit) * int(src[i]);
		}
		constexpr Signed offset = 300 * Signed(R);
		Signed carry = 0;
		auto collect = [&](Word *dst, const Signed *src, Word length) __attribute__((always_inline, target("avx2,fma"))) {
			for (Word i = 0; i < length; ++i) {
				const Wide z = Wide(src[i] + carry + offset * R);
				dst[i] = z % R;
				carry = Signed(z / R) - offset;
			}
		};
		for (Word base = 0; base < split;) {
			const Word len = std::min(split - base, 512u);
			auto t = scratch + 64;
			for (Word i = 0; i < len; ++i) t[i] = a[base + i];
			for (Word j = 0; j < count; ++j) {
				const int digit = int(q[j]);
				if (!digit) continue;
				const Word start = j > base ? j - base : 0;
				const Word *src = d + (base + start - j);
#pragma GCC ivdep
				for (Word i = 0; i < len - start; ++i) (t + start)[i] -= Signed(digit) * int(src[i]);
			}
			collect(a + base, t, len);
			base += len;
		}
		collect(a + split, v, top);
		assert(carry == 0 || carry == -1);
		if (carry) {
			Word up = 0;
			for (Word i = 0; i < n; ++i) {
				Word t = a[i] + d[i] + up;
				up = t >= R;
				a[i] = t - R * up;
			}
			assert(up);
		}
		assert(compare(a, d, n) < 0);
		int neg = int(carry);
		for (Word i = 0; i < count; ++i) {
			int t = int(q[i]) + neg;
			neg = t >> 31;
			q[i] = Word(t) + (R & Word(neg));
			assert(q[i] < R);
		}
		assert(!neg);
	}

	static void divide_schoolbook(Word *a, Word *q, const Word *d, Word n, Word count) {
		if (n == 1) {
			a[0] = divide_one<R>(a, q, count, d[0], a[count]);
			return;
		}
		if (n == 2) {
			const Wide divisor = d[1] * Wide(R) + d[0];
			const Wide rem = divide_two<R>(a, q, count, divisor, a[count + 1] * Wide(R) + a[count]);
			a[0] = rem % R;
			a[1] = rem / R;
			return;
		}
		if (n >= 512) return divide_delayed<true>(a, q, d, n, count);
		while (count) {
			const Word block = std::min(count, 256u);
			count -= block;
			divide_delayed(a + count, q + count, d, n, block);
		}
	}

	static Word digit(Signed v, Wide &carry) {
		Wide t = Wide(v) + bias * (R - 1) + carry;
		carry = t / R;
		return Word(t % R);
	}

	static Signed wrap(Signed last, Signed prior) {
		return (last + prior / Signed(R) + Signed(bias * R + R / 2)) / Signed(R) - Signed(bias);
	}

	static Word transform_size(Word required) {
		const Word p = std::max(256u, std::bit_ceil(required));
		return p >= 4096 && required <= 3 * p / 4 ? 3 * p / 4 : p;
	}

	Words inverse(const Word *d, Word n, Word k) const {
		const Word h = std::min(n, k + 4);
		auto top = d + n - h;
		if (k <= 128) {
			Words a(h + k + 2), q(k + 2);
			a[h + k] = 1;
			divide_delayed(a.data(), q.data(), top, h, k + 2);
			decrement(q.data());
			q.resize(k + 1);
			return q;
		}
		const Word r = (k + 1) / 2 + 2, s = k - r + 3;
		assert(h >= s);
		const Words z = inverse(d, n, r);
		const Word m = transform_size(k + 8);
		this->template transform<true>(z.data(), r + 1, m, divisor_fft);
		this->template transform<false>(top, h, m, divisor_fft);
		const Word pos = (h + r) % m;
		const Signed sign = h + r >= m ? -1 : 1;
		auto at = [&](Word i) {
			return (i == pos ? sign : 0) - value(i);
		};
		Wide carry = bias - wrap(at(m - 1), at(m - 2));
		Words t(s + 1);
		for (Word i = 0; i < h - s; ++i) digit(at(i), carry);
		for (Word i = h - s; i <= h; ++i) t[i - (h - s)] = digit(at(i), carry);
		assert(t[s] < 5);
		this->template transform<false>(t.data(), s + 1, m, divisor_fft);
		const Word cut = s + 2 * r - k;
		Words q(k + 1);
		carry = bias;
		for (Word i = 0; i < cut; ++i) digit(value(i), carry);
		for (Word i = 0; i < k - r; ++i) q[i] = digit(value(i + cut), carry);
		for (Word i = 0; i < r + 1; ++i) {
			Signed extra = i < 2 ? value(k - r + cut + i) : 0;
			q[k - r + i] = digit(extra + z[i], carry);
		}
		assert(carry == bias);
		decrement(q.data());
		return q;
	}

	void estimate_quotient(const Word *high, Word *q, Word size, Word k, Word l) const {
		this->template transform<false>(high, size + 2, l, inverse_fft);
		const Word cut = k + 4;
		Wide carry = 0;
		for (Word i = cut - 3; i < cut; ++i) digit(value(i), carry);
		for (Word i = 0; i < size; ++i) q[i] = digit(value(cut + i), carry);
	}

	void remainder(Word *a, const Word *d, Word *q, Word n, Word size, Word m) const {
		this->template transform<false>(q, size, m, divisor_fft);
		const Word length = n + size;
		auto at = [&](Word i) {
			return Signed(i < length ? a[i] : 0) - (i + m < length ? a[i + m] : 0) - value(i);
		};
		Wide carry = bias - wrap(at(m - 1), at(m - 2));
		Word i = 0;
		for (; i + m < length; ++i) a[i] = digit(Signed(a[i]) - a[i + m] - value(i), carry);
		for (; i <= n; ++i) a[i] = digit(Signed(a[i]) - value(i), carry);
		if (a[n] || compare(a, d, n) >= 0) {
			increment(q);
			Word borrow = 0;
			for (Word i = 0; i < n; ++i) {
				Word t = d[i] + borrow;
				borrow = a[i] < t;
				a[i] += R * borrow - t;
			}
			a[n] -= borrow;
		}
		assert(!a[n] && compare(a, d, n) < 0);
	}

	static Word block_count(Word n, Word count, Word m) {
		if (m < 4096) {
			const Word bound = std::min(n - 4, m / 2 - 4);
			const Word chunks = (count + bound - 1) / bound;
			const Word wide = (count + m - 11) / (m - 10);
			return n >= 128 && 2 * chunks > 3 * wide + 2 ? wide : chunks;
		}
		Word best = 0;
		Wide cost = ~Wide(0);
		for (Word p = m; p >= m / 4; p /= 2) {
			for (Word width : {p, 3 * p / 4}) {
				if (width > 1u << 17) continue;
				const Word chunks = (count + width - 11) / (width - 10);
				const Word k = (count + chunks - 1) / chunks;
				const Word product = transform_size(2 * k + 6), reciprocal = transform_size(k + 10);
				const Word rem = transform_size(std::max(n + 2, k + 10));
				const Wide estimate = Wide(rem + product) * (2 * chunks + 1) + 14 * Wide(reciprocal);
				if (estimate < cost) {
					best = chunks;
					cost = estimate;
				}
			}
		}
		return best;
	}

	static std::pair<Words, Words> divide(Words a, const Words &b, Workspace *workspace = nullptr) {
		const Word n = b.size();
		assert(n > 0);
		if (a.size() < n) return {{}, std::move(a)};
		Word count = a.size() - n + 1;
		if (compare(a.data() + count - 1, b.data(), n) < 0) --count;
		if (!count) return {{}, std::move(a)};
		Words q(count);
		a.resize(count + n);
		if (n <= 80 || count <= 48 || (n < 512 && Wide(n) * count <= 40000))
			divide_schoolbook(a.data(), q.data(), b.data(), n, count);
		else {
			const Word bound = std::max(256u, std::bit_ceil(n + 2));
			const Word chunks = block_count(n, count, bound);
			const Word k = (count + chunks - 1) / chunks;
			const Word m = transform_size(std::max(n + 2, k + 10));
			const Word l = transform_size(2 * k + 6);
			assert(k + 10 <= m && l <= 2 * m);
			const Word cap = std::max(l, m);
			Workspace local;
			Buffer buf{(workspace ? *workspace : local).get(8 * cap + 4 * (m + l))};
			Division eng{{buf, buf + 2 * cap}, buf + 4 * cap, buf + 4 * cap + 2 * m};
			Words inv = eng.inverse(b.data(), n, k + 2);
			eng.template transform<true>(b.data(), n, m, eng.divisor_fft);
			eng.template transform<true>(inv.data(), k + 3, l, eng.inverse_fft);
			for (Word first = count; first;) {
				const Word part = std::min(k, first);
				first -= part;
				Word *v = a.data() + first;
				Word length = n + part;
				while (length > n && !v[length - 1]) --length;
				if (length == n && compare(v, b.data(), n) < 0) continue;
				eng.estimate_quotient(v + n - 2, q.data() + first, part, k, l);
				eng.remainder(v, b.data(), q.data() + first, n, part, m);
			}
		}
		a.resize(n);
		trim(a);
		trim(q);
		return {std::move(q), std::move(a)};
	}
};

inline Words to_base_1e8(const Words &a) {
	constexpr Word R = 100000000;
	Word n = a.size(), u = 0, v = 0;
	Words w(n + (n + 7) / 8);
	for (; u + 8 <= n; u += 8, v += 9) {
		Word rem = 0, power = 1;
#pragma GCC unroll 8
		for (Word j = 0; j < 8; ++j) {
			Wide t = Wide(a[u + j]) * power + rem;
			w[v + j] = t % R;
			rem = t / R;
			power *= 10;
		}
		w[v + 8] = rem;
	}
	if (u < n) {
		Word rem = 0, power = 1;
		for (; u < n; ++u, ++v) {
			Wide t = Wide(a[u]) * power + rem;
			w[v] = t % R;
			rem = t / R;
			power *= 10;
		}
		w[v] = rem;
	}
	Division<10000>::trim(w);
	return w;
}

inline Words to_base_1e9(const Words &w) {
	Word n = w.size(), u = 0, v = 0;
	Words a(n - n / 9);
	for (; u + 9 <= n; u += 9, v += 8) {
		Word power = 1;
#pragma GCC unroll 8
		for (Word i = 0; i < 8; ++i) {
			a[v + i] = w[u + i] / power + (w[u + i + 1] % (power * 10)) * (100000000 / power);
			power *= 10;
		}
	}
	for (Word power = 1; u < n; ++u, ++v, power *= 10)
		a[v] = w[u] / power + (u + 1 < n ? w[u + 1] % (power * 10) * (100000000 / power) : 0);
	Division<10000>::trim(a);
	return a;
}

inline std::pair<Words, Words> decimal(const Words &a, const Words &b) {
	auto [q, r] = Division<10000>::divide(to_base_1e8(a), to_base_1e8(b));
	return {to_base_1e9(q), to_base_1e9(r)};
}

#pragma GCC pop_options
#endif

inline std::pair<Words, Words> try_divide(const Words &a, const Words &b) {
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	if (b.size() < 3 || (b.size() < 6 && a.size() < 192)) return {};
	if (a.size() >= b.size() + 5 && b.size() <= ((1u << 18) - 2) * 8 / 9 && a.size() <= (1u << 24) &&
	    __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST)
		return decimal(a, b);
#else
	(void)a;
	(void)b;
#endif
	return {};
}
}

#endif
