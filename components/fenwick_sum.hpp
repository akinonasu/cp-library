#ifndef FENWICK_SUM_HPP
#define FENWICK_SUM_HPP

#include "assert.hpp"
#include <bit>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

namespace fenwick_sum_detail {
template <class A>
inline constexpr bool integer = (std::is_integral_v<A> && !std::is_same_v<A, bool>) ||
	std::is_same_v<A, __int128_t> || std::is_same_v<A, __uint128_t>;
template <bool Subtract = false, class A, class T>
void accumulate(A &value, const T &x) {
	if constexpr (integer<T> && integer<A> && std::numeric_limits<A>::is_signed) {
		if constexpr (Subtract) (void)__builtin_sub_overflow(value, x, &value);
		else (void)__builtin_add_overflow(value, x, &value);
	} else if constexpr (Subtract) value -= x;
	else value += x;
}
}

template <class T>
class FenwickSum {
	std::vector<T> data;

  public:
	FenwickSum() = default;
	explicit FenwickSum(int n) { assert(n >= 0); data.resize(n); }
	explicit FenwickSum(const std::vector<T> &a) { build(a); }
	void build(const std::vector<T> &a) {
		assert(a.size() <= static_cast<unsigned>(std::numeric_limits<int>::max()));
		data = a;
		constexpr unsigned step = sizeof(T) <= 8 ? 2 : 1;
		for (unsigned i = step; i <= data.size(); i += step) {
			if constexpr (step == 2) fenwick_sum_detail::accumulate(data[i - 1], data[i - 2]);
			unsigned p = i + (i & -i);
			if (p <= data.size()) fenwick_sum_detail::accumulate(data[p - 1], data[i - 1]);
		}
	}
	int size() const { return static_cast<int>(data.size()); }
	void add(int p, const T &x) {
		assert(0 <= p && p < size());
		for (unsigned i = unsigned(p) + 1; i <= data.size(); i += i & -i) fenwick_sum_detail::accumulate(data[i - 1], x);
	}
	void add_pair(int p, const T &x, int q, const T &y) {
		assert(0 <= p && p < size() && 0 <= q && q < size());
		unsigned shared = unsigned(p) | ((1u << std::bit_width(unsigned(p ^ q))) - 1);
		unsigned end = shared < data.size() ? shared : unsigned(data.size());
		for (unsigned i = p; i < end; i |= i + 1) fenwick_sum_detail::accumulate(data[i], x);
		for (unsigned i = q; i < end; i |= i + 1) fenwick_sum_detail::accumulate(data[i], y);
		if (shared >= data.size()) return;
		T both = x;
		fenwick_sum_detail::accumulate(both, y);
		if constexpr (std::is_integral_v<T>) if (both == 0) return;
		for (unsigned i = shared; i < data.size(); i |= i + 1) fenwick_sum_detail::accumulate(data[i], both);
	}
	T prefix(int r) const {
		assert(0 <= r && r <= size());
		T result{};
		for (; r; r &= r - 1) fenwick_sum_detail::accumulate(result, data[r - 1]);
		return result;
	}
	template <class Accum>
	Accum prod_as(int l, int r) const {
		assert(0 <= l && l <= r && r <= size());
		Accum result{};
		if (l == r) return result;
		unsigned shared = unsigned(l) & (std::numeric_limits<unsigned>::max() << std::bit_width(unsigned(l ^ r)));
		for (; unsigned(l) != shared; l &= l - 1) fenwick_sum_detail::accumulate<true>(result, data[l - 1]);
		for (; unsigned(r) != shared; r &= r - 1) fenwick_sum_detail::accumulate(result, data[r - 1]);
		return result;
	}
	T prod(int l, int r) const { return prod_as<T>(l, r); }
	int lower_bound(T target) const
		requires requires(const T &a, const T &b) { bool(a < b); bool(a <= b); }
	{
		if (target <= T{}) return 0;
		unsigned p = 0;
		for (unsigned step = std::bit_floor(unsigned(data.size())); step; step >>= 1) {
			unsigned next = p + step;
			if (next <= data.size() && data[next - 1] < target) {
				target -= data[next - 1];
				p = next;
			}
		}
		return int(p);
	}
};

#endif
