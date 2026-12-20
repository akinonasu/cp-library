#include "data_structure/weighted_wavelet_matrix.hpp"
#include <cstdio>
#include <cstdlib>
#include <random>

void require(bool value) { if (!value) std::abort(); }

template <class T>
void check(const std::vector<T> &a, std::mt19937_64 &random) {
	using Sum = __int128_t;
	using WM = WeightedWaveletMatrix<T, std::int64_t, Sum>;
	std::vector<std::int64_t> w(a.size());
	for (auto &x : w) x = random() % 4;
	WM wm(a, w);
	for (int repeat = 0; repeat < 150; ++repeat) {
		if (!a.empty()) {
			int p = random() % a.size();
			w[p] = random() % 5;
			wm.set_weight(p, w[p]);
			require(wm[p] == a[p] && wm.weight(p) == w[p]);
			wm.add_weight(p, 2);
			wm.add_weight(p, -2);
			int to = random() % a.size();
			std::int64_t amount = random() % (w[p] + 1);
			wm.move_weight(p, to, amount);
			w[p] -= amount, w[to] += amount;
			require(wm.weight(p) == w[p] && wm.weight(to) == w[to]);
		}
		int l = random() % (a.size() + 1), r = random() % (a.size() + 1);
		if (l > r) std::swap(l, r);
		std::vector<T> sorted;
		for (int i = l; i < r; ++i) for (int j = 0; j < w[i]; ++j) sorted.push_back(a[i]);
		std::sort(sorted.begin(), sorted.end());
		require(wm.count(l, r) == std::int64_t(sorted.size()));
		Sum total = 0;
		for (auto x : sorted) total += Sum(x);
		require(wm.range_sum(l, r) == total);
		T x = repeat % 3 ? T(random() % 50) : std::numeric_limits<T>::max();
		T y = repeat % 4 ? T(random() % 50) : std::numeric_limits<T>::min();
		if (y < x) std::swap(x, y);
		std::int64_t count = 0, exact = 0;
		Sum sum = 0, sum_below = 0;
		for (auto value : sorted) {
			exact += value == x;
			if (value < y) sum_below += Sum(value);
			if (x <= value && value < y) ++count, sum += Sum(value);
		}
		require(wm.count(l, r, x) == exact);
		std::int64_t prefix_count = 0;
		for (int i = 0; i < r; ++i) if (a[i] == x) prefix_count += w[i];
		require(std::as_const(wm).rank(x, r) == prefix_count);
		for (T bound : {x, y}) {
			auto it = std::lower_bound(sorted.begin(), sorted.end(), bound);
			auto prev = std::as_const(wm).prev_value(l, r, bound);
			auto next = std::as_const(wm).next_value(l, r, bound);
			require(bool(prev) == (it != sorted.begin()));
			require(bool(next) == (it != sorted.end()));
			if (prev) require(*prev == *(it - 1));
			if (next) require(*next == *it);
		}
		require(wm.range_freq(l, r, x, y) == count);
		require(wm.range_freq(l, r, y) == std::lower_bound(sorted.begin(), sorted.end(), y) - sorted.begin());
		require(wm.range_sum(l, r, x, y) == sum && wm.range_sum(l, r, y) == sum_below);
		int k = random() % (sorted.size() + 1);
		Sum small = 0, large = 0;
		for (int i = 0; i < k; ++i) small += Sum(sorted[i]), large += Sum(sorted[sorted.size() - 1 - i]);
		require(wm.sum_smallest(l, r, k) == small && wm.sum_largest(l, r, k) == large);
		if (k < int(sorted.size())) {
			require(wm.kth_smallest(l, r, k) == sorted[k]);
			require(wm.kth_largest(l, r, k) == sorted[sorted.size() - 1 - k]);
		}
		if (a.empty() || *std::min_element(a.begin(), a.end()) >= 0) {
			std::array<Sum, 9> targets{-1, 0, 1, small, large, total, total + 1, total + 13, Sum(1) << 100};
			for (Sum target : targets) {
				std::array<int, 2> lower{-1, -1}, upper{-1, -1};
				std::array<Sum, 2> prefix{};
				for (int j = 0; j <= int(sorted.size()); ++j) {
					for (int direction = 0; direction < 2; ++direction) {
						if (prefix[direction] >= target && lower[direction] == -1) lower[direction] = j;
						if (prefix[direction] <= target) upper[direction] = j;
					}
					if (j < int(sorted.size())) prefix[0] += Sum(sorted[j]), prefix[1] += Sum(sorted[sorted.size() - 1 - j]);
				}
				require(wm.min_count_smallest(l, r, target) == lower[0]);
				require(wm.min_count_largest(l, r, target) == lower[1]);
				require(wm.max_count_smallest(l, r, target) == upper[0]);
				require(wm.max_count_largest(l, r, target) == upper[1]);
			}
		}
		if (repeat == 50) wm = WM(wm);
		if (repeat == 100) wm.build(a, w);
	}
}

