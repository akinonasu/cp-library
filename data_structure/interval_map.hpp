#ifndef INTERVAL_MAP_HPP
#define INTERVAL_MAP_HPP

#include "../components/interval_tree.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

template<class T = std::int64_t, class V = std::int64_t, class Size = std::conditional_t<
	std::is_integral_v<T> && sizeof(T) <= 8, std::uint64_t,
	std::conditional_t<std::is_same_v<T, __int128_t>, __uint128_t, T>>, class Equal = std::equal_to<V>>
class IntervalMap {
	static_assert(std::numeric_limits<T>::is_integer && !std::is_same_v<T, bool>);
	static_assert(std::numeric_limits<Size>::is_integer && !std::is_same_v<Size, bool>);

public:
	using coordinate_type = T;
	using mapped_type = V;
	using size_type = Size;
	using value_equal = Equal;
	struct interval_type { T left, right; V value; };
	struct segment_type { T right; V value; };
private:
	using Tree = interval_detail::Tree<T, segment_type, Size, true>;
public:
	using const_iterator = typename Tree::const_iterator;
	using const_reverse_iterator = typename Tree::const_reverse_iterator;

private:
	Tree ranges;
	[[no_unique_address]] Equal equal;
	const_iterator end_of_overlap(const_iterator first, const T &r) const {
		if (first == end() || r <= first->first) return first;
		auto next = std::next(first);
		return next != end() && next->first < r ? ranges.lower_bound(r) : next;
	}

public:
	explicit IntervalMap(Equal compare = Equal{}) : equal(std::move(compare)) {}
	IntervalMap(T l, T r, const V &value, Equal compare = Equal{}) : IntervalMap(std::move(compare)) { assign(l, r, value); }
	explicit IntervalMap(std::vector<interval_type> intervals, Equal compare = Equal{}) : IntervalMap(std::move(compare)) { assign(std::move(intervals)); }
	IntervalMap(std::initializer_list<interval_type> intervals, Equal compare = Equal{}) : IntervalMap(std::vector<interval_type>(intervals), std::move(compare)) {}
	IntervalMap(const IntervalMap &) = default;
	IntervalMap(IntervalMap &&other) noexcept(std::is_nothrow_copy_constructible_v<Equal> && std::is_nothrow_constructible_v<Size, int> && std::is_nothrow_swappable_v<Size> && std::is_nothrow_swappable_v<Equal>)
		: equal(other.equal) { swap(other); }
	IntervalMap &operator=(IntervalMap other) noexcept(std::is_nothrow_swappable_v<Size> && std::is_nothrow_swappable_v<Equal>) { swap(other); return *this; }

	void assign(T l, T r, const V &value) {
		assert(l <= r);
		if (l == r) return;
		auto first = lower_bound(l);
		if (first != end() && first->first <= l && r <= first->second.right && equal(first->second.value, value)) return;
		auto last = end_of_overlap(first, r);
		typename Tree::Replacement entries;
		const V *stored = std::addressof(value);
		T left = l, right = r;
		if (first != end() && first->first < l) {
			if (equal(first->second.value, value)) { left = first->first; stored = std::addressof(first->second.value); }
			else entries[0].emplace(first->first, segment_type{l, first->second.value});
		} else if (first != begin()) {
			auto previous = std::prev(first);
			if (previous->second.right == l && equal(previous->second.value, value)) {
				first = previous;
				left = first->first;
				stored = std::addressof(first->second.value);
			}
		}
		if (first != last && r < std::prev(last)->second.right) {
			const auto &tail = std::prev(last)->second;
			if (equal(*stored, tail.value)) right = tail.right;
			else entries[2].emplace(r, tail);
		} else if (last != end() && last->first == r && equal(*stored, last->second.value)) {
			right = last->second.right;
			++last;
		}
		entries[1].emplace(std::move(left), segment_type{std::move(right), *stored});
		ranges.replace(first, last, std::move(entries));
	}
	void assign(std::vector<interval_type> intervals) {
		IntervalMap next(equal);
		for (const auto &[l, r, value] : intervals) next.assign(l, r, value);
		swap(next);
	}
	void set(T x, const V &value) {
		if constexpr (std::numeric_limits<T>::is_bounded) assert(x < (std::numeric_limits<T>::max)());
		assign(x, static_cast<T>(x + 1), value);
	}
	size_type erase(T l, T r) {
		assert(l <= r);
		if (l == r) return 0;
		auto first = lower_bound(l), last = end_of_overlap(first, r);
		if (first == last) return 0;
		Size before = size();
		typename Tree::Replacement entries;
		if (first->first < l) entries[0].emplace(first->first, segment_type{l, first->second.value});
		const auto &tail = std::prev(last)->second;
		if (r < tail.right) entries[2].emplace(r, tail);
		ranges.replace(first, last, std::move(entries));
		return before - size();
	}
	size_type erase(T x) {
		if constexpr (std::numeric_limits<T>::is_bounded) if (x == (std::numeric_limits<T>::max)()) return 0;
		return erase(x, static_cast<T>(x + 1));
	}
	const_iterator find(T x) const {
		auto it = ranges.upper_bound(x);
		if (it == ranges.begin()) return ranges.end();
		--it;
		return x < it->second.right ? it : ranges.end();
	}
	const_iterator lower_bound(T x) const {
		auto it = ranges.upper_bound(x);
		if (it != ranges.begin() && x < std::prev(it)->second.right) --it;
		return it;
	}
	std::optional<V> get(T x) const {
		auto it = find(x);
		return it == end() ? std::nullopt : std::optional<V>(it->second.value);
	}
	const V &at(T x) const { auto it = find(x); assert(it != end()); return it->second.value; }
	bool contains(T x) const { return find(x) != end(); }
	bool contains(T l, T r) const {
		assert(l <= r);
		return ranges.covers(l, r);
	}
	bool contains(T l, T r, const V &value) const {
		assert(l <= r);
		if (l == r) return true;
		auto it = find(l);
		return it != end() && r <= it->second.right && equal(it->second.value, value);
	}
	bool intersects(T l, T r) const {
		assert(l <= r);
		if (l == r) return false;
		auto it = lower_bound(l);
		return it != end() && it->first < r;
	}
	template<class F> void for_each(T l, T r, F &&visit) const {
		assert(l <= r);
		if (l == r) return;
		for (auto it = lower_bound(l); it != end() && it->first < r; ++it)
			std::invoke(visit, (std::max)(l, it->first), (std::min)(r, it->second.right), it->second.value);
	}
	size_type count(T l, T r) const {
		assert(l <= r);
		return ranges.covered_count(l, r);
	}
	size_type size() const { return ranges.covered_size(); }
	std::size_t interval_count() const { return ranges.size(); }
	bool empty() const { return ranges.empty(); }
	const_iterator begin() const { return ranges.begin(); }
	const_iterator end() const { return ranges.end(); }
	const_iterator cbegin() const { return begin(); }
	const_iterator cend() const { return end(); }
	const_reverse_iterator rbegin() const { return ranges.rbegin(); }
	const_reverse_iterator rend() const { return ranges.rend(); }
	const_reverse_iterator crbegin() const { return rbegin(); }
	const_reverse_iterator crend() const { return rend(); }
	void clear() { ranges.clear(); }
	void swap(IntervalMap &other) noexcept(std::is_nothrow_swappable_v<Size> && std::is_nothrow_swappable_v<Equal>) {
		ranges.swap(other.ranges);
		using std::swap;
		swap(equal, other.equal);
	}
	friend void swap(IntervalMap &a, IntervalMap &b) noexcept(noexcept(a.swap(b))) { a.swap(b); }
};

#endif
