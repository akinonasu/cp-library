#ifndef DENSE_ASSIGNMENT_HPP
#define DENSE_ASSIGNMENT_HPP

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <vector>

namespace dense_assignment_detail {
template<class Wide, class T>
bool monge_assignment(int n, const std::vector<const T *> &a, bool maximize,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	int order = 3;
	for (int i = 1; i < n && order; ++i)
		for (int j = 1; j < n; ++j) {
			Wide x = Wide(a[i - 1][j - 1]) + Wide(a[i][j]);
			Wide y = Wide(a[i - 1][j]) + Wide(a[i][j - 1]);
			if (x > y) order &= 2;
			if (x < y) order &= 1;
			if (!order) break;
		}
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

template<bool Maximize, bool MatchTies = false, class Cost, class T, class Value>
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
		if constexpr (MatchTies) if (a[j][j] == minimum[j]) i = j;
		if (!count[i]++) {
			row_to_col[i] = j, col_to_row[j] = i;
			++matched_count;
		}
	}
	if (matched_count == n) return n;
	if constexpr (MatchTies) {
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
	for (int i = 0; i < n; ++i) if (count[i] == 1) {
		Cost delta = std::numeric_limits<Cost>::max();
		int matched = row_to_col[i];
		for (int j = 0; j < matched; ++j) delta = std::min(delta, Cost(value(i, j) - price[j]));
		for (int j = matched + 1; j < n; ++j) delta = std::min(delta, Cost(value(i, j) - price[j]));
		price[matched] -= delta;
	}
	return matched_count;
}

template<bool Prune = false, class Cost, class Value>
void augment(int n, int m, const Value &value, std::vector<Cost> &price,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	std::vector<Cost> dist(m);
	std::vector<int> columns(m), pred(m);
	std::iota(columns.begin(), columns.end(), 0);
	std::vector<int> free_columns;
	if constexpr (Prune)
		for (int j = 0; j < m; ++j) if (col_to_row[j] == -1) free_columns.push_back(j);
	for (int root = 0; root < n; ++root) if (row_to_col[root] == -1) {
		for (int j = 0; j < m; ++j) dist[j] = value(root, j) - price[j], pred[j] = root;
		int scanned = 0, queued = 0, level_begin = 0, target = -1;
		Cost level = 0;
		int best_free = -1;
		Cost upper{};
		if constexpr (Prune) {
			best_free = free_columns.front();
			upper = dist[best_free];
			for (int j : free_columns) if (dist[j] < upper) {
				best_free = j;
				upper = dist[j];
			}
		}
		while (target == -1) {
			if (scanned == queued) {
				level_begin = scanned;
				if constexpr (Prune) level = upper;
				else level = dist[columns[scanned]];
				for (int k = scanned; k < m; ++k) {
					int j = columns[k];
					if constexpr (Prune) if (dist[j] >= upper) continue;
					if (dist[j] > level) continue;
					if (dist[j] < level) level = dist[j], queued = scanned;
					std::swap(columns[k], columns[queued++]);
				}
				if constexpr (Prune) {
					if (scanned == queued) target = best_free;
				} else {
					for (int k = scanned; k < queued; ++k) if (col_to_row[columns[k]] == -1) {
						target = columns[k];
						break;
					}
				}
				if (target != -1) break;
			}
			int j0 = columns[scanned++], i = col_to_row[j0];
			Cost offset = value(i, j0) - price[j0] - level;
			for (int k = queued; k < m; ++k) {
				int j = columns[k];
				Cost candidate = value(i, j) - price[j] - offset;
				if constexpr (Prune) if (candidate >= upper) continue;
				if (candidate >= dist[j]) continue;
				dist[j] = candidate;
				pred[j] = i;
				if (candidate == level) {
					if (col_to_row[j] == -1) { target = j; break; }
					std::swap(columns[k], columns[queued++]);
				} else if constexpr (Prune) {
					if (col_to_row[j] == -1) best_free = j, upper = candidate;
				}
			}
		}
		if constexpr (Prune) {
			auto free = std::find(free_columns.begin(), free_columns.end(), target);
			*free = free_columns.back();
			free_columns.pop_back();
		}
		for (int k = 0; k < level_begin; ++k) {
			int j = columns[k];
			price[j] += dist[j] - level;
		}
		while (target != -1) {
			int i = pred[target], next = row_to_col[i];
			row_to_col[i] = target;
			col_to_row[target] = i;
			target = next;
		}
	}
}
}

#endif
