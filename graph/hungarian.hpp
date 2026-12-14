#ifndef HUNGARIAN_HPP
#define HUNGARIAN_HPP

#include "../components/dense_assignment.hpp"
#include <cassert>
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
		if (n == m) {
			using Wide = std::conditional_t<(sizeof(T) < 8), long long, __int128_t>;
			if (dense_assignment_detail::monge_assignment<Wide>(n, a, maximize, row_to_col, col_to_row)) {
				finish();
				return;
			}
		}
		std::vector<Cost> price(m);
		if (n == m) {
			dense_assignment_detail::column_reduction<maximize>(n, a, value, price, row_to_col, col_to_row);
			for (int pass = 0; pass < 2; ++pass)
				for (int i = 0; i < n; ++i) if (row_to_col[i] == -1) {
					int best_col = 0;
					Cost best = value(i, 0) - price[0], second = std::numeric_limits<Cost>::max();
					for (int j = 1; j < m; ++j) {
						Cost x = value(i, j) - price[j];
						if (x >= second) continue;
						second = x;
						if (x < best) second = best, best = x, best_col = j;
					}
					if (best < second) price[best_col] -= second - best;
					else if (col_to_row[best_col] != -1)
						for (int j = 0; j < m; ++j)
							if (col_to_row[j] == -1 && value(i, j) - price[j] == best) { best_col = j; break; }
					int old = col_to_row[best_col];
					if (old != -1) row_to_col[old] = -1;
					row_to_col[i] = best_col;
					col_to_row[best_col] = i;
				}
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
		}
		dense_assignment_detail::augment(n, m, value, price, row_to_col, col_to_row);
		finish();
	}
};

#endif
