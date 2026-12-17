#ifndef LI_CHAO_TREE_HPP
#define LI_CHAO_TREE_HPP

#include "../components/radix_sort.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

template <class T = std::int64_t, bool maximize = false, class R = std::conditional_t<std::is_integral_v<T>, std::conditional_t<(sizeof(T) < 8), std::int64_t, __int128_t>, T>>
class LiChaoTree {
	static_assert((std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= 8) || std::is_floating_point_v<T>);
	struct Line {
		T a, b;
		template <class V>
		V eval(T x) const { return V(R(a) * R(x) + R(b)); }
	};
	int n = 0, base = 1;
	bool wide = false, dense = false;
	std::vector<T> xs;
	std::vector<Line> lines;
	std::vector<std::uint8_t> state;
	template <class V>
	static bool better(V a, V b) {
		if constexpr (maximize) return a > b;
		else return a < b;
	}
	template <class V>
	void insert(int k, int l, int width, Line f) {
		for (;;) {
			Line &g = lines[k];
			if (!(state[k] & 1)) {
				g = f;
				state[k] = 3;
				return;
			}
			if (f.a == g.a) {
				if (better(f.b, g.b)) g = f;
				return;
			}
			int half = width >> 1, m = l + half;
			if (better(f.template eval<V>(xs[m]), g.template eval<V>(xs[m]))) std::swap(f, g);
			if (!half) return;
			bool right = better(f.a, g.a);
			int edge = right ? l + width - 1 : l;
			if (!better(f.template eval<V>(xs[edge]), g.template eval<V>(xs[edge]))) return;
			k = k * 2 + right;
			l = right ? m : l;
			width = half;
		}
	}
	template <class V>
	bool dominated(int k, int l, int r, Line f) {
		if (state[k] & 1) {
			const Line &g = lines[k];
			if (f.a == g.a) return !better(f.b, g.b);
			const T x = xs[better(f.a, g.a) ? r - 1 : l];
			return !better(f.template eval<V>(x), g.template eval<V>(x));
		}
		state[k] = 2;
		return false;
	}
	template <class V, bool Right>
	void insert_side(int k, int l, int width, int bound, Line f) {
		while (bound != (Right ? l + width : l)) {
			if (dominated<V>(k, Right ? l : bound, Right ? bound : l + width, f)) return;
			width >>= 1;
			k *= 2;
			const int m = l + width;
			if constexpr (Right) {
				if (bound > m) {
					insert<V>(k, l, width, f);
					++k;
					l = m;
				}
			} else {
				if (bound < m) insert<V>(k + 1, m, width, f);
				else {
					++k;
					l = m;
				}
			}
		}
		insert<V>(k, l, width, f);
	}
	template <class V>
	void insert_segment(int ql, int qr, Line f) {
		int k = 1, l = 0, width = base;
		while (ql != l && qr != l + width) {
			if (dominated<V>(k, ql, qr, f)) return;
			width >>= 1;
			k *= 2;
			const int m = l + width;
			if (ql >= m) {
				++k;
				l = m;
			} else if (qr > m) {
				insert_side<V, false>(k, l, width, ql, f);
				insert_side<V, true>(k + 1, m, width, qr, f);
				return;
			}
		}
		if (ql == l) insert_side<V, true>(k, l, width, qr, f);
		else insert_side<V, false>(k, l, width, ql, f);
	}

	void check(Line f, int l, int r) {
		if constexpr (std::is_integral_v<T> && std::is_same_v<R, __int128_t>) {
			if (!wide) {
				R a = f.template eval<R>(xs[l]), b = f.template eval<R>(xs[r - 1]);
				wide = a != R(std::int64_t(a)) || b != R(std::int64_t(b));
			}
		}
	}
	template <class F>
	decltype(auto) dispatch(F f) const {
		if constexpr (std::is_integral_v<T> && std::is_same_v<R, __int128_t>) {
			if (!wide) return f.template operator()<std::int64_t>();
		}
		return f.template operator()<R>();
	}

	int lower(T x) const {
		if (n <= 1) return n && xs[0] < x;
		if constexpr (std::is_integral_v<T>)
			if (dense) return int(std::clamp<__int128_t>(__int128_t(x) - xs[0], 0, n));
		int i = 0;
		for (int step = base >> 1; step; step >>= 1) i += int(xs[i + step - 1] < x) * step;
		return std::min(n, i + int(xs[i] < x));
	}

	template <class V>
	std::optional<R> query_impl(int i) const {
		assert(0 <= i && i < n);
		V result = maximize ? std::numeric_limits<V>::lowest() : std::numeric_limits<V>::max();
		bool found = false;
		for (int d = std::countr_zero(unsigned(base)); d >= 0; --d) {
			const int k = (base + i) >> d;
			if (!state[k]) break;
			if (state[k] & 1) {
				V value = lines[k].template eval<V>(xs[i]);
				if ((std::is_floating_point_v<V> && !found) || better(value, result)) result = value;
				found = true;
			}
		}
		if (found) return result;
		return std::nullopt;
	}

  public:
	using value_type = R;
	explicit LiChaoTree(std::vector<T> coordinates = {}) { build(std::move(coordinates)); }
	void build(std::vector<T> coordinates) {
		if (!std::is_sorted(coordinates.begin(), coordinates.end())) {
			if (coordinates.size() < 2048) std::sort(coordinates.begin(), coordinates.end());
			else radix_sort_detail::sort_by_key<11>(coordinates, [](T value) { return value; });
		}
		coordinates.erase(std::unique(coordinates.begin(), coordinates.end()), coordinates.end());
		assert(coordinates.size() <= std::size_t(1) << 29);
		n = static_cast<int>(coordinates.size());
		if constexpr (std::is_integral_v<T>) dense = n && __int128_t(coordinates.back()) - coordinates[0] == n - 1;
		base = int(std::bit_ceil(unsigned(std::max(1, n))));
		xs = std::move(coordinates);
		if (n) xs.resize(base, xs.back());
		lines.resize(base * 2);
		state.assign(base * 2, 0);
		wide = false;
	}
	int size() const { return n; }
	void clear() {
		std::fill(state.begin(), state.end(), 0);
		wide = false;
	}
	T coordinate(int i) const {
		assert(0 <= i && i < n);
		return xs[i];
	}
	int index(T x) const {
		int i = lower(x);
		assert(i < n && xs[i] == x);
		return i;
	}
	void add_line(T a, T b) {
		if (n) {
			Line f{a, b};
			check(f, 0, n);
			dispatch([&]<class V>() { insert<V>(1, 0, base, f); });
		}
	}
	void add_segment_index(int l, int r, T a, T b) {
		assert(0 <= l && l <= r && r <= n);
		if (l < r) {
			Line f{a, b};
			check(f, l, r);
			dispatch([&]<class V>() { insert_segment<V>(l, r == n ? base : r, f); });
		}
	}
	void add_segment(T l, T r, T a, T b) {
		assert(l <= r);
		int left = lower(l);
		int right = lower(r);
		add_segment_index(left, right, a, b);
	}
	std::optional<R> query_index(int i) const {
		return dispatch([&]<class V>() { return query_impl<V>(i); });
	}
	std::optional<R> query(T x) const { return query_index(index(x)); }
};

#endif
