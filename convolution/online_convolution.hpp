#ifndef ONLINE_CONVOLUTION_HPP
#define ONLINE_CONVOLUTION_HPP

#include "../components/ntt.hpp"
#include "../components/fps_log.hpp"
#include <algorithm>
#include <optional>
#include <bit>
#include <cassert>
#include <type_traits>
#include <vector>

#ifndef CP_ONLINE_CONVOLUTION_API
#define CP_ONLINE_CONVOLUTION_API 1

template <class T = mint>
class OnlineConvolution {
	static_assert(T::mod() == 998244353);
	using M = mint;
	using NTT = fps_detail::NTT;
	using V = std::vector<M>;
	using Buffer = std::vector<unsigned>;
	struct Prefix { V a, b; };
	static constexpr int block_size = 8;
	int limit, small_size = 0;
	struct Small { M a[block_size], b[block_size], c[block_size]; };
	std::optional<Small> small;
	static M import(T x) {
		M value;
		if constexpr (std::is_same_v<T, M>) value = x;
		else value = M::raw(x.val());
		return M::word(std::min(value.v, value.v - M::mod()));
	}
	static T export_value(M x) {
		if constexpr (std::is_same_v<T, M>) return x;
		else return T::raw(x.val());
	}
	static NTT::U *words(V &v) { return reinterpret_cast<NTT::U *>(v.data()); }
	static const NTT::U *words(const V &v) { return reinterpret_cast<const NTT::U *>(v.data()); }

	static M dot(const M *x, const M *y, int n) {
		unsigned long long sum = 0;
		for (int i = 0; i < n; ++i) sum += 1ULL * x[i].v * y[-i].v;
		return M::word(M::reduce(sum % M::mod()));
	}
	struct State {
		V a, b, c;
		Buffer f, g;
		std::vector<Prefix> prefixes;
		static bool zero(const V &src, int d) {
			return d >= 32 && src.back().v == 0 &&
				std::all_of(src.end() - d, src.end(), [](M value) { return value.v == 0; });
		}
		template <bool inverse>
		static void transform(const NTT &plan, unsigned *v, int n, int width) {
#if CP_X86
			if (NTT::vectorized()) return plan.fft8<inverse>(v, n, width);
#endif
			plan.fft<inverse>(v, n, width);
		}
		void add_partial(int n) {
			const int base = n & -block_size, count = n - base;
			unsigned long long sum = 0;
			for (int i = 0; i < count; ++i)
				sum += 1ULL * a[base + i].v * b[n - base - i].v + 1ULL * b[base + i].v * a[n - base - i].v;
			c[n] += M::word(M::reduce(sum % M::mod()));
		}
#if CP_X86
		[[gnu::target("avx2")]] void extend_block(int q, int d, int end) {
			const int n = q == d ? d : 2 * d, level = std::countr_zero(unsigned(n));
			const unsigned scale = M::mod() - (M::mod() - 1) / (n / 8);
			const fps_detail::LogTransform t{fps_detail::ntt_plan(n / 16)};
			if (int(f.size()) < n) f.resize(n);
			if (q == d) {
				auto &p = prefixes.emplace_back();
				p.a.assign(a.begin(), a.end()); p.b.assign(b.begin(), b.end());
				t.forward(words(p.a), n); t.forward(words(p.b), n);
				const unsigned *x[] = {words(p.a)}, *y[] = {words(p.b)};
				t.products(f.data(), x, y, 1, n);
				if (end - q <= n / 2) t.inverse_half<false>(f.data(), n);
				else t.inverse(f.data(), n);
				NTT::scale8(f.data(), end - q, scale);
				for (int i = 0; i < end - q; ++i) c[q + i] = M::word(f[i]) - c[i];
			} else {
				const auto &p = prefixes[level - std::countr_zero(unsigned(2 * block_size))];
				bool za = zero(a, d), zb = zero(b, d);
				if (za && zb) return;
				auto prepare = [&](Buffer &buf, const V &src) {
					if (int(buf.size()) < n) buf.resize(n);
					std::copy_n(words(src) + q - d, d, buf.data());
					t.forward(buf.data(), n, 1, true);
				};
				prepare(f, za ? b : a);
				if (!za && !zb) prepare(g, b);
				const unsigned *x[] = {f.data(), g.data()}, *y[] = {words(za ? p.a : p.b), words(p.a)};
				t.products(f.data(), x, y, za || zb ? 1 : 2, n);
				t.inverse_half<true>(f.data(), n);
				NTT::add_scaled8(words(c) + q, f.data() + d, end - q, scale);
			}
		}
		[[gnu::target("avx2")]] static void combine8(unsigned *a, const unsigned *b, const unsigned *x, const unsigned *y, int n) {
			const auto p = _mm256_set1_epi32(M::mod());
			for (int i = 0; i < n; i += 8) {
				auto u = NTT::load8(a + i), v = NTT::load8(b + i), w = NTT::load8(y + i), z = NTT::load8(x + i);
				auto even = _mm256_add_epi64(_mm256_mul_epu32(u, w), _mm256_mul_epu32(v, z));
				auto odd = _mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(u, 32), _mm256_srli_epi64(w, 32)),
										  _mm256_mul_epu32(_mm256_srli_epi64(v, 32), _mm256_srli_epi64(z, 32)));
				auto value = NTT::reduce8(even, odd);
				NTT::store8(a + i, _mm256_min_epu32(value, _mm256_sub_epi32(value, p)));
			}
		}
