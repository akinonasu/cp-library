#ifndef CP_RANGE_MODE_QUERY_HPP
#define CP_RANGE_MODE_QUERY_HPP

#include "../components/radix_sort.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

template<class T, class Compare = std::less<>>
class RangeModeQuery {
	struct Occurrence {
		int slot, before, after;
	};
	std::vector<T> values_;
	std::vector<int> positions_, ends_, table_;
	std::vector<Occurrence> occurrences_;
	int width_ = 1, stride_ = 0, shift_ = 0;
	bool compact_ = true;

	const int *row(int i) const { return table_.data() + std::size_t(i) * stride_; }

	template<class U>
	int heavy_mode(const int *a, const int *b) const {
		U winner = 0;
		for (int i = 0; i < int(ends_.size()); ++i)
			winner = std::max(winner, (U(a[i] - b[i]) << shift_) | U(i));
		return int(winner & ((U(1) << shift_) - 1));
	}

  public:
	RangeModeQuery() = default;
	explicit RangeModeQuery(const std::vector<T> &values, Compare compare = {}) {
		build(values, std::move(compare));
	}
	int size() const { return int(values_.size()); }
	bool empty() const { return values_.empty(); }
	void clear() { *this = RangeModeQuery(); }

	void build(const std::vector<T> &values, Compare compare = {}) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max()));
		clear();
		values_ = values;
		int n = size();
		if (!n) return;
		positions_.resize(n);
		std::iota(positions_.begin(), positions_.end(), 0);
		if constexpr (std::is_integral_v<T> && sizeof(T) <= 8 && std::is_same_v<Compare, std::less<>>) {
			stable_radix_sort<11>(positions_, [&](int i) {
				return static_cast<std::make_unsigned_t<decltype(+values[i])>>(values[i]);
			});
		} else {
			std::sort(positions_.begin(), positions_.end(), [&](int i, int j) {
				if (compare(values[i], values[j])) return true;
				if (compare(values[j], values[i])) return false;
				return i < j;
			});
		}
		std::vector<int> histogram(std::size_t(n) + 1);
		occurrences_.resize(n);
		int groups = 0, highest = 0;
		for (int l = 0, r; l < n; l = r) {
			r = l + 1;
			while (r < n && !compare(values[positions_[l]], values[positions_[r]]) &&
				!compare(values[positions_[r]], values[positions_[l]])) ++r;
			++histogram[r - l];
			highest = std::max(highest, r - l);
			++groups;
			for (int i = l; i < r; ++i) occurrences_[positions_[i]] = {i, i - l, r - i - 1};
		}
		int limit = 0;
		while (groups > 2 * limit) groups -= histogram[++limit];
		int light = limit;
		while (light && !histogram[light]) --light;
		if (light == 1) light = 0;
		std::vector<int> id(n, -1);
		for (int i = 0; i < n;) {
			int freq = occurrences_[positions_[i]].after + 1;
			if (freq > limit) {
				for (int j = i; j < i + freq; ++j) id[positions_[j]] = int(ends_.size());
				ends_.push_back(i + freq);
			}
			i += freq;
		}
		if (groups) {
			shift_ = std::bit_width(unsigned(groups - 1));
			compact_ = unsigned(highest) <= (UINT32_MAX >> shift_);
		}
		stride_ = groups + light;
		if (!stride_) return;
		width_ = (stride_ + 7) / 8;
		int blocks = n / width_;
		table_.resize((std::size_t(blocks) + 1) * stride_);
		std::vector<int> state(stride_, n);
		std::fill_n(state.begin(), groups, 0);
		int end = n;
		for (int b = blocks; b >= 0; --b) {
			while (end > b * width_) {
				int i = --end;
				if (id[i] >= 0) ++state[id[i]];
				else if (light) {
					auto e = occurrences_[i];
					for (int j = 0; j <= e.after; ++j)
						state[groups + j] = std::min(state[groups + j], positions_[e.slot + j]);
				}
			}
			std::copy(state.begin(), state.end(), table_.data() + std::size_t(b) * stride_);
		}
	}

	std::pair<int, int> query_index(int l, int r) const {
		assert(0 <= l && l < r && r <= size());
		if (!stride_ || r - l == 1) return {l, 1};
		int first = l / width_ + (l % width_ != 0), last = r / width_;
		int best = 1, at = l, groups = int(ends_.size());
		int right = r;
		if (first <= last) {
			const int *a = row(first), *b = row(last);
			if (groups && first < last) {
				int i = compact_ ? heavy_mode<std::uint32_t>(a, b) : heavy_mode<std::uint64_t>(a, b);
				if (a[i] - b[i] > best) {
					best = a[i] - b[i];
					at = positions_[ends_[i] - a[i]];
				}
				right = last * width_;
			}
			int lo = best, hi = stride_ - groups;
			while (lo < hi) {
				int mid = (lo + hi) / 2;
				if (a[groups + mid] < r) lo = mid + 1;
				else hi = mid;
			}
			if (lo > best) best = lo, at = a[groups + lo - 1];
		}
		int left = first < last ? first * width_ : r;
		for (int i = l; i < left; ++i) {
			auto e = occurrences_[i];
			while (e.after >= best && positions_[e.slot + best] < r) ++best, at = i;
		}
		for (int i = r; i > right;) {
			auto e = occurrences_[--i];
			while (e.before >= best && positions_[e.slot - best] >= l) ++best, at = i;
		}
		return {at, best};
	}
	std::pair<T, int> query(int l, int r) const {
		auto [i, count] = query_index(l, r);
		return {values_[i], count};
	}
};

#endif
