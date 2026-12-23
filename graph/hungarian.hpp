#ifndef HUNGARIAN_HPP
#define HUNGARIAN_HPP

#include "../components/dense_assignment.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <iterator>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

template <class Cost = long long>
struct Hungarian {
	static_assert(std::numeric_limits<Cost>::is_integer && std::numeric_limits<Cost>::is_signed);
	Cost cost = 0;
	std::vector<int> row_to_col, col_to_row;
	template <class Matrix>
	explicit Hungarian(const Matrix &a, bool maximize = false) {
		int n = int(a.size()), m = n ? int(a[0].size()) : 0;
		using T = std::remove_cvref_t<decltype(a[0][0])>;
		std::vector<const T *> rows(n);
		for (int i = 0; i < n; ++i) {
			assert(int(a[i].size()) == m);
			rows[i] = std::data(a[i]);
		}
		if (maximize) solve<true>(n, m, rows);
		else solve<false>(n, m, rows);
	}
	template <class T>
	Hungarian(int n, int m, const T *a, int stride = -1, bool maximize = false) {
		assert(0 <= n && n <= m);
		if (stride == -1) stride = m;
		assert(stride >= m);
		std::vector<const T *> rows(n);
		for (int i = 0; i < n; ++i) rows[i] = a + std::size_t(i) * stride;
		if (maximize) solve<true>(n, m, rows);
		else solve<false>(n, m, rows);
	}
private:
	template <bool maximize, class Wide, class T>
	void ordered_assignment(int n, int m, const std::vector<const T *> &a, bool reverse) {
		std::vector<Wide> prefix(m - n + 1), suffix(m - n + 1);
		auto row = [&](int i) { return reverse ? n - 1 - i : i; };
		auto value = [&](int i, int skip) {
			Wide x = Wide(a[row(i)][i + skip]);
			return maximize ? -x : x;
		};
		auto solve = [&](auto &self, int first, int last, int lo, int hi) -> void {
			if (first == last) return;
			if (lo == hi) {
				for (int i = first; i < last; ++i) row_to_col[row(i)] = i + lo;
				return;
			}
			int mid = first + (last - first) / 2;
			std::fill(prefix.begin() + lo, prefix.begin() + hi + 1, 0);
			std::fill(suffix.begin() + lo, suffix.begin() + hi + 1, 0);
			for (int i = first; i < mid; ++i) {
				prefix[lo] += value(i, lo);
				for (int j = lo + 1; j <= hi; ++j)
					prefix[j] = std::min(prefix[j - 1], prefix[j] + value(i, j));
			}
			for (int i = last - 1; i > mid; --i) {
				suffix[hi] += value(i, hi);
				for (int j = hi - 1; j >= lo; --j)
					suffix[j] = std::min(suffix[j + 1], suffix[j] + value(i, j));
			}
			int chosen = lo;
			auto total = [&](int j) { return prefix[j] + value(mid, j) + suffix[j]; };
			Wide best = total(lo);
			for (int j = lo + 1; j <= hi; ++j) {
				Wide cost = total(j);
				if (cost < best) best = cost, chosen = j;
			}
			row_to_col[row(mid)] = mid + chosen;
			self(self, first, mid, lo, chosen);
			self(self, mid + 1, last, chosen, hi);
		};
		solve(solve, 0, n, 0, m - n);
		std::fill(col_to_row.begin(), col_to_row.end(), -1);
		for (int i = 0; i < n; ++i) col_to_row[row_to_col[i]] = i;
	}
	template <bool maximize, class T>
	void solve(int n, int m, const std::vector<const T *> &a) {
		assert(n <= m);
		row_to_col.assign(n, -1);
		col_to_row.assign(m, -1);
		if (!n) return;
		auto value = [&](int i, int j) -> Cost {
			if constexpr (maximize) return -Cost(a[i][j]);
			else return Cost(a[i][j]);
		};
		auto finish = [&] {
			for (int i = 0; i < n; ++i) cost += Cost(a[i][row_to_col[i]]);
		};
		using Wide = std::conditional_t<(sizeof(T) < 8), long long, __int128_t>;
		if (n == m) {
			if (dense_assignment_detail::monge_assignment<Wide>(n, a, maximize, row_to_col, col_to_row)) {
				finish();
				return;
			}
		}
		std::vector<Cost> price(m);
		if (n == m) {
			if (dense_assignment_detail::reduce_square<maximize>(n, a, value, price, row_to_col, col_to_row)) return finish();
		} else {
			for (int i = 0; i < n; ++i) {
				int best_col = 0;
				Cost best = value(i, 0);
				for (int j = 1; j < m; ++j) {
					Cost x = value(i, j);
					if (x < best || (x == best && col_to_row[best_col] != -1 && col_to_row[j] == -1)) best = x, best_col = j;
				}
				if (col_to_row[best_col] == -1) row_to_col[i] = best_col, col_to_row[best_col] = i;
			}
			if (std::find(row_to_col.begin(), row_to_col.end(), -1) == row_to_col.end()) return finish();
			if constexpr (sizeof(T) <= 8) {
				int order = dense_assignment_detail::monge_order<Wide>(n, m, a);
				if (order) {
					ordered_assignment<maximize, Wide>(n, m, a, maximize ? bool(order & 1) : !(order & 1));
					return finish();
				}
			}
		}
		dense_assignment_detail::augment<maximize>(n, m, a, price, row_to_col, col_to_row);
		finish();
	}
};

#endif
