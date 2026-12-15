#ifndef ONLINE_CONVOLUTION_HPP
#define ONLINE_CONVOLUTION_HPP

#include "../components/ntt.hpp"
#include "../components/fps_blocked.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <memory>
#include <span>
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
#if CP_GCC_LINUX64
	struct Block {
		using Arena = fps_detail::blocked_poly::Arena;
		using Transform = fps_detail::blocked_poly::Transform;
		Arena arena;
		Transform plan;
		fps_detail::Words a, b;
		explicit Block(int n, int lg) : arena(Transform::words(lg) + 2 * Arena::footprint(n)),
			plan(arena, lg), a(arena.take(n)), b(arena.take(n)) {}
	};
	static fps_detail::Words scratch(Buffer &v, int n) {
		if (int(v.size()) < n + 8) v.resize(n + 8);
		void *p = v.data();
		std::size_t bytes = v.size() * sizeof(unsigned);
		return {static_cast<unsigned *>(std::align(32, n * sizeof(unsigned), p, bytes)), std::size_t(n)};
	}
	[[gnu::target("avx2")]] void extend_block(int q, int d, int end) {
		using namespace fps_detail::blocked_poly;
		int n = q == d ? d : 2 * d, level = std::countr_zero(unsigned(n));
		auto x = scratch(f, n);
		if (q == d) {
			auto block = std::make_shared<Block>(n, level);
			const auto &plan = block->plan;
			detail::mint_forward(plan, a, block->a);
			detail::mint_forward(plan, b, block->b);
			plan.inverse_product(block->a, block->b, x);
			for (int k = q; k < end; ++k) c[k] = M::word(M::reduce(x[k - q])) - c[k - q];
			prefixes.resize(level + 1);
			prefixes[level].block = std::move(block);
		} else {
			const auto &block = *prefixes[level].block;
			auto y = scratch(g, n);
			detail::mint_forward(block.plan, std::span(a).last(d), x);
			detail::mint_forward(block.plan, std::span(b).last(d), y);
			const Transform::Pair terms[] = {{x, block.b}, {y, block.a}};
			block.plan.inverse_product_sum(terms, x, Half::kUpper);
			for (int k = q; k < end; ++k) c[k] += M::word(M::reduce(x[d + k - q]));
		}
	}
#endif
	struct Prefix {
		V a, b;
#if CP_GCC_LINUX64
		std::shared_ptr<const Block> block;
#endif
	};
	int limit;
	V a, b, c;
	Buffer f, g;
	std::vector<Prefix> prefixes;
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
	void extend(int q, int d) {
		int end = std::min(q + d, limit);
		if (int(c.size()) < end) c.resize(end);
		if (d < 16) {
			for (int k = q; k < end; ++k) {
				unsigned long long sum = 0;
				if (q == d) {
					for (int i = k - q + 1; i < q; ++i) sum += 1ULL * a[i].v * b[k - i].v;
				} else {
					for (int i = q - d; i < q; ++i)
						sum += 1ULL * a[i].v * b[k - i].v + 1ULL * b[i].v * a[k - i].v;
				}
				c[k] += M::word(M::reduce(sum % M::mod()));
			}
			return;
		}
#if CP_GCC_LINUX64
		if ((q == d ? d : 2 * d) >= (1 << 14) && NTT::vectorized()) return extend_block(q, d, end);
#endif
		if (q == d) {
			int level = std::countr_zero(unsigned(q));
			prefixes.resize(level + 1);
			auto &p = prefixes[level];
			p.a.assign(a.begin(), a.end());
			p.b.assign(b.begin(), b.end());
			auto &plan = fps_detail::ntt_plan(q / 2);
			plan.fft<false>(words(p.a), q);
			plan.fft<false>(words(p.b), q);
			f.resize(q);
			NTT::product(f.data(), words(p.a), words(p.b), q);
			plan.fft<true>(f.data(), q);
			plan.scale(f.data(), end - q, M::mod() - (M::mod() - 1) / q);
			for (int k = q; k < end; ++k) c[k] = M::word(f[k - q]) - c[k - q];
		} else {
			int n = 2 * d, level = std::countr_zero(unsigned(n));
			const auto &p = prefixes[level];
			auto &plan = fps_detail::ntt_plan(d);
			auto prepare = [&](Buffer &v, const V &src) {
				if (int(v.size()) < n) v.resize(n);
				for (int i = 0; i < d; ++i) v[i] = v[i + d] = src[q - d + i].v;
				plan.fft<false>(v.data(), n, d);
			};
			prepare(f, a); prepare(g, b);
			NTT::combine(f.data(), g.data(), words(p.a), words(p.b), n);
			plan.fft<true>(f.data(), n);
			NTT::add_scaled(words(c) + q, f.data() + d, end - q, M::mod() - (M::mod() - 1) / n);
		}
	}
public:
	explicit OnlineConvolution(int max_size = 1 << 23) : limit(max_size) { assert(0 <= limit && limit <= (1 << 23)); }
	int size() const { return a.size(); }
	int max_size() const { return limit; }
	bool empty() const { return a.empty(); }
	void reserve(int n) {
		assert(0 <= n && n <= limit);
		a.reserve(n); b.reserve(n); c.reserve(n);
	}
	void clear() { a.clear(); b.clear(); c.clear(); f.clear(); g.clear(); prefixes.clear(); }
	T operator[](int i) const { assert(0 <= i && i < size()); return export_value(c[i]); }
	T pending() const { assert(size() < limit); return export_value(size() < int(c.size()) ? c[size()] : M(0)); }
	T push(T x, T y) {
		int n = size();
		assert(n < limit);
		a.push_back(import(x)); b.push_back(import(y));
		if (n >= int(c.size())) c.resize(n + 1);
		c[n] += a[n] * b[0];
		if (n) c[n] += b[n] * a[0];
		int q = n + 1;
		if (q < limit) extend(q, q & -q);
		return export_value(c[n]);
	}
};

#endif

#endif
