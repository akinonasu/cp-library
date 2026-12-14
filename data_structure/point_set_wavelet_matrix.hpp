#ifndef POINT_SET_WAVELET_MATRIX_HPP
#define POINT_SET_WAVELET_MATRIX_HPP

#include "weighted_wavelet_matrix.hpp"
#include "../components/radix_sort.hpp"
#include <numeric>

template <class T = std::int64_t, class Sum = std::conditional_t<(sizeof(T) < 8), std::int64_t, __int128_t>>
class PointSetWaveletMatrix {
	static constexpr bool supports_sum = std::is_integral_v<T> && sizeof(T) <= 8;
	std::vector<T> keys;
	std::vector<int> offsets{0}, current;
	WeightedWaveletMatrix<T, int, Sum> wm;
	void check([[maybe_unused]] int l, [[maybe_unused]] int r) const { assert(0 <= l && l <= r && r <= size()); }
	int find(int p, const T &x) const {
		assert(0 <= p && p < size());
		return std::lower_bound(keys.begin() + offsets[p], keys.begin() + offsets[p + 1], x) - keys.begin();
	}

  public:
	using value_type = T;
	using sum_type = Sum;
	PointSetWaveletMatrix() = default;
	explicit PointSetWaveletMatrix(const std::vector<T> &a, const std::vector<std::pair<int, T>> &candidates = {}) { build(a, candidates); }
	void build(const std::vector<T> &a, const std::vector<std::pair<int, T>> &candidates = {}) {
		assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
		if (candidates.empty()) {
			keys.clear();
			keys.reserve(a.size());
			for (const T &x : a) keys.push_back(x);
			offsets.resize(a.size() + 1);
			current.resize(a.size());
			std::iota(offsets.begin(), offsets.end(), 0U);
			std::iota(current.begin(), current.end(), 0U);
			wm.build(keys, std::vector<int>(a.size(), 1));
			return;
		}
		std::vector<std::pair<int, T>> points = candidates;
		points.reserve(a.size() + candidates.size());
		for (int i = 0; i < static_cast<int>(a.size()); ++i) points.emplace_back(i, a[i]);
		if constexpr (supports_sum && !std::is_same_v<T, bool>) {
			if (points.size() < 4096) std::sort(points.begin(), points.end());
			else {
				radix_sort_detail::sort_by_key<11>(points, [](const auto &point) { return point.second; });
				stable_radix_sort<11>(points, [](const auto &point) { return unsigned(point.first); });
			}
		} else std::sort(points.begin(), points.end());
		if constexpr (std::is_integral_v<T>) points.erase(std::unique(points.begin(), points.end()), points.end());
		else points.erase(std::unique(points.begin(), points.end(), [](const auto &a, const auto &b) {
			return a.first == b.first && wavelet_detail::equivalent(a.second, b.second);
		}), points.end());
		assert(points.size() <= std::size_t(std::numeric_limits<int>::max()));
		offsets.assign(a.size() + 1, 0);
		current.assign(a.size(), -1);
		std::vector<int> weights(points.size());
		keys.clear();
		keys.reserve(points.size());
		for (const auto &[p, x] : points) {
			assert(0 <= p && p < static_cast<int>(a.size()));
			++offsets[p + 1];
			if constexpr (supports_sum) {
				if (x == a[p]) weights[current[p] = static_cast<int>(keys.size())] = 1;
			}
			keys.push_back(x);
		}
		for (int i = 0; i < static_cast<int>(a.size()); ++i) offsets[i + 1] += offsets[i];
		if constexpr (!supports_sum)
			for (int i = 0; i < size(); ++i) weights[current[i] = find(i, a[i])] = 1;
		wm.build(keys, weights);
	}
	int size() const { return static_cast<int>(current.size()); }
	bool empty() const { return current.empty(); }
	T access(int p) const { assert(0 <= p && p < size()); return keys[current[p]]; }
	T operator[](int p) const { return access(p); }
	bool contains(int p, const T &x) const {
		int q = find(p, x);
		return q < offsets[p + 1] && wavelet_detail::equivalent(keys[q], x);
	}
	bool set(int p, const T &x) {
		int q = find(p, x);
		if (q == offsets[p + 1] || !wavelet_detail::equivalent(keys[q], x)) return false;
		wm.move_weight(current[p], q, 1);
		current[p] = q;
		return true;
	}
	int count(int l, int r, const T &x) const { check(l, r); return wm.count(offsets[l], offsets[r], x); }
	int rank(const T &x, int r) const { return count(0, r, x); }
	int range_freq(int l, int r, const T &upper) const { check(l, r); return wm.range_freq(offsets[l], offsets[r], upper); }
	int range_freq(int l, int r, const T &lower, const T &upper) const { check(l, r); return wm.range_freq(offsets[l], offsets[r], lower, upper); }
	Sum range_sum(int l, int r) const requires supports_sum { check(l, r); return wm.range_sum(offsets[l], offsets[r]); }
	Sum range_sum(int l, int r, const T &upper) const requires supports_sum { check(l, r); return wm.range_sum(offsets[l], offsets[r], upper); }
	Sum range_sum(int l, int r, const T &lower, const T &upper) const requires supports_sum { check(l, r); return wm.range_sum(offsets[l], offsets[r], lower, upper); }
	T kth_smallest(int l, int r, int k) const { check(l, r); return wm.kth_smallest(offsets[l], offsets[r], k); }
	T kth_largest(int l, int r, int k) const { check(l, r); return wm.kth_largest(offsets[l], offsets[r], k); }
	std::optional<T> prev_value(int l, int r, const T &upper) const { check(l, r); return wm.prev_value(offsets[l], offsets[r], upper); }
	std::optional<T> next_value(int l, int r, const T &lower) const { check(l, r); return wm.next_value(offsets[l], offsets[r], lower); }
	Sum sum_smallest(int l, int r, int k) const requires supports_sum { check(l, r); return wm.sum_smallest(offsets[l], offsets[r], k); }
	Sum sum_largest(int l, int r, int k) const requires supports_sum { check(l, r); return wm.sum_largest(offsets[l], offsets[r], k); }
	int min_count_smallest(int l, int r, Sum target) const requires supports_sum { check(l, r); return wm.min_count_smallest(offsets[l], offsets[r], target); }
	int min_count_largest(int l, int r, Sum target) const requires supports_sum { check(l, r); return wm.min_count_largest(offsets[l], offsets[r], target); }
	int max_count_smallest(int l, int r, Sum budget) const requires supports_sum { check(l, r); return wm.max_count_smallest(offsets[l], offsets[r], budget); }
	int max_count_largest(int l, int r, Sum budget) const requires supports_sum { check(l, r); return wm.max_count_largest(offsets[l], offsets[r], budget); }
};

#endif
