#ifndef WEIGHTED_MATCHING_ASSIGNMENT_HPP
#define WEIGHTED_MATCHING_ASSIGNMENT_HPP

#include <algorithm>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

namespace weighted_matching_detail {

inline constexpr int assignment_size = 512;
inline constexpr int assignment_weight = std::numeric_limits<int>::max() / (4 * assignment_size);

#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3")]]
#if defined(__AVX512F__)
[[gnu::target("prefer-vector-width=512")]]
#endif
#endif
inline std::vector<int> assignment(int n, const int *matrix, std::vector<int> &mate, bool dense) {
	constexpr int scale = assignment_size, inf = std::numeric_limits<int>::max();
	std::vector<int> row(n), col(n);
	auto best = [&](int i, const int *price) {
		const int *w = matrix + i * n;
		int ans = 0;
		for (int j = 0; j < n; ++j) ans = std::max(ans, w[j] - price[j]);
		return ans;
	};
	if (dense) {
		int sum = 0;
		for (int i = 0; i < n; ++i) {
			const int *w = matrix + i * n;
			col[i] = std::accumulate(w, w + n, 0) / n;
			sum += col[i];
		}
		const int avg = sum / n;
		auto [low, high] = std::minmax_element(col.begin(), col.end());
		const bool spread = *high - *low > avg / 5;
		for (int &v : col) v = std::clamp(avg / 2 + (spread ? 3 * (v - avg) / 2 : 0), 0, assignment_weight);
	}
	for (int pass = 0; pass < 10; ++pass) {
		row.swap(col);
		for (int i = 0; i < n; ++i) col[i] = (row[i] + best(i, row.data())) / 2;
	}
	for (int i = 0; i < n; ++i) row[i] = best(i, col.data());

	std::vector<int> match(n, -1), rev(n, -1), unmatched(n);
	std::iota(unmatched.begin(), unmatched.end(), 0);
	for (int step = 0; step < 4 * n && !unmatched.empty(); ++step) {
		const int i = unmatched.back();
		unmatched.pop_back();
		const int *w = matrix + n * i;
		int top = 0;
		for (int v = 0; v < n; ++v) top = std::max(top, (w[v] - col[v]) * scale + v);
		row[i] = top / scale;
		if (top < scale) continue;
		const int j = top % scale;
		const int old = std::exchange(col[j], w[j]);
		const int second = best(i, col.data());
		col[j] = w[j] - second;
		if (rev[j] >= 0) {
			if (col[j] == old) continue;
			match[rev[j]] = -1;
			unmatched.push_back(rev[j]);
		}
		row[i] = second;
		match[i] = j;
		rev[j] = i;
	}

	std::vector<int> order(n), dist(n), from(n), packed(n);
	std::vector<std::pair<int, int>> visited;
	for (int pass = 0; pass < 2; ++pass) {
		int low = 0, high = n;
		for (int j = 0; j < n; ++j) {
			const int rank = rev[j] < 0 ? low++ : --high;
			order[rank] = j;
			packed[j] = col[j] * scale + rank;
		}
		for (int root = 0; root < n; ++root) if (match[root] < 0 && row[root]) {
			visited.clear();
			std::fill(dist.begin(), dist.end(), inf);
			int end = root, limit = row[root], i = root, d = 0, j = -1;
			for (;;) {
				const int price = d + row[i];
				if (price < limit) limit = price, end = i;
				unsigned least = inf;
				const int *w = matrix + i * n;
				int *__restrict distance = dist.data(), *__restrict source = from.data();
				const int *__restrict cost = packed.data();
				for (int v = 0; v < n; ++v) {
					const int cand = (price - w[v]) * scale + cost[v];
					source[v] = cand < distance[v] ? i : source[v];
					distance[v] = std::min(cand, distance[v]);
					least = std::min(least, unsigned(distance[v]));
				}
				d = int(least) / scale;
				if (d >= limit) { d = limit; break; }
				const int index = int(least) % scale, v = order[index];
				if (index < low) {
					j = v;
					const int last = order[--low];
					packed[v] += low - index;
					packed[last] -= low - index;
					std::swap(order[index], order[low]);
					break;
				}
				visited.emplace_back(v, d);
				dist[v] = -1;
				i = rev[v];
			}
			row[root] -= d;
			for (auto [v, t] : visited) {
				row[rev[v]] -= d - t;
				col[v] += d - t;
				packed[v] += (d - t) * scale;
			}
			if (j < 0) {
				if (end == root) continue;
				j = std::exchange(match[end], -1);
			}
			do {
				i = rev[j] = from[j];
				j = std::exchange(match[i], j);
			} while (i != root);
		}
		row.swap(col);
		match.swap(rev);
	}

	unmatched.clear();
	for (int i = 0; i < n; ++i) {
		if (rev[i] < 0) unmatched.push_back(i);
		row[i] += col[i];
	}
	for (int &v : match) if (v < 0) v = unmatched.back(), unmatched.pop_back();
	for (int start = 0; start < n; ++start) if (match[start] >= 0) {
		int last = start;
		for (int u = match[start]; u != start; u = match[u])
			if (row[u] < row[last]) last = u;
		int u = match[last];
		match[last] = -1;
		while (u != last) {
			const int v = std::exchange(match[u], -1);
			if (matrix[u * n + v]) mate[u] = v, mate[v] = u;
			if (v == last) break;
			u = std::exchange(match[v], -1);
		}
	}
	return row;
}

}

#endif
