#ifndef CP_RANGE_MODE_QUERY_HPP
#define CP_RANGE_MODE_QUERY_HPP

#include "../components/radix_sort.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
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
	std::vector<int> positions_, ends_, table_, ids_;
	std::vector<Occurrence> occurrences_;
	std::vector<std::uint16_t> short_table_;
	int width_ = 1, stride_ = 0, shift_ = 0;
	bool compact_ = true, binary_ = false;

	bool build_binary(const std::vector<T> &values, Compare &compare) {
		int n = size();
		auto same = [&](int i, int j) {
			return !compare(values[i], values[j]) && !compare(values[j], values[i]);
		};
		int second = 1;
		while (second < n && same(0, second)) ++second;
		for (int i = second; i < n; ++i)
			if (!same(0, i) && !same(second, i)) return false;
		if (n == 2 && second == 1) return true;
		binary_ = true;
		stride_ = 1;
		positions_.resize(n);
		table_.resize(std::size_t(n) + 1);
		for (int i = n - 1; i >= 0; --i) {
			table_[i] = table_[i + 1] + same(0, i);
			positions_[i] = i + 1 < n && same(i, i + 1) ? positions_[i + 1] : i + 1;
		}
		return true;
	}

	const int *row(int i) const { return table_.data() + std::size_t(i) * stride_; }

	template<class U>
	int heavy_mode(const int *a, const int *b) const {
		U winner = 0;
		for (int i = 0; i < int(ends_.size()); ++i)
			winner = std::max(winner, (U(a[i] - b[i]) << shift_) | U(i));
		return int(winner & ((U(1) << shift_) - 1));
	}

	static constexpr int dense_limit = 512;
	template<class Count>
	std::pair<int, int> dense_query(int l, int r, const Count *data) const {
		int first = l / width_ + (l % width_ != 0), last = r / width_;
		int counts[dense_limit];
		int best = 0, at = l;
		if (first < last) {
			const Count *a = data + std::size_t(first) * stride_, *b = data + std::size_t(last) * stride_;
			std::uint32_t winner = 0;
			for (int i = 0; i < stride_; ++i) {
				counts[i] = a[i] - b[i];
				winner = std::max(winner, (std::uint32_t(counts[i]) << shift_) | unsigned(i));
			}
			int i = int(winner & ((1U << shift_) - 1));
			best = int(winner >> shift_);
			at = positions_[ends_[i] - a[i]];
		} else std::fill_n(counts, stride_, 0);
		auto visit = [&](int i) {
			int f = ++counts[ids_[i]];
			if (f > best) best = f, at = i;
		};
		int left = first < last ? first * width_ : r;
		for (int i = l; i < left; ++i) visit(i);
		if (first < last)
			for (int i = last * width_; i < r; ++i) visit(i);
		return {at, best};
	}

	std::pair<int, int> query_blocks(int l, int r) const {
		if (!ids_.empty()) {
			if (short_table_.empty()) return dense_query(l, r, table_.data());
			return dense_query(l, r, short_table_.data());
		}
		if (width_ == 1 && ends_.empty()) {
			const int *a = row(l);
			int k = 1;
			while (k < stride_ && a[k] < r) ++k;
			return {a[k - 1], k};
		}
		int first = l / width_ + (l % width_ != 0), last = r / width_;
		int best = 1, at = l, groups = int(ends_.size());
		int right = r;
		if (first <= last) {
			const int *a = row(first), *b = row(last);
			if (!groups && a[stride_ - 1] < r) return {a[stride_ - 1], stride_};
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
		if (!n || build_binary(values, compare)) return;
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
		if (highest == 1) return;
		int kinds = groups;
		int limit = 0;
		while (groups > 2 * limit) groups -= histogram[++limit];
		if (kinds <= dense_limit && kinds <= 4 * limit) {
			limit = 0;
			groups = kinds;
		} else {
			int cap = std::min(highest, 2 * limit);
			while (limit < cap) groups -= histogram[++limit];
		}
		int light = limit;
		while (light && !histogram[light]) --light;
		if (light == 1) light = 0;
		std::vector<int> id(groups ? n : 0, -1);
		for (int i = 0; groups && i < n;) {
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
		width_ = stride_ <= 16 ? 1 : (stride_ + 7) / 8;
		bool dense = groups == kinds && groups <= dense_limit && width_ > 1 && compact_;
		if (dense) width_ = int(std::bit_floor(unsigned(width_)));
		int blocks = n / width_;
		auto entries = (std::size_t(blocks) + 1) * stride_;
		if (dense && highest <= UINT16_MAX) short_table_.resize(entries);
		else table_.resize(entries);
		std::vector<int> state(stride_, n);
		std::fill_n(state.begin(), groups, 0);
		int end = n;
		for (int b = blocks; b >= 0; --b) {
			while (end > b * width_) {
				int i = --end;
				if (groups && id[i] >= 0) ++state[id[i]];
				else if (light) {
					auto e = occurrences_[i];
					for (int j = 0; j <= e.after; ++j)
						state[groups + j] = std::min(state[groups + j], positions_[e.slot + j]);
				}
			}
			auto start = std::size_t(b) * stride_;
			if (!short_table_.empty()) std::copy(state.begin(), state.end(), short_table_.data() + start);
			else std::copy(state.begin(), state.end(), table_.data() + start);
		}
		if (dense) ids_ = std::move(id);
		if (dense || width_ == 1) std::vector<Occurrence>().swap(occurrences_);
	}

	std::pair<int, int> query_index(int l, int r) const {
		assert(0 <= l && l < r && r <= size());
		if (!stride_ || r - l == 1) return {l, 1};
		if (binary_) {
			int a = table_[l] - table_[r], b = r - l - a;
			bool first = table_[l] != table_[l + 1];
			return {first == (a >= b) ? l : positions_[l], std::max(a, b)};
		}
		return query_blocks(l, r);
	}
	std::pair<T, int> query(int l, int r) const {
		auto [i, count] = query_index(l, r);
		return {values_[i], count};
	}
};

#endif
