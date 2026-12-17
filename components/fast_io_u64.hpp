#ifndef CP_COMPONENTS_FAST_IO_U64_HPP
#define CP_COMPONENTS_FAST_IO_U64_HPP
#include "fast_io_residue_input.hpp"
namespace fast_io_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
struct U64Parser {
	using T = std::uint64_t;
	using V = __m256i;
	alignas(64) static constexpr auto mask = [] {
		std::array<unsigned char, 96> x{};
		for (int i = 0; i < 96; ++i) x[i] = i < 32 ? 255 : '0';
		return x;
	}();
	static V load(const void *p) { return _mm256_loadu_si256(static_cast<const V *>(p)); }
	static unsigned sep(const char *p) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpgt_epi8(_mm256_set1_epi8(33), load(p))));
	}
	static V part(const char *p, std::size_t n) {
		auto d = _mm256_subs_epu8(load(p - 32), load(mask.data() + n));
		return _mm256_madd_epi16(_mm256_maddubs_epi16(d, _mm256_set1_epi16(266)), _mm256_set1_epi32(65636));
	}
	[[gnu::always_inline]] static V pair(const char *&p, T &bad) {
		const T all = sep(p) | (T(sep(p + 32)) << 32);
		const unsigned i = std::countr_zero(all), j = std::countr_zero(all & (all - 1));
		const unsigned n = (j - i - 1) & 63;
		bad |= (i - 1) | (n - 1) | (j >> 1);
		auto x = _mm256_packus_epi32(part(p + i, i), part(p + j, n));
		p += j + 1;
		return _mm256_madd_epi16(x, _mm256_set1_epi32(75536));
	}
	[[gnu::always_inline]] static V join(V x, V y) {
		const auto hi = _mm256_permute2x128_si256(x, y, 0x20), lo = _mm256_permute2x128_si256(x, y, 0x31);
		constexpr T base = 10000000000000000ULL;
		const auto a = _mm256_mul_epu32(_mm256_srli_epi64(hi, 32), _mm256_set1_epi32(int(base)));
		const auto b = _mm256_mullo_epi32(hi, _mm256_set1_epi32(int(base >> 32)));
		const auto c = _mm256_mul_epu32(lo, _mm256_set1_epi32(100000000));
		return _mm256_add_epi64(_mm256_add_epi64(a, b), _mm256_add_epi64(c, _mm256_srli_epi64(lo, 32)));
	}
	static void store(T *a, T *b, V v) {
		_mm_storeu_si128(reinterpret_cast<__m128i *>(a), _mm256_castsi256_si128(v));
		_mm_storeu_si128(reinterpret_cast<__m128i *>(b), _mm256_extracti128_si256(v, 1));
	}
	[[gnu::noinline]] static std::size_t parse(const char *&p, const char *limit, T *out, std::size_t count) {
		constexpr std::size_t chunk = 32768;
		alignas(32) T buf[3][chunk / 2 + 32];
		while (count >= 1024 && limit - p >= 1152) {
			const auto step = std::min({chunk, (count - 64) / 2, std::size_t(limit - p - 128) / 4});
			const char *s[4] = {p}, *e[4];
			for (int j = 0; j < 4; ++j) {
				const auto at = p + (j + 1) * step;
				const auto hit = sep(at);
				if (!hit) return count;
				e[j] = at + 1 + std::countr_zero(hit);
				if (j < 3) s[j + 1] = e[j];
			}
			T bad = 0;
			std::size_t pos = 0;
			for (;;) {
				auto left = e[0] - s[0];
				for (int j = 1; j < 4; ++j) left = std::min(left, e[j] - s[j]);
				if (left < 65) break;
				if (bad >= 32) return count;
				for (auto it = left / 65; it; --it, pos += 2) {
					auto a = pair(s[0], bad), b = pair(s[1], bad), c = pair(s[2], bad), d = pair(s[3], bad);
					store(out + pos, buf[0] + pos, join(a, b));
					store(buf[1] + pos, buf[2] + pos, join(c, d));
				}
			}
			if (bad >= 32) return count;
			std::size_t used = 0;
			for (int j = 0; j < 4; ++j) {
				if (j) std::memcpy(out + used, buf[j - 1], 8 * pos);
				used += pos;
				while (s[j] < e[j]) {
					const auto n = std::countr_zero(sep(s[j]));
					if (!n || n > 20) return count;
					const auto v = join(_mm256_madd_epi16(_mm256_packus_epi32(part(s[j] + n, n), _mm256_setzero_si256()),
														  _mm256_set1_epi32(75536)),
										_mm256_setzero_si256());
					out[used++] = _mm256_extract_epi64(v, 0);
					s[j] += n + 1;
				}
			}
			p = e[3];
			out += used;
			count -= used;
		}
		return count;
	}
	static void read(ResidueInput &in, std::span<T> out) {
		if (in.fallback) {
			for (auto &v : out) in.read(v);
			return;
		}
		const char *p = in.p;
		while (!out.empty() && in.p - p < 32) {
			in.read(out[0]);
			out = out.subspan(1);
		}
		if (out.empty()) return;
		while (in.p < in.end && *in.p <= ' ') ++in.p;
		out = out.last(parse(in.p, in.end, out.data(), out.size()));
		for (auto &v : out) in.read(v);
	}
};
struct U64Writer {
	using T = std::uint64_t;
	using V = __m256i;
	static constexpr auto prefix = [] {
		std::array<std::array<char, 4>, 1845> t{};
		for (unsigned i = 0; i < t.size(); ++i) {
			int x = i;
			for (int j = 3; j >= 0; --j, x /= 10) t[i][j] = x ? char('0' + x % 10) : ' ';
		}
		return t;
	}();
	static V lane(T x) { return _mm256_set1_epi64x(x); }
	static V packed(int k) { return _mm256_set1_epi32(k); }
	static V pair16(int k) {
		auto v = _mm256_set1_epi16(k);
		asm("" : "+x"(v));
		return v;
	}
	static V digits(V v) {
		const auto t = _mm256_mulhi_epu16(v, pair16(6554));
		return _mm256_or_si256(_mm256_sub_epi16(_mm256_slli_epi16(v, 8), _mm256_mullo_epi16(t, pair16(2559))),
							   pair16(0x3030));
	}
	static V blank(V v, V start) {
		const auto zero = _mm256_setzero_si256();
		const auto d = _mm256_and_si256(v, _mm256_set1_epi8(15));
		const auto more =
			_mm256_or_si256(_mm256_slli_si256(_mm256_cmpeq_epi64(d, zero), 8), _mm256_setr_epi64x(-1, 0, -1, 0));
		const auto cutoff = _mm256_or_si256(d, _mm256_setr_epi64x(0, 1LL << 56, 0, 1LL << 56));
		const auto lead = _mm256_xor_si256(cutoff, _mm256_add_epi64(cutoff, lane(~T(0))));
		return _mm256_blendv_epi8(v, _mm256_set1_epi8(' '), _mm256_and_si256(_mm256_and_si256(lead, start), more));
	}
	struct alignas(32) Fields {
		V top, quads;
	};
	[[gnu::always_inline]] static Fields split(const T *x) {
		const auto v = _mm256_loadu_si256(reinterpret_cast<const V *>(x));
		constexpr T scale = T((__uint128_t(1) << 71) / 1000000000000ULL);
		const auto a = _mm256_srli_epi64(_mm256_mul_epu32(_mm256_srli_epi64(v, 32), lane(scale)), 39);
		const auto b = _mm256_sub_epi64(v, _mm256_slli_epi64(_mm256_mul_epu32(a, lane(244140625)), 12));
		const auto adj = _mm256_cmpgt_epi64(b, lane(999999999999ULL));
		const auto t = _mm256_sub_epi64(a, adj);
		const auto r = _mm256_sub_epi64(b, _mm256_and_si256(adj, lane(1000000000000ULL)));
		const auto h = _mm256_srli_epi64(_mm256_mul_epu32(t, lane(109951163)), 40);
		const auto m = _mm256_srli_epi64(_mm256_mul_epu32(_mm256_srli_epi64(r, 8), lane(1441151881)), 49);
		const auto lo = _mm256_sub_epi32(r, _mm256_mullo_epi32(m, packed(100000000)));
		const auto u = _mm256_add_epi32(_mm256_sub_epi32(t, _mm256_mullo_epi32(h, packed(10000))), _mm256_slli_epi32(m, 16));
		const auto q = _mm256_srli_epi64(_mm256_mul_epu32(lo, lane(109951163)), 40);
		const auto rest = _mm256_add_epi32(_mm256_slli_epi32(lo, 16), _mm256_mullo_epi32(q, packed(1 - 10000 * 65536)));
		return {h, _mm256_blend_epi32(u, _mm256_slli_epi64(rest, 32), 0xaa)};
	}
	[[gnu::always_inline]] static void emit(char *p, Fields a, Fields b) {
		V d0[2], d1[2];
		Fields fields[2] = {a, b};
#pragma GCC unroll 2
		for (int i = 0; i < 2; ++i) {
			const auto q = fields[i].quads;
			const auto h = _mm256_srli_epi16(_mm256_mulhi_epu16(q, pair16(5243)), 3);
			const auto l = _mm256_sub_epi16(q, _mm256_mullo_epi16(h, pair16(100)));
			d0[i] = digits(_mm256_unpacklo_epi16(h, l));
			d1[i] = digits(_mm256_unpackhi_epi16(h, l));
		}
		const auto z0 = _mm256_cmpeq_epi64(a.top, _mm256_setzero_si256()),
				   z1 = _mm256_cmpeq_epi64(b.top, _mm256_setzero_si256());
		if (_mm256_movemask_epi8(_mm256_or_si256(z0, z1))) [[unlikely]] {
			d0[0] = blank(d0[0], _mm256_unpacklo_epi64(z0, z0));
			d1[0] = blank(d1[0], _mm256_unpackhi_epi64(z0, z0));
			d0[1] = blank(d0[1], _mm256_unpacklo_epi64(z1, z1));
			d1[1] = blank(d1[1], _mm256_unpackhi_epi64(z1, z1));
		}
#pragma GCC unroll 2
		for (int i = 0; i < 2; ++i, p += 84) {
			alignas(32) T hs[4];
			_mm256_store_si256(reinterpret_cast<V *>(hs), fields[i].top);
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) std::memcpy(p + 21 * j, prefix[hs[j]].data(), 4);
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 4), _mm256_castsi256_si128(d0[i]));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 25), _mm256_castsi256_si128(d1[i]));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 46), _mm256_extracti128_si256(d0[i], 1));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 67), _mm256_extracti128_si256(d1[i], 1));
		}
	}
	static void fill(char *p, const T *v, std::size_t n) {
		std::size_t i = 0;
		if (n >= 8) {
			auto a = split(v), b = split(v + 4);
			for (i = 8; i < n / 8 * 8; i += 8) {
				auto c = split(v + i), d = split(v + i + 4);
				emit(p + 21 * (i - 8), a, b);
				a = c;
				b = d;
			}
			emit(p + 21 * (i - 8), a, b);
		}
		if (i < n) {
			alignas(32) T tail[8]{};
			std::copy(v + i, v + n, tail);
			emit(p + 21 * i, split(tail), split(tail + 4));
		}
	}
};
#pragma GCC pop_options
#endif
inline void read_u64(ResidueInput &input, std::span<std::uint64_t> values) {
#if CP_GCC_LINUX64
	if (values.size() >= 1024 && __builtin_cpu_supports("avx2")) return U64Parser::read(input, values);
#endif
	for (auto &x : values) input.read(x);
}
class U64Output {
	FastOutput &out;
#if CP_GCC_LINUX64
	static constexpr std::size_t block = 8192;
	alignas(64) char text[21 * block];
	bool ready = false;
#endif
public:
	explicit U64Output(FastOutput &output) : out(output) {}
	void write(std::span<const std::uint64_t> values, bool last = true) {
#if CP_GCC_LINUX64
		if (values.size() >= 128 && __builtin_cpu_supports("avx2")) {
			if (!ready) {
				std::memset(text, ' ', sizeof(text));
				ready = true;
			}
			while (!values.empty()) {
				const auto count = std::min(block, values.size());
				U64Writer::fill(text, values.data(), count);
				values = values.subspan(count);
				if (values.empty() && last) text[21 * count - 1] = '\n';
				BulkOutput::write(out, std::string_view(text, 21 * count));
				if (values.empty() && last) text[21 * count - 1] = ' ';
			}
			return;
		}
#endif
		for (std::size_t i = 0; i < values.size(); ++i) {
			out.write(values[i]);
			out.write(i + 1 == values.size() && last ? '\n' : ' ');
		}
		if (values.empty() && last) out.write('\n');
	}
};
}
#endif
