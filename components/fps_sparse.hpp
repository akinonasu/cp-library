#ifndef FPS_SPARSE_HPP
#define FPS_SPARSE_HPP

#include "fps_output.hpp"
#include <array>
#include <cstdint>
#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

#include "fps_sparse_core.hpp"

namespace fps_detail {
struct SparseSeries : SparseBase<SparseSeries> {
	struct Tap { int degree; std::uint32_t constant, slope; };
	using O = mint_detail::Ops;
	using U = O::U;
	static_assert(12ULL * (O::mod - 1) * (O::mod - 1) + 0xffffffffULL * O::mod < ~0ULL);
	static U canonical(U x) { return x < O::mod ? x : x - O::mod; }
	static Terms collect(const mint *f, int size, int n, int limit = 12) {
#if CP_X86
		if (limit >= 0 && std::min(size, n) >= 256 && O::vectorized()) return collect8(f, std::min(size, n), limit);
#endif
		return SparseTerms::collect(f, size, n, limit);
	}
#if CP_X86
	using V = O::I8;
	__attribute__((target("avx2"))) static Terms collect8(const mint *f, int n, int limit) {
		Terms terms;
		const V mod = _mm256_set1_epi32(O::mod);
		int i = 1;
		for (; n - i >= 8; i += 8) {
			V x = O::load8(reinterpret_cast<const U *>(f + i));
			x = _mm256_min_epu32(x, _mm256_sub_epi32(x, mod));
			if (_mm256_testz_si256(x, x)) continue;
			for (int j = i; j < i + 8; ++j) if (f[j] != mint(0)) {
				terms.emplace_back(j, f[j]);
				if (int(terms.size()) > limit) return terms;
			}
		}
		for (; i < n && int(terms.size()) <= limit; ++i) if (f[i] != mint(0)) terms.emplace_back(i, f[i]);
		return terms;
	}
	__attribute__((target("avx2"))) static V canonical8(V x) {
		x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(O::twice)));
		return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(O::mod)));
	}
	__attribute__((target("avx2"))) static V reduce8(V even, V odd) {
		return canonical8(O::reduce8(even, odd));
	}
	__attribute__((target("avx2"), always_inline)) static inline V triangular(V x, const U *f) {
		const V lower = _mm256_permute2x128_si256(x, x, 0x08);
		V shifted[8] = {x, _mm256_alignr_epi8(x, lower, 12), _mm256_alignr_epi8(x, lower, 8), _mm256_alignr_epi8(x, lower, 4),
			lower, _mm256_slli_si256(lower, 4), _mm256_slli_si256(lower, 8), _mm256_slli_si256(lower, 12)};
		V even = _mm256_setzero_si256(), odd = even;
#pragma GCC unroll 7
		for (int j = 1; j < 8; ++j) if (f[j]) {
			V factor = _mm256_set1_epi32(f[j]);
			even = _mm256_add_epi64(even, _mm256_mul_epu32(shifted[j], factor));
			odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_srli_epi64(shifted[j], 32), factor));
		}
		return canonical8(O::add8(x, reduce8(even, odd)));
	}
	template <Kind kind>
	__attribute__((target("avx2"), always_inline)) static inline void block(U *out, int i, const Tap *taps, int near, int count, const U *inv, const U *p, const U *q, V *coefficients, const U *steps) {
		V total = _mm256_setzero_si256();
		const V lanes = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
		for (int first = 0; first < count; first += 12) {
			V ce = _mm256_setzero_si256(), co = ce;
			for (int j = first; j < std::min(count, first + 12); ++j) {
				V x = O::load8(out + i - taps[j].degree);
				if (j < near) x = _mm256_and_si256(x, _mm256_cmpgt_epi32(_mm256_set1_epi32(taps[j].degree), lanes));
				V c;
				if constexpr (kind == Kind::power) c = coefficients[j];
				else c = _mm256_set1_epi32(taps[j].constant);
				ce = _mm256_add_epi64(ce, _mm256_mul_epu32(x, c));
				co = _mm256_add_epi64(co, _mm256_mul_epu32(_mm256_srli_epi64(x, 32), kind == Kind::power ? _mm256_srli_epi64(c, 32) : c));
				if constexpr (kind == Kind::power) {
					V next = _mm256_add_epi32(c, _mm256_set1_epi32(steps[j]));
					coefficients[j] = _mm256_min_epu32(next, _mm256_sub_epi32(next, _mm256_set1_epi32(O::mod)));
				}
			}
			total = O::add8(total, reduce8(ce, co));
		}
		V value = canonical8(total);
		if constexpr (kind == Kind::logarithm) value = O::add8(value, O::load8(out + i));
		if constexpr (kind == Kind::power || kind == Kind::exponential) {
			if (near) value = triangular(canonical8(value), q);
			value = O::mul8(value, O::load8(inv + i));
		}
		if (near) value = triangular(canonical8(value), p);
		O::store8(out + i, canonical8(value));
	}
	template <Kind kind>
	__attribute__((target("avx2"))) static int homogeneous(U *out, int i, int end, const Tap *taps, int count) {
		const int width = taps[count - 1].degree;
		if constexpr (kind == Kind::logarithm) if (i == width) {
			mint value = mint::word(out[i]);
			for (int j = 0; j < count; ++j) value += mint::word(taps[j].constant) * mint::word(out[i - taps[j].degree]);
			out[i++] = canonical(value.v);
		}
		V coefficients[8][15];
		for (int j = 0; j < width; ++j) {
			U words[64];
			for (int t = 0; t < 64; ++t) {
				U value = 0;
				for (int first = 0; first < count; first += 12) {
					std::uint64_t sum = 0;
					for (int k = first; k < std::min(count, first + 12); ++k) {
						int d = taps[k].degree;
						U x = t >= d ? words[t - d] : j == d - t - 1 ? O::one : 0;
						sum += std::uint64_t(taps[k].constant) * x;
					}
					value = canonical(O::add(value, O::reduce(sum) % O::mod));
				}
				words[t] = value;
			}
			for (int b = 0; b < 8; ++b) coefficients[b][j] = O::load8(words + 8 * b);
		}
		for (; end - i >= 64; i += 64) {
			for (int block = 0; block < 8; ++block) {
				int b = block == 0 ? 7 : block - 1;
				V total = _mm256_setzero_si256();
				for (int first = 0; first < width; first += 12) {
					V even = _mm256_setzero_si256(), odd = even;
					for (int j = first; j < std::min(width, first + 12); ++j) {
						V x = _mm256_set1_epi32(out[i - 1 - j]), c = coefficients[b][j];
						even = _mm256_add_epi64(even, _mm256_mul_epu32(x, c));
						odd = _mm256_add_epi64(odd, _mm256_mul_epu32(x, _mm256_srli_epi64(c, 32)));
					}
					total = O::add8(total, reduce8(even, odd));
				}
				O::store8(out + i + 8 * b, canonical8(total));
			}
		}
		return i;
	}

	template <Kind kind, int groups>
	__attribute__((target("avx2"))) static int chained(U *out, int i, int end, int width, const U *inv, const U *p, const V *coefficients, const V *steps) {
		V total = _mm256_setzero_si256();
		for (int first = 0; first < width; first += 12) {
			V even = _mm256_setzero_si256(), odd = even;
			for (int j = first; j < std::min(width, first + 12); ++j) {
				V x = _mm256_set1_epi32(out[i - 1 - j]), c = coefficients[j];
				even = _mm256_add_epi64(even, _mm256_mul_epu32(x, c));
				odd = _mm256_add_epi64(odd, _mm256_mul_epu32(x, _mm256_srli_epi64(c, 32)));
			}
			total = O::add8(total, reduce8(even, odd));
		}
		V h = canonical8(O::mul8(canonical8(total), O::load8(inv + i))), previous{};
		if constexpr (groups == 2) {
			U inverse[8] = {O::one};
			for (int t = 1; t < 8; ++t) {
				mint value = 0;
				for (int d = 1; d <= t; ++d) value -= mint::word(p[d]) * mint::word(inverse[t - d]);
				inverse[t] = canonical(value.v);
			}
			previous = triangular(O::load8(out + i - 8), inverse);
		}
		V matrix[8 * groups], delta[8 * groups];
		for (int group = 0; group < groups; ++group) for (int s = 0; s < 8; ++s) {
			V even = _mm256_setzero_si256(), odd = even, de = even, dodd = even;
			for (int j = 8 * group; j < width && j + s < 8 * group + 8; ++j) {
				V c = coefficients[j], factor = _mm256_set1_epi32(p[7 + 8 * group - j - s]);
				if constexpr (kind == Kind::power) c = canonical8(O::add8(c, steps[j]));
				even = _mm256_add_epi64(even, _mm256_mul_epu32(c, factor));
				odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_srli_epi64(c, 32), factor));
				if constexpr (kind == Kind::power) {
					de = _mm256_add_epi64(de, _mm256_mul_epu32(steps[j], factor));
					dodd = _mm256_add_epi64(dodd, _mm256_mul_epu32(_mm256_srli_epi64(steps[j], 32), factor));
				}
			}
			matrix[8 * group + s] = reduce8(even, odd);
			if constexpr (kind == Kind::power) delta[8 * group + s] = reduce8(de, dodd);
		}
		for (; end - i >= 16; i += 8) {
			total = _mm256_setzero_si256();
			for (int group = 0; group < groups; ++group) {
				V value = group ? previous : h;
				V low = _mm256_permute2x128_si256(value, value, 0x00), high = _mm256_permute2x128_si256(value, value, 0x11);
				V x[8] = {_mm256_shuffle_epi32(low, 0x00), _mm256_shuffle_epi32(low, 0x55), _mm256_shuffle_epi32(low, 0xaa), _mm256_shuffle_epi32(low, 0xff),
					_mm256_shuffle_epi32(high, 0x00), _mm256_shuffle_epi32(high, 0x55), _mm256_shuffle_epi32(high, 0xaa), _mm256_shuffle_epi32(high, 0xff)};
				V even = _mm256_setzero_si256(), odd = even;
#pragma GCC unroll 8
				for (int j = 0; j < 8; ++j) {
					V c = matrix[8 * group + j];
					even = _mm256_add_epi64(even, _mm256_mul_epu32(x[j], c));
					odd = _mm256_add_epi64(odd, _mm256_mul_epu32(x[j], _mm256_srli_epi64(c, 32)));
				}
				if constexpr (groups == 1) total = O::reduce8(even, odd);
				else total = group ? _mm256_add_epi32(total, reduce8(even, odd)) : reduce8(even, odd);
			}
			if constexpr (groups == 2) total = _mm256_min_epu32(total, _mm256_sub_epi32(total, _mm256_set1_epi32(O::mod)));
			V factor = O::load8(inv + i + 8);
			if constexpr (groups == 1) factor = _mm256_min_epu32(factor, _mm256_sub_epi32(factor, _mm256_set1_epi32(O::mod)));
			V next = O::mul8(total, factor);
			next = _mm256_min_epu32(next, _mm256_sub_epi32(next, _mm256_set1_epi32(O::mod)));
			O::store8(out + i, triangular(h, p));
			if constexpr (groups == 2) previous = h;
			h = next;
			if constexpr (kind == Kind::power) for (int j = 0; j < 8 * groups; ++j) {
				V value = _mm256_add_epi32(matrix[j], delta[j]);
				matrix[j] = _mm256_min_epu32(value, _mm256_sub_epi32(value, _mm256_set1_epi32(O::mod)));
			}
		}
		O::store8(out + i, triangular(h, p));
		return i + 8;
	}

	template <Kind kind>
	__attribute__((target("avx2"))) static int near_blocks(U *out, int i, int end, const Tap *taps, int count, const U *inv, const U *p, const U *q) {
		const int width = taps[count - 1].degree;
		if constexpr (kind == Kind::logarithm) if (i == width) {
			mint value = mint::word(out[i]);
			for (int j = 0; j < count; ++j) value += mint::word(taps[j].constant) * mint::word(out[i - taps[j].degree]);
			out[i++] = canonical(value.v);
		}
		constexpr int limit = kind == Kind::power || kind == Kind::exponential ? 16 : 8;
		std::array<mint, limit> constant{}, slope{};
		for (int j = 0; j < count; ++j) {
			constant[taps[j].degree] = mint::word(taps[j].constant);
			slope[taps[j].degree] = mint::word(taps[j].slope);
		}
		V coefficients[limit - 1], steps[limit - 1];
		for (int j = 0; j < width; ++j) {
			std::array<std::uint32_t, 8> first{}, step{};
			for (int t = 0; t < 8; ++t) {
				mint a = 0, b = 0;
				for (int u = 0; u <= t && u + j < width; ++u) {
					const int d = u + j + 1;
					mint factor = mint::word((kind == Kind::power || kind == Kind::exponential ? q : p)[t - u]);
					a += factor * (constant[d] + mint(u) * slope[d]);
					if constexpr (kind == Kind::power) b += factor * slope[d];
				}
				first[t] = canonical((a + mint(i) * b).v);
				if constexpr (kind == Kind::power) step[t] = canonical((mint(8) * b).v);
			}
			coefficients[j] = O::load8(first.data());
			if constexpr (kind == Kind::power) steps[j] = O::load8(step.data());
		}
		if constexpr (kind == Kind::power || kind == Kind::exponential) if (end - i >= 8192) {
			if (width <= 8) return chained<kind, 1>(out, i, end, width, inv, p, coefficients, steps);
			return chained<kind, 2>(out, i, end, width, inv, p, coefficients, steps);
		}
		for (; end - i >= 8; i += 8) {
			V even = _mm256_setzero_si256(), odd = even;
			for (int j = 0; j < width; ++j) {
				V x = _mm256_set1_epi32(out[i - 1 - j]), c = coefficients[j];
				even = _mm256_add_epi64(even, _mm256_mul_epu32(x, c));
				odd = _mm256_add_epi64(odd, _mm256_mul_epu32(x, _mm256_srli_epi64(c, 32)));
				if constexpr (kind == Kind::power) {
					V next = _mm256_add_epi32(c, steps[j]);
					coefficients[j] = _mm256_min_epu32(next, _mm256_sub_epi32(next, _mm256_set1_epi32(O::mod)));
				}
			}
			V value = reduce8(even, odd);
			if constexpr (kind == Kind::power || kind == Kind::exponential) value = triangular(canonical8(O::mul8(value, O::load8(inv + i))), p);
			O::store8(out + i, value);
		}
		return i;
	}
	template <Kind kind>
	__attribute__((target("avx2"))) static int blocks(U *out, int i, int end, const Tap *taps, int near, int count, const U *inv, const U *p, const U *q) {
		if (end - i < 8) return i;
		if constexpr (kind == Kind::inverse || kind == Kind::logarithm)
			if (count && taps[count - 1].degree < 16 && end - i >= 8192) i = homogeneous<kind>(out, i, end, taps, count);
		if constexpr (kind == Kind::power || kind == Kind::exponential)
			if (near && taps[count - 1].degree < 16 && end - i >= 8192) return near_blocks<kind>(out, i, end, taps, count, inv, p, q);
		if (count == near && count && end - i >= 256) return near_blocks<kind>(out, i, end, taps, count, inv, p, q);
		V coefficients[64];
		U steps[64];
		if constexpr (kind == Kind::power) {
			const V offsets = _mm256_setr_epi32(0, O::one, O::in(2), O::in(3), O::in(4), O::in(5), O::in(6), O::in(7));
			const V index = O::add8(_mm256_set1_epi32(O::in(i)), offsets);
			for (int j = 0; j < count; ++j) {
				coefficients[j] = canonical8(O::add8(_mm256_set1_epi32(taps[j].constant), O::mul8(index, _mm256_set1_epi32(taps[j].slope))));
				steps[j] = canonical(O::mul(O::in(8), taps[j].slope));
			}
		}
		for (; end - i >= 8; i += 8) block<kind>(out, i, taps, near, count, inv, p, q, coefficients, steps);
		return i;
	}
	__attribute__((target("avx2"))) static int scale8(U *out, const U *factors, int n) {
		int i = 1;
		for (; n - i >= 8; i += 8) O::store8(out + i, O::mul8(O::load8(out + i), O::load8(factors + i)));
		return i;
	}
	template <bool exponential = false, int streams = 1>
	__attribute__((target("avx2"))) static void geometric8(U *out, int n, U initial, U ratio, const U *inv = nullptr) {
		U first[8], p[8], step = O::one;
		for (int j = 0; j < 8; ++j) {
			step = O::mul(step, ratio);
			if (exponential) p[j] = step;
			first[j] = initial;
			initial = O::mul(initial, ratio);
			if (exponential && j < 7) initial = O::mul(initial, inv[j + 1]);
		}
		V value[streams], factor = _mm256_set1_epi32(step);
		value[0] = O::load8(first);
		for (int j = 1; j < streams; ++j) value[j] = O::mul8(value[j - 1], factor);
		for (int j = 0; j < streams; ++j) O::store8(out + 8 * j, value[j]);
		for (int j = 1; j < streams; j *= 2) step = O::mul(step, step);
		factor = _mm256_set1_epi32(step);
		int i = 8 * streams;
		for (; n - i >= 8 * streams; i += 8 * streams) for (int k = 0; k < streams; ++k) {
			if (exponential) {
				V x = O::load8(inv + i);
#pragma GCC unroll 3
				for (int s = 1; s < 8; s *= 2) {
					V j = _mm256_sub_epi32(_mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7), _mm256_set1_epi32(s));
					x = O::mul8(x, _mm256_blendv_epi8(_mm256_permutevar8x32_epi32(x, j), _mm256_set1_epi32(O::one), _mm256_srai_epi32(j, 31)));
				}
				value[k] = O::mul8(x, O::mul8(O::load8(p), _mm256_permutevar8x32_epi32(value[k], _mm256_set1_epi32(7))));
			} else value[k] = O::mul8(value[k], factor);
			O::store8(out + i + 8 * k, value[k]);
		}
		for (; i < n; ++i) {
			U x = O::mul(out[i - 1], ratio);
			out[i] = exponential ? O::mul(x, inv[i]) : x;
		}
	}