template <class Count>
void check_count_width() {
	using Sum = __int128_t;
	using WM = WeightedWaveletMatrix<std::int64_t, Count, Sum>;
	const Count limit = std::numeric_limits<Count>::max();
	const std::array<std::int64_t, 9> bounds{INT64_MIN, INT64_MIN + 1, -11, -1, 0, 1, 11, INT64_MAX - 1, INT64_MAX};
	for (int n : {0, 1, 7, 8, 9, 15, 16, 17, 63, 64, 65, 255, 256, 257}) {
		std::vector<std::int64_t> a(n);
		std::vector<Count> weights(n);
		for (int i = 0; i < n; ++i) a[i] = i % 7 ? (i * 37) % n - n / 2 : -5;
		if (n) {
			a.front() = INT64_MIN; a.back() = INT64_MAX;
			weights.front() = limit / 2;
			weights.back() += limit - weights.front();
		}
		WM wm(a, weights, false);
		auto verify = [&](const WM &tree, bool with_sum) {
			std::vector<std::pair<int, int>> ranges{{0, n}, {0, n / 2}, {n / 3, n}, {n / 2, n / 2}, {0, 0}};
			if (n) ranges.emplace_back(n - 1, n);
			if (n <= 8) for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) ranges.emplace_back(l, r);
			for (auto [l, r] : ranges) {
				Sum total = 0, total_sum = 0;
				for (int i = l; i < r; ++i) total += weights[i], total_sum += Sum(a[i]) * weights[i];
				require(tree.count(l, r) == total);
				if (with_sum) require(tree.range_sum(l, r) == total_sum);
				for (auto bound : bounds) {
					Count prefix = 0;
					std::optional<std::int64_t> prev, next;
					for (int i = 0; i < r; ++i) if (a[i] == bound) prefix += weights[i];
					for (int i = l; i < r; ++i) if (weights[i]) {
						if (a[i] < bound && (!prev || *prev < a[i])) prev = a[i];
						if (a[i] >= bound && (!next || a[i] < *next)) next = a[i];
					}
					require(tree.rank(bound, r) == prefix);
					require(tree.prev_value(l, r, bound) == prev && tree.next_value(l, r, bound) == next);
				}
				for (auto low : bounds) for (auto high : bounds) {
					Sum count = 0, sum = 0;
					for (int i = l; i < r; ++i) if (low <= a[i] && a[i] < high) count += weights[i], sum += Sum(a[i]) * weights[i];
					require(tree.range_freq(l, r, low, high) == count);
					if (with_sum) require(tree.range_sum(l, r, low, high) == sum);
				}
			}
		};
		verify(wm, false);
		if (n) {
			Count amount = weights.front() / 2;
			wm.move_weight(0, n - 1, amount);
			weights.front() -= amount; weights.back() += amount;
		}
		verify(wm, false);
		wm.prepare_sum(); verify(wm, true);
		if (n) {
			Count removed = weights.back() / 2;
			wm.set_weight(n - 1, weights.back() - removed); weights.back() -= removed;
			wm.add_weight(0, removed / 2); weights.front() += removed / 2;
		}
		verify(wm, true);
		auto copy = wm; verify(copy, true);
		copy.build(a, weights, false); copy.prepare_sum(); verify(copy, true);
	}
}

