#ifndef JONKER_VOLGENANT_HPP
#define JONKER_VOLGENANT_HPP

#include "../components/dense_assignment.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <type_traits>
#include <vector>

template<class Cost = __int128_t>
struct JonkerVolgenant {
	static_assert(std::numeric_limits<Cost>::is_integer && std::numeric_limits<Cost>::is_signed && sizeof(Cost) <= 16);
	Cost cost = 0;
	std::vector<int> row_to_col, col_to_row;

	template<class Matrix>
	explicit JonkerVolgenant(const Matrix &a) {
		assert(std::size_t(a.size()) <= std::size_t(std::numeric_limits<int>::max()));
		int n = int(a.size());
		using T = std::remove_cvref_t<decltype(a[0][0])>;
		std::vector<const T *> rows(n);
		for (int i = 0; i < n; ++i) {
			assert(std::size_t(a[i].size()) == std::size_t(n));
			rows[i] = std::data(a[i]);
		}
		solve(n, rows);
	}
	template<class T>
	JonkerVolgenant(int n, const T *a, int stride = -1) {
		assert(n >= 0);
		if (stride == -1) stride = n;
		assert(stride >= n);
		std::vector<const T *> rows(n);
		for (int i = 0; i < n; ++i) rows[i] = a + std::size_t(i) * stride;
		solve(n, rows);
	}

  private:
	template<class Work, class Value>
	int augmenting_row_reduction(int n, int remaining, const Value &value, std::vector<Work> &price) {
		for (int pass = 0; pass < 2 && remaining; ++pass)
			for (int row = 0; row < n; ++row) if (row_to_col[row] == -1) {
				int first = 0;
				Work best = value(row, 0) - price[0], next = std::numeric_limits<Work>::max();
				for (int j = 1; j < n; ++j) {
					Work reduced = value(row, j) - price[j];
					if (reduced < best) {
						next = best;
						first = j, best = reduced;
					} else {
						next = std::min(next, reduced);
						if (reduced == best && col_to_row[first] != -1 && col_to_row[j] == -1) first = j;
					}
				}
				if (best < next) price[first] -= next - best;
				int displaced = col_to_row[first];
				if (displaced != -1) row_to_col[displaced] = -1;
				else --remaining;
				row_to_col[row] = first;
				col_to_row[first] = row;
			}
		return remaining;
	}
	template<class Work, class T>
	void assign(int n, const std::vector<const T *> &a) {
		auto value = [&](int i, int j) { return Work(a[i][j]); };
		std::vector<Work> price(n);
		int matched = dense_assignment_detail::column_reduction<false, true>(n, a, value, price, row_to_col, col_to_row);
		if (augmenting_row_reduction(n, n - matched, value, price))
			dense_assignment_detail::augment<true>(n, n, value, price, row_to_col, col_to_row);
	}
	template<class T>
	void solve(int n, const std::vector<const T *> &a) {
		static_assert(std::is_integral_v<T> && sizeof(T) <= 8 && !std::is_same_v<T, bool>);
		row_to_col.assign(n, -1);
		col_to_row.assign(n, -1);
		if (!n) return;
		using Work = std::conditional_t<(sizeof(T) <= 4), std::int64_t, __int128_t>;
		if (!dense_assignment_detail::monge_assignment<Work>(n, a, false, row_to_col, col_to_row)) {
			if constexpr (sizeof(T) <= 4) assign<std::int64_t>(n, a);
			else {
				constexpr auto weight_limit = std::numeric_limits<std::int64_t>::max() / 5;
				bool narrow = std::all_of(a.begin(), a.end(), [&](const T *row) {
					return std::all_of(row, row + n, [](T w) { return std::uint64_t(w) <= weight_limit; });
				});
				if (narrow) assign<std::int64_t>(n, a);
				else assign<__int128_t>(n, a);
			}
		}
		__int128_t total = 0;
		for (int i = 0; i < n; ++i) total += __int128_t(a[i][row_to_col[i]]);
		assert(total >= std::numeric_limits<Cost>::lowest() && total <= std::numeric_limits<Cost>::max());
		cost = Cost(total);
	}
};

#endif