#endif
	template <bool exponential = false>
	static void geometric(Series &out, mint initial, mint ratio, const mint *inv = nullptr) {
#if CP_X86
		if (out.size() >= 8 && O::vectorized()) {
			if (!exponential && out.size() >= 256) geometric8<false, 4>(reinterpret_cast<U *>(out.data()), out.size(), initial.v, ratio.v);
			else geometric8<exponential>(reinterpret_cast<U *>(out.data()), out.size(), initial.v, ratio.v, reinterpret_cast<const U *>(inv));
			return;
		}
#endif
		for (int i = 0; i < int(out.size()); ++i) {
			out[i] = initial;
			initial *= ratio;
			if constexpr (exponential) if (i + 1 < int(out.size())) initial *= inv[i + 1];
		}
	}
	static void scale(Series &out, const mint *factors) {
		int i = 1;
#if CP_X86
		if (O::vectorized()) i = scale8(reinterpret_cast<U *>(out.data()), reinterpret_cast<const U *>(factors), out.size());
#endif
		for (; i < int(out.size()); ++i) out[i] *= factors[i];
	}
	static Series zeros(int n) {
		Series result;
#if CP_GCC_LINUX64
		if (O::vectorized()) prepare_fps_output(result, n);
#endif
		result.resize(n);
		return result;
	}
	template <Kind kind>
	static Series expand(const Terms &terms, int n, mint initial, mint exponent, int shift) {
		Series out = zeros(n + shift);
		out[shift] = initial;
		const int bound = (n - 1) / terms[0].first;
		mint inv[257];
		inv[1] = 1;
		for (int i = 2; i <= bound; ++i) inv[i] = -inv[O::mod % i] * (O::mod / i);
		int budget = n / 192;
		auto enumerate = [&](auto &self, int first, int degree, int count, mint value) -> bool {
			for (int j = first; j < int(terms.size()); ++j) {
				auto [d, x] = terms[j];
				if (d >= n - degree) break;
				mint v = value;
				for (int m = 1, k = degree; d < n - k; ++m) {
					if (--budget < 0) return false;
					k += d;
					v *= x * inv[m];
					if constexpr (kind == Kind::inverse) v *= mint(-count - m);
					if constexpr (kind == Kind::logarithm) if (count + m > 1) v *= mint(1 - count - m);
					if constexpr (kind == Kind::power) v *= exponent - mint(count + m - 1);
					out[shift + k] += v;
					if (!self(self, j + 1, k, count + m, v)) return false;
				}
			}
			return true;
		};
		if (!enumerate(enumerate, 0, 0, 0, kind == Kind::logarithm ? mint(1) : initial)) return {};
		return out;
	}
	template <Kind kind>
	static Series get(Terms terms, int n, mint initial, mint exponent, const mint *(*inverses)(int), int shift = 0) {
		assert(n >= 0 && terms.size() <= 64 && (kind == Kind::inverse || unsigned(n) < O::mod));
		if (n && shift && terms.empty()) {
			Series out = zeros(n + shift);
			out[shift] = initial;
			return out;
		}
		if (n >= 4096 && terms.size() >= 2 && (n - 1) / terms[0].first <= 256) {
			auto result = expand<kind>(terms, n, initial, exponent, shift);
			if (!result.empty()) return result;
		}
		auto result = SparseBase<SparseSeries>::get<kind>(std::move(terms), n, initial, exponent, inverses);
		if (shift) result.insert(result.begin(), shift, mint(0));
		return result;
	}
	template <Kind kind>
	static Series solve(const Terms &terms, int n, mint initial, mint exponent, const mint *inverses) {
		std::vector<Tap> taps;
		Series result = zeros(n);
		U *out = reinterpret_cast<U *>(result.data());
		const U *inv = reinterpret_cast<const U *>(inverses);
		for (auto [j, x] : terms) {
			mint c = 0, s = 0;
			if constexpr (kind == Kind::inverse || kind == Kind::logarithm) c = -x;
			if constexpr (kind == Kind::exponential) c = x * mint(j);
			if constexpr (kind == Kind::power) c = (exponent + mint(1)) * mint(j) * x, s = -x;
			taps.push_back({j, canonical(c.v), canonical(s.v)});
			if constexpr (kind == Kind::logarithm) out[j] = canonical((x * mint(j)).v);
		}
		std::array<std::uint32_t, 8> p{}, q{};
		p[0] = q[0] = O::one;
		if (n >= 8) for (int i = 1; i < 8; ++i) {
			mint a = 0, b = 0;
			for (const auto &tap : taps) {
				int j = tap.degree;
				if (j > i) break;
				mint c = mint::word(tap.constant), s = mint::word(tap.slope);
				a += (c + mint(i) * s) * mint::word(p[i - j]);
				b += (-c + mint(i - j) * s) * mint::word(q[i - j]);
			}
			if constexpr (kind == Kind::power || kind == Kind::exponential) a *= inverses[i], b *= inverses[i];
			p[i] = canonical(a.v), q[i] = canonical(b.v);
		}
		out[0] = canonical(initial.v);
		int active = 0, i = 1;
		[[maybe_unused]] int near = 0;
		while (i < n) {
			while (active < int(taps.size()) && taps[active].degree <= i) {
				near += taps[active].degree < 8;
				++active;
			}
			int end = active < int(taps.size()) ? taps[active].degree : n;
			if (!active) { i = end; continue; }
#if CP_X86
			if (O::vectorized()) i = blocks<kind>(out, i, end, taps.data(), near, active, inv, p.data(), q.data());
#endif
			for (; i < end; ++i) {
				U x = 0;
				for (int first = 0; first < active; first += 12) {
					std::uint64_t total = 0;
					for (int j = first; j < std::min(active, first + 12); ++j) {
						U c = taps[j].constant;
						if constexpr (kind == Kind::power) c = canonical(O::add(c, O::mul(O::in(i), taps[j].slope)));
						total += std::uint64_t(c) * out[i - taps[j].degree];
					}
					x = O::add(x, O::reduce(total) % O::mod);
				}
				if constexpr (kind == Kind::logarithm) x = O::add(x, out[i]);
				if constexpr (kind == Kind::power || kind == Kind::exponential) x = O::mul(x, inv[i]);
				out[i] = canonical(x);
			}
		}
		if constexpr (kind == Kind::logarithm) scale(result, inverses);
		return result;
	}

};
}
#if CP_GCC_X86
#pragma GCC pop_options
#endif
#endif