int main() {
	{
		constexpr std::int64_t weight = std::int64_t(1) << 32;
		WeightedWaveletMatrix<int> wm({INT32_MIN, INT32_MAX}, {weight, 0});
		require(wm.range_sum(1, 2) == 0);
		wm.set_weight(0, 0);
		require(wm.range_sum(0, 2) == 0);
		wm.add_weight(0, weight);
		wm.move_weight(0, 1, weight);
		require(wm.range_sum(0, 2) == INT32_MAX * weight);
		wm.move_weight(1, 0, weight);
		require(wm.range_sum(0, 2) == INT64_MIN);
	}
	std::mt19937_64 random(498937);
	check(std::vector<int>{}, random);
	for (int n : {1, 2, 3, 7, 8, 15, 16, 31, 32, 33, 63, 64, 65, 127, 128, 129, 1025}) {
		std::vector<int> a(n);
		for (auto &x : a) x = random() % 41;
		check(a, random);
		std::sort(a.begin(), a.end());
		check(a, random);
		std::reverse(a.begin(), a.end());
		check(a, random);
		std::fill(a.begin(), a.end(), 0);
		check(a, random);
		std::fill(a.begin(), a.end(), 7);
		check(a, random);
	}
	check(std::vector<std::int64_t>{INT64_MIN, -1, 0, 1, INT64_MAX, INT64_MIN, INT64_MAX}, random);
	check(std::vector<std::uint64_t>{0, 1, UINT64_MAX, UINT64_MAX - 1, std::uint64_t(1) << 63, 0}, random);
	{
		std::vector<std::int64_t> a(2053), w(a.size());
		for (int i = 0; i < int(a.size()); ++i) a[i] = (std::int64_t(i) - 1026) * 1000000000000LL, w[i] = i % 5;
		std::shuffle(a.begin(), a.end(), random);
		WeightedWaveletMatrix<std::int64_t, std::int64_t, __int128_t> wm(a, w, false);
		for (int repeat = 0; repeat < 1000; ++repeat) {
			int p = random() % a.size();
			wm.add_weight(p, 1);
			++w[p];
			int l = random() % a.size(), r = random() % a.size();
			if (l > r) std::swap(l, r);
			++r;
			std::int64_t x = a[random() % a.size()], y = x + std::int64_t(1 + random() % 4) * 1000000000000LL;
			std::int64_t count = 0, exact = 0;
			__int128_t sum = 0;
			for (int i = l; i < r; ++i) {
				if (a[i] == x) exact += w[i];
				if (x <= a[i] && a[i] < y) count += w[i], sum += __int128_t(a[i]) * w[i];
			}
			require(wm.count(l, r, x) == exact && wm.range_freq(l, r, x, y) == count);
			if (repeat == 500) wm.prepare_sum();
			if (repeat >= 500) require(wm.range_sum(l, r, x, y) == sum);
		}
	}
	WeightedWaveletMatrix<int, std::int64_t, __int128_t> counts_only({7, -3, 12, 7}, {4, 2, 0, 1}, false);
	counts_only.add_weight(2, 3);
	counts_only.move_weight(0, 1, 2);
	require(counts_only.count(0, 4) == 10 && counts_only.range_freq(0, 4, 0) == 4);
	require(counts_only.kth_smallest(0, 4, 4) == 7);
	auto copied_counts = counts_only;
	counts_only.prepare_sum();
	require(counts_only.range_sum(0, 4) == 45);
	counts_only.add_weight(1, -1);
	require(counts_only.range_sum(0, 4) == 48);
	copied_counts.prepare_sum();
	require(copied_counts.range_sum(0, 4) == 45);
	copied_counts.build({1, 2, 3}, {1, 2, 3}, false);
	copied_counts.set_weight(1, 4);
	copied_counts.prepare_sum();
	require(copied_counts.range_sum(0, 3) == 18);
	copied_counts.build({}, {}, false);
	copied_counts.prepare_sum();
	require(copied_counts.empty() && copied_counts.count(0, 0) == 0 && copied_counts.range_sum(0, 0) == 0);

	WeightedWaveletMatrix<int, std::int64_t, __int128_t> huge({0, 5, 7}, {1, INT64_MAX / 4, INT64_MAX / 4});
	require(huge.min_count_largest(0, 3, __int128_t(7) * (INT64_MAX / 4)) == INT64_MAX / 4);
	require(huge.max_count_smallest(0, 3, __int128_t(5) * (INT64_MAX / 4)) == INT64_MAX / 4 + 1);
	WeightedWaveletMatrix<int> empty;
	require(empty.empty() && empty.count(0, 0) == 0 && empty.range_sum(0, 0) == 0);
	check_count_width<std::int8_t>();
	check_count_width<std::int16_t>();
	check_count_width<std::int32_t>();
	check_count_width<std::int64_t>();
	{
		const auto limit = std::numeric_limits<std::int64_t>::max();
		WeightedWaveletMatrix<int> tree({7, 1, 0, 2, 3, 4, 5, 6, 7, 1}, {limit - 3, 1, 0, 0, 0, 1, 0, 0, 1, 0}, false);
		require(tree.count(0, 10, 7) == limit - 2 && tree.rank(7, 8) == limit - 3);
		tree.move_weight(0, 9, limit - 3);
		require(tree.count(0, 10, 7) == 1 && tree.rank(1, 9) == 1 && tree.rank(1, 10) == limit - 2);
		tree.move_weight(9, 2, limit - 3);
		require(tree.count(1, 9, 0) == limit - 3 && tree.rank(1, 10) == 1);
		tree.move_weight(2, 4, limit - 3);
		require(tree.count(1, 9, 0) == 0 && tree.count(0, 10, 3) == limit - 3);
		tree.move_weight(4, 8, limit - 3);
		require(tree.rank(3, 10) == 0 && tree.count(0, 10, 7) == limit - 2);
	}
	{
		using Sum = __int128_t;
		const auto limit = std::numeric_limits<std::int64_t>::max();
		std::vector<int> values{0, 1, 3, 9};
		std::vector<std::int64_t> weights{2, limit - 4, 1, 1};
		for (int direction = 0; direction < 2; ++direction) {
			WeightedWaveletMatrix<int, std::int64_t, Sum> tree(values, weights);
			require(tree.count(0, 4) == limit);
			require(tree.kth_smallest(0, 4, limit - 3) == 1);
			require(tree.kth_smallest(0, 4, limit - 2) == 3);
			require(tree.kth_smallest(0, 4, limit - 1) == 9);
			require(tree.kth_largest(0, 4, limit - 1) == 0);
			require(tree.sum_smallest(0, 4, limit - 1) == Sum(limit) - 1);
			require(tree.sum_largest(0, 4, 2) == 12);
			require(tree.sum_largest(0, 4, limit - 1) == Sum(limit) + 8);
			require(tree.min_count_smallest(0, 4, 1) == 3);
			require(tree.max_count_smallest(0, 4, Sum(limit) - 4) == limit - 2);
			require(tree.min_count_largest(0, 4, 12) == 2);
			require(tree.max_count_largest(0, 4, 12) == 2);
			std::reverse(values.begin(), values.end());
			std::reverse(weights.begin(), weights.end());
		}
	}
	std::puts("Weighted Wavelet Matrix OK");
}
