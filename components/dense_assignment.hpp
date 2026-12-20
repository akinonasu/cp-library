#ifndef DENSE_ASSIGNMENT_HPP
#define DENSE_ASSIGNMENT_HPP

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

namespace dense_assignment_detail {
template<class Wide, class T>
#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3")]]
#endif
int monge_order(int n, int m, const std::vector<const T *> &a) {
	auto sum = [](T x, T y) {
		if constexpr (sizeof(T) <= 8) return Wide(x) + Wide(y);
		else if constexpr (!std::numeric_limits<T>::is_bounded) return T(x + y);
		else if constexpr (!std::is_same_v<T, __int128_t> && !std::is_same_v<T, __uint128_t>) {
			if (y > 0 && x > std::numeric_limits<T>::max() - y)
				return std::pair{1, T(x - (std::numeric_limits<T>::max() - y))};
			if (y < 0 && x < std::numeric_limits<T>::lowest() - y)
				return std::pair{-1, T(x - (std::numeric_limits<T>::lowest() - y))};
			return std::pair{0, T(x + y)};
		} else {
			constexpr __uint128_t bias = std::numeric_limits<T>::is_signed ? __uint128_t(1) << 127 : 0;
			__uint128_t u = __uint128_t(x) ^ bias, v = __uint128_t(y) ^ bias;
			return std::pair{u + v < u, u + v};
		}
	};
	int order = 3;
	for (int i = 1; i < n && order; ++i) {
		const T *prev = a[i - 1], *row = a[i];
		int directions = 3;
		for (int j = 1; j < m; ++j) {
			auto x = sum(prev[j - 1], row[j]);
			auto y = sum(prev[j], row[j - 1]);
			directions &= int(x <= y) | (int(x >= y) << 1);
		}
		order &= directions;
	}
	return order;
}

template<class Wide, class T>
bool permuted_monge(int n, const std::vector<const T *> &a, int *rows, int *cols) {
	auto extreme = [&](int r) {
		int end = 0;
		Wide best = 0;
		for (int i = 0; i < n; ++i) {
			Wide lo = Wide(a[r][0]) - Wide(a[i][0]), hi = lo;
			for (int j = 1; j < n; ++j) {
				Wide x = Wide(a[r][j]) - Wide(a[i][j]);
				lo = std::min(lo, x);
				hi = std::max(hi, x);
			}
			if (hi - lo > best) best = hi - lo, end = i;
		}
		return end;
	};
	int first = extreme(0), last = extreme(first);
	std::iota(cols, cols + n, 0);
	auto col_key = [&](int j) { return Wide(a[first][j]) - Wide(a[last][j]); };
	std::sort(cols, cols + n, [&](int j, int k) { return col_key(j) < col_key(k); });
	std::iota(rows, rows + n, 0);
	auto row_key = [&](int i) { return Wide(a[i][cols[0]]) - Wide(a[i][cols[n - 1]]); };
	std::sort(rows, rows + n, [&](int i, int k) { return row_key(i) < row_key(k); });
	for (int i = 1; i < n; ++i) {
		const T *prev = a[rows[i - 1]], *row = a[rows[i]];
		Wide d = Wide(prev[cols[0]]) - Wide(row[cols[0]]);
		for (int j = 1; j < n; ++j) {
			Wide next = Wide(prev[cols[j]]) - Wide(row[cols[j]]);
			if (next < d) return false;
			d = next;
		}
	}
	return true;
}

template<class Wide, class T>
bool monge_assignment(int n, const std::vector<const T *> &a, bool maximize,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	int order = monge_order<Wide>(n, n, a);
	if (order) {
		bool reverse = maximize ? bool(order & 1) : !(order & 1);
		for (int i = 0; i < n; ++i) {
			int j = reverse ? n - 1 - i : i;
			row_to_col[i] = j;
			col_to_row[j] = i;
		}
		return true;
	}
	return false;
}

template<class T>
bool permuted_assignment(int n, const std::vector<const T *> &a, bool maximize,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	using Wide = std::conditional_t<(sizeof(T) < 8), long long, __int128_t>;
	if constexpr (sizeof(T) <= 8) {
		constexpr int sample = 6;
		int p[sample], q[sample];
		if (n < sample || !permuted_monge<Wide>(sample, a, p, q)) return false;
		std::vector<int> rows(n), cols(n);
		if (!permuted_monge<Wide>(n, a, rows.data(), cols.data())) return false;
		for (int i = 0; i < n; ++i) {
			int r = rows[i], c = cols[maximize ? n - 1 - i : i];
			row_to_col[r] = c;
			col_to_row[c] = r;
		}
		return true;
	}
	return false;
}

template<bool Maximize, class Cost, class T, class Value>
int column_reduction(int n, const std::vector<const T *> &a, const Value &value,
	std::vector<Cost> &price, std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	std::vector<T> minimum(a[0], a[0] + n);
	std::vector<int> owner(n), count(n);
	for (int i = 1; i < n; ++i)
		for (int j = 0; j < n; ++j) {
			T x = a[i][j];
			bool better = Maximize ? x > minimum[j] : x < minimum[j];
			minimum[j] = better ? x : minimum[j];
			owner[j] = better ? i : owner[j];
		}
	for (int j = 0; j < n; ++j) price[j] = Maximize ? -Cost(minimum[j]) : Cost(minimum[j]);
	int matched_count = 0;
	for (int j = n - 1; j >= 0; --j) {
		int i = owner[j];
		if (a[j][j] == minimum[j]) i = j;
		if (!count[i]++) {
			row_to_col[i] = j, col_to_row[j] = i;
			++matched_count;
		}
	}
	if (matched_count == n) return n;
	{
		std::vector<int> free_columns;
		free_columns.reserve(n - matched_count);
		for (int j = 0; j < n; ++j) if (col_to_row[j] == -1) free_columns.push_back(j);
		for (int i = 0; i < n && !free_columns.empty(); ++i) if (row_to_col[i] == -1) {
			for (std::size_t k = 0; k < free_columns.size(); ++k) {
				int j = free_columns[k];
				if (a[i][j] != minimum[j]) continue;
				row_to_col[i] = j, col_to_row[j] = i;
				free_columns[k] = free_columns.back();
				free_columns.pop_back();
				++matched_count;
				break;
			}
		}
		if (matched_count == n) return n;
	}
	if (permuted_assignment(n, a, Maximize, row_to_col, col_to_row)) return n;
	for (int i = 0; i < n; ++i) if (count[i] == 1) {
		int matched = row_to_col[i], first = matched == 0;
		Cost delta = value(i, first) - price[first];
		for (int j = first + 1; j < n; ++j)
			if (j != matched) delta = std::min(delta, Cost(value(i, j) - price[j]));
		price[matched] -= delta;
	}
	return matched_count;
}

template<bool Maximize, class Cost, class T, class Value>
bool reduce_square(int n, const std::vector<const T *> &a, const Value &value,
	std::vector<Cost> &price, std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	int matched = column_reduction<Maximize>(n, a, value, price, row_to_col, col_to_row);
	for (int pass = 0; pass < 2 && matched < n; ++pass)
		for (int i = 0; i < n; ++i) if (row_to_col[i] == -1) {
			int first = 0;
			Cost best = value(i, 0) - price[0], second = value(i, 1) - price[1];
			if (second < best) std::swap(best, second), first = 1;
			for (int j = 2; j < n; ++j) {
				Cost x = value(i, j) - price[j];
				if (x >= second) continue;
				second = x;
				if (x < best) second = best, best = x, first = j;
			}
			if (best < second) price[first] -= second - best;
			else if (col_to_row[first] != -1)
				for (int j = 0; j < n; ++j)
					if (col_to_row[j] == -1 && value(i, j) - price[j] == best) { first = j; break; }
			int old = col_to_row[first];
			if (old != -1) row_to_col[old] = -1;
			else ++matched;
			row_to_col[i] = first;
			col_to_row[first] = i;
		}
	return matched == n;
}

template<bool Maximize, class Cost, class T>
#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3"), gnu::always_inline]]
#endif
inline Cost relax(int m, int i, const T *row, const Cost *price, Cost offset,
	Cost *__restrict dist, int *__restrict pred, int free_col) {
	Cost level = dist[free_col];
	for (int j = 0; j < m; ++j) {
		Cost c = Maximize ? -Cost(row[j]) : Cost(row[j]);
		bool settled = pred[j] < 0;
		Cost x = settled ? dist[j] : Cost(c - price[j] - offset);
		pred[j] = x < dist[j] ? i : pred[j];
		dist[j] = std::min(dist[j], x);
		if (!settled) level = std::min(level, dist[j]);
	}
	return level;
}

template<bool Maximize, class Cost, class T>
#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3")]]
#endif
void augment(int n, int m, const std::vector<const T *> &a, std::vector<Cost> &price,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	auto value = [&](int i, int j) -> Cost { return Maximize ? -Cost(a[i][j]) : Cost(a[i][j]); };
	std::vector<Cost> dist(m);
	std::vector<int> pred(m), columns(n), free_columns;
	for (int j = 0; j < m; ++j) if (col_to_row[j] == -1) free_columns.push_back(j);
	for (int root = 0; root < n; ++root) if (row_to_col[root] == -1) {
		Cost level = dist[0] = value(root, 0) - price[0];
		pred[0] = root;
		for (int j = 1; j < m; ++j) {
			dist[j] = value(root, j) - price[j], pred[j] = root;
			level = std::min(level, dist[j]);
		}
		int count = 0, target = -1;
		while (true) {
			for (int &j : free_columns) if (dist[j] == level) {
				target = j;
				j = free_columns.back();
				free_columns.pop_back();
				break;
			}
			if (target != -1) break;
			int at = 0;
			while (dist[at] != level || pred[at] < 0) ++at;
			columns[count++] = at;
			pred[at] = ~pred[at];
			int i = col_to_row[at];
			Cost offset = value(i, at) - price[at] - level;
			level = relax<Maximize>(m, i, a[i], price.data(), offset, dist.data(), pred.data(), free_columns.back());
		}
		for (int k = 0; k < count; ++k) {
			int j = columns[k];
			price[j] += dist[j] - level;
		}
		while (target != -1) {
			int i = pred[target] < 0 ? ~pred[target] : pred[target];
			int next = row_to_col[i];
			row_to_col[i] = target;
			col_to_row[target] = i;
			target = next;
		}
	}
}
}

#endif