#endif
		void extend(int q, int d, int limit) {
			int end = std::min(q + d, limit);
			if (int(c.size()) < end) c.resize(end);
#if CP_X86
			if ((q == d ? d : 2 * d) >= 256 && NTT::vectorized()) return extend_block(q, d, end);
#endif
			if (q == d) {
				auto &p = prefixes.emplace_back();
				p.a.assign(a.begin(), a.end());
				p.b.assign(b.begin(), b.end());
				auto &plan = fps_detail::ntt_plan(q / 2);
				transform<false>(plan, words(p.a), q, q);
				transform<false>(plan, words(p.b), q, q);
				f.resize(q);
				NTT::product(f.data(), words(p.a), words(p.b), q);
				transform<true>(plan, f.data(), q, q);
				plan.scale(f.data(), end - q, M::mod() - (M::mod() - 1) / q);
				for (int k = q; k < end; ++k) c[k] = M::word(f[k - q]) - c[k - q];
			} else {
				int n = 2 * d, level = std::countr_zero(unsigned(n));
				const auto &p = prefixes[level - std::countr_zero(unsigned(2 * block_size))];
				auto &plan = fps_detail::ntt_plan(d);
				auto prepare = [&](Buffer &v, const V &src) {
					if (int(v.size()) < n) v.resize(n);
					for (int i = 0; i < d; ++i) v[i] = v[i + d] = src[q - d + i].v;
					transform<false>(plan, v.data(), n, d);
				};
				bool za = zero(a, d), zb = zero(b, d);
				if (za && zb) return;
				if (za || zb) {
					prepare(f, za ? b : a);
					NTT::product(f.data(), f.data(), words(za ? p.a : p.b), n);
				} else {
					prepare(f, a); prepare(g, b);
#if CP_X86
					if (NTT::vectorized()) combine8(f.data(), g.data(), words(p.a), words(p.b), n);
					else
#endif
						NTT::combine(f.data(), g.data(), words(p.a), words(p.b), n);
				}
				transform<true>(plan, f.data(), n, d);
				const unsigned r = M::mod() - (M::mod() - 1) / n, qr = NTT::quotient(r);
				for (int i = 0; i < end - q; ++i) {
					unsigned x = f[i] + 2 * M::mod() - f[i + d];
					c[q + i] += M::word(NTT::fixed_mul(x, r, qr));
				}
			}
		}
		void reserve(int n) { a.reserve(n); b.reserve(n); c.reserve(n); }
		void clear() { a.clear(); b.clear(); c.clear(); f.clear(); g.clear(); prefixes.clear(); }
	};
	std::vector<State> storage;
	State &large() { return storage.empty() ? storage.emplace_back() : storage.front(); }
public:
	explicit OnlineConvolution(int max_size = 1 << 23) : limit(max_size) { assert(0 <= limit && limit <= (1 << 23)); }
	int size() const { return small_size || storage.empty() ? small_size : int(storage.front().a.size()); }
	int max_size() const { return limit; }
	bool empty() const { return size() == 0; }
	void reserve(int n) {
		assert(0 <= n && n <= limit);
		if (n > block_size) large().reserve(n);
	}
	void clear() { small_size = 0; if (!storage.empty()) storage.front().clear(); }
	T operator[](int i) const {
		assert(0 <= i && i < size());
		return export_value(small_size ? small->c[i] : storage.front().c[i]);
	}
	T pending() const {
		int n = size();
		assert(n < limit);
		if (n < 2) return export_value(M(0));
		if (small_size) return export_value(dot(small->a + 1, small->b + n - 1, n - 1));
		return export_value(storage.front().c[n]);
	}
	[[gnu::always_inline]] T push(T x, T y) {
		int n = size();
		assert(n < limit);
		if (n < block_size) {
			if (!n) small.emplace();
			++small_size;
			small->a[n] = import(x); small->b[n] = import(y);
			if (!n) return export_value(small->c[0] = small->a[0] * small->b[0]);
			return export_value(small->c[n] = dot(small->a, small->b + n, n + 1));
		}
		return push_large(x, y, n);
	}
private:
	[[gnu::noinline]] T push_large(T x, T y, int n) {
		auto &s = large();
		if (n == block_size) {
			s.reserve(std::min(limit, 64));
			s.a.assign(small->a, small->a + n); s.b.assign(small->b, small->b + n);
			s.c.assign(small->c, small->c + n);
			small_size = 0;
			s.c.resize(std::min(limit, 2 * n));
			for (int i = n; i < int(s.c.size()); ++i)
				s.c[i] = dot(s.a.data() + (i - n + 1), s.b.data() + n - 1, 2 * n - i - 1);
		}
		s.a.push_back(import(x)); s.b.push_back(import(y));
		unsigned long long edge = 1ULL * s.a[n].v * s.b[0].v + 1ULL * s.b[n].v * s.a[0].v;
		M value = s.c[n] += M::word(M::reduce(edge));
		int q = n + 1;
		if (q < limit) {
			if (q & (block_size - 1)) s.add_partial(q);
			else s.extend(q, q & -q, limit);
		}
		return export_value(value);
	}
};

#endif

#endif
