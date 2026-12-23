#ifndef STATIC_THRESHOLD_SEARCH_HPP
#define STATIC_THRESHOLD_SEARCH_HPP

#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <concepts>
#include <cstdint>
#include <functional>
#include <limits>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

template <class T = std::int64_t, bool Smaller = false, bool Reverse = false, class Compare = std::less<T>>
requires (!std::is_same_v<T, bool> && std::strict_weak_order<const Compare &, const T &, const T &>)
class StaticThresholdSearch {
	static constexpr bool integral_order = std::is_integral_v<T> && sizeof(T) <= 8 &&
		(std::is_same_v<Compare, std::less<T>> || std::is_same_v<Compare, std::less<void>>);
	using Argument = std::conditional_t<integral_order, T, const T &>;
	std::vector<T> values_, minimum_, maximum_;
	std::vector<int> records_;
	unsigned base_ = 1;
	[[no_unique_address]] Compare compare_{};
	enum class Mode { ge, gt, le, lt };
	template <Mode M> bool accepts(Argument a, Argument x) const {
		if constexpr (integral_order) {
			if constexpr (M == Mode::ge) return a >= x;
			if constexpr (M == Mode::gt) return a > x;
			if constexpr (M == Mode::le) return a <= x;
			if constexpr (M == Mode::lt) return a < x;
		} else {
			if constexpr (M == Mode::ge) return !compare_(a, x);
			if constexpr (M == Mode::gt) return compare_(x, a);
			if constexpr (M == Mode::le) return !compare_(x, a);
			if constexpr (M == Mode::lt) return compare_(a, x);
		}
	}
	template <Mode M> const std::vector<T> &extrema() const {
		if constexpr (M == Mode::ge || M == Mode::gt) return maximum_;
		else return minimum_;
	}
	template <Mode M, bool Forward> int search(int endpoint, Argument x) const {
		assert(0 <= endpoint && endpoint <= size());
		if constexpr (Forward) { if (endpoint == size()) return size(); }
		else if (!endpoint) return size();
		int p = Forward ? endpoint : endpoint - 1;
		if (accepts<M>(values_[p], x)) return p;
		const auto &tree = extrema<M>();
		if (!accepts<M>(tree[1], x)) return size();
		unsigned block = unsigned(p) / 64;
		if constexpr (Forward) {
			int end = int(std::min<std::size_t>(values_.size(), std::size_t(block + 1) * 64));
			for (++p; p < end; ++p) if (accepts<M>(values_[p], x)) return p;
			unsigned k = base_ + block + 1;
			if (k == base_ * 2) return size();
			do {
				while (!(k & 1)) k >>= 1;
				if (accepts<M>(tree[k], x)) {
					while (k < base_) { k *= 2; if (!accepts<M>(tree[k], x)) ++k; }
					std::size_t begin = std::size_t(k - base_) * 64;
					end = int(std::min(values_.size(), begin + 64));
					for (std::size_t i = begin; i < std::size_t(end); ++i) if (accepts<M>(values_[i], x)) return int(i);
					return size();
				}
				++k;
			} while ((k & -k) != k);
		} else {
			int begin = int(block * 64);
			for (--p; p >= begin; --p) if (accepts<M>(values_[p], x)) return p;
			unsigned k = base_ + block;
			if (k == base_) return size();
			do {
				--k;
				while (k > 1 && (k & 1)) k >>= 1;
				if (accepts<M>(tree[k], x)) {
					while (k < base_) { k = k * 2 + 1; if (!accepts<M>(tree[k], x)) --k; }
					int last = int(std::min(values_.size(), std::size_t(k - base_ + 1) * 64));
					begin = int((k - base_) * 64);
					for (int i = last; i-- > begin;) if (accepts<M>(values_[i], x)) return i;
					return size();
				}
			} while ((k & -k) != k);
		}
		return size();
	}
	void check_range([[maybe_unused]] int l, [[maybe_unused]] int r) const { assert(0 <= l && l <= r && r <= size()); }
	void swap_data(StaticThresholdSearch &other) noexcept {
		values_.swap(other.values_); minimum_.swap(other.minimum_); maximum_.swap(other.maximum_); records_.swap(other.records_); std::swap(base_, other.base_);
	}
  public:
	StaticThresholdSearch() = default;
	template <class C> requires std::same_as<std::remove_cvref_t<C>, Compare>
	explicit StaticThresholdSearch(C &&compare) : compare_(std::forward<C>(compare)) {}
	explicit StaticThresholdSearch(std::vector<T> values, Compare compare = Compare{}) : compare_(std::move(compare)) { build(std::move(values)); }
	StaticThresholdSearch(const StaticThresholdSearch &) = default;
	StaticThresholdSearch &operator=(const StaticThresholdSearch &other) {
		if (this != &other) { StaticThresholdSearch copy(other); swap(copy); } return *this;
	}
	StaticThresholdSearch(StaticThresholdSearch &&other) noexcept(std::is_nothrow_copy_constructible_v<Compare>) : compare_(std::as_const(other.compare_)) { swap_data(other); }
	StaticThresholdSearch &operator=(StaticThresholdSearch &&other) noexcept(std::is_nothrow_copy_constructible_v<Compare> && std::is_nothrow_swappable_v<Compare>) {
		if (this != &other) { StaticThresholdSearch moved(std::move(other)); swap(moved); } return *this;
	}
	void swap(StaticThresholdSearch &other) noexcept(std::is_nothrow_swappable_v<Compare>) {
		using std::swap;
		swap(compare_, other.compare_);
		swap_data(other);
	}
	friend void swap(StaticThresholdSearch &a, StaticThresholdSearch &b) noexcept(noexcept(a.swap(b))) { a.swap(b); }
	void build(std::vector<T> values) { build(std::move(values), compare_); }
	void build(std::vector<T> values, Compare compare) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max()));
		StaticThresholdSearch next(std::move(compare));
		next.values_ = std::move(values);
		int n = next.size();
		next.records_.assign(n, n);
		std::vector<int> stack;
		stack.reserve(n);
		for (int step = 0; step < n; ++step) {
			int i = Reverse ? step : n - 1 - step;
			while (!stack.empty() && !next.template accepts<Smaller ? Mode::lt : Mode::gt>(next.values_[stack.back()], next.values_[i])) stack.pop_back();
			if (!stack.empty()) next.records_[i] = stack.back();
			stack.push_back(i);
		}
		unsigned blocks = unsigned((next.values_.size() + 63) / 64);
		next.base_ = std::bit_ceil(std::max(1U, blocks));
		if constexpr (integral_order) {
			next.minimum_.assign(std::size_t(next.base_) * 2, std::numeric_limits<T>::max());
			next.maximum_.assign(std::size_t(next.base_) * 2, std::numeric_limits<T>::lowest());
		} else if (n) {
			next.minimum_.assign(std::size_t(next.base_) * 2, next.values_[0]);
			next.maximum_.assign(std::size_t(next.base_) * 2, next.values_[0]);
		}
		for (unsigned block = 0; block < blocks; ++block) {
			std::size_t begin = std::size_t(block) * 64, end = std::min(begin + 64, next.values_.size());
			T low = next.values_[begin], high = low;
			for (std::size_t i = begin + 1; i < end; ++i) {
				if constexpr (integral_order) {
					low = std::min(low, next.values_[i]);
					high = std::max(high, next.values_[i]);
				} else {
					if (next.compare_(next.values_[i], low)) low = next.values_[i];
					if (next.compare_(high, next.values_[i])) high = next.values_[i];
				}
			}
			next.minimum_[next.base_ + block] = low;
			next.maximum_[next.base_ + block] = high;
		}
		for (unsigned v = next.base_ - 1; v; --v) {
			if constexpr (integral_order) {
				next.minimum_[v] = std::min(next.minimum_[v * 2], next.minimum_[v * 2 + 1]);
				next.maximum_[v] = std::max(next.maximum_[v * 2], next.maximum_[v * 2 + 1]);
			} else {
				next.minimum_[v] = next.compare_(next.minimum_[v * 2 + 1], next.minimum_[v * 2]) ? next.minimum_[v * 2 + 1] : next.minimum_[v * 2];
				next.maximum_[v] = next.compare_(next.maximum_[v * 2], next.maximum_[v * 2 + 1]) ? next.maximum_[v * 2 + 1] : next.maximum_[v * 2];
			}
		}
		swap(next);
	}
	void clear() { StaticThresholdSearch next(compare_); swap(next); }
	int size() const { return int(values_.size()); }
	bool empty() const { return values_.empty(); }
	std::span<const T> values() const { return values_; }
	const T &operator[](int i) const { assert(0 <= i && i < size()); return values_[i]; }
	int next(int l, T x) const requires (!Reverse) { return search<Smaller ? Mode::le : Mode::ge, true>(l, x); }
	int next_strict(int l, T x) const requires (!Reverse) { return search<Smaller ? Mode::lt : Mode::gt, true>(l, x); }
	int first(int l, int r, T x) const requires (!Reverse) { check_range(l, r); if (l == r) return size(); int p = next(l, x); return p < r ? p : size(); }
	int first_strict(int l, int r, T x) const requires (!Reverse) { check_range(l, r); if (l == r) return size(); int p = next_strict(l, x); return p < r ? p : size(); }
	int next_ge(int l, T x) const requires (!Smaller && !Reverse) { return next(l, x); }
	int next_gt(int l, T x) const requires (!Smaller && !Reverse) { return next_strict(l, x); }
	int next_le(int l, T x) const requires (Smaller && !Reverse) { return next(l, x); }
	int next_lt(int l, T x) const requires (Smaller && !Reverse) { return next_strict(l, x); }
	int prev(int r, T x) const requires Reverse { return search<Smaller ? Mode::le : Mode::ge, false>(r, x); }
	int prev_strict(int r, T x) const requires Reverse { return search<Smaller ? Mode::lt : Mode::gt, false>(r, x); }
	int last(int l, int r, T x) const requires Reverse { check_range(l, r); if (l == r) return size(); int p = prev(r, x); return p != size() && p >= l ? p : size(); }
	int last_strict(int l, int r, T x) const requires Reverse { check_range(l, r); if (l == r) return size(); int p = prev_strict(r, x); return p != size() && p >= l ? p : size(); }
	int prev_ge(int r, T x) const requires (!Smaller && Reverse) { return prev(r, x); }
	int prev_gt(int r, T x) const requires (!Smaller && Reverse) { return prev_strict(r, x); }
	int prev_le(int r, T x) const requires (Smaller && Reverse) { return prev(r, x); }
	int prev_lt(int r, T x) const requires (Smaller && Reverse) { return prev_strict(r, x); }
	int next_record(int i) const {
		assert(0 <= i && i < size());
		return records_[i];
	}
};

#endif
