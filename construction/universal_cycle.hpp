#ifndef UNIVERSAL_CYCLE_HPP
#define UNIVERSAL_CYCLE_HPP

#include "../graph/eulerian_trail.hpp"
#include <algorithm>
#include <climits>
#include <cstddef>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> universal_cycle(int n, int k, std::size_t max_steps = 0) {
	if (k <= 0 || k >= n) return std::nullopt;
	using Size = std::size_t;
	std::vector<int> a;
	Size length = 1;
	for (int i = 1; i <= std::min(k, n - k); ++i) {
		const auto next = __uint128_t(length) * (n - i + 1) / i;
		if (next > a.max_size()) throw std::length_error("universal_cycle");
		length = Size(next);
	}
	if (length % n) return std::nullopt;
	if (k == 1 || k == n - 1) {
		a.resize(n);
		std::iota(a.begin(), a.end(), 0);
		return a;
	}
	if (k == 2 || (k == 3 && n >= 8)) {
		if (length > INT_MAX / 2) throw std::length_error("universal_cycle");
		const int half = (n - 1) / 2;
		DirectedEulerianTrail graph(k == 2 ? n : half * n);
		graph.reserve(length);
		if (k == 2) {
			for (int i = 0; i < n; ++i)
				for (int x = 1; x <= half; ++x) graph.add_edge(i, (i + x) % n);
		} else {
			auto connect = [&](int x, int y) {
				for (int i = 0; i < n; ++i)
					graph.add_edge((x - 1) * n + i, (y - 1) * n + (i + x) % n);
			};
			for (int x = 1; x <= half; ++x) {
				connect(x, x);
				for (int y = x + 1; y < n - x - y; ++y) {
					const int z = n - x - y;
					const int b = (x == 2 && z == half && n % 2) ? z : y;
					connect(x, b);
					connect(b, x);
				}
			}
		}
		auto tour = graph.solve();
		if (!tour) return std::nullopt;
		tour->vertices.pop_back();
		for (int &x : tour->vertices) x %= n;
		return std::move(tour->vertices);
	}
	const Size quota = length / n;
	Size total = 0;
	for (int mode = std::gcd(n, k) == 1; mode >= 0; --mode) {
		const Size target = mode ? quota : length;
		a.clear();
		std::set<std::vector<int>> used;
		std::vector<int> count(n), window;
		std::vector<Size> freq(n);
		int distinct = 0;
		auto key = [&](int x) {
			window.assign(a.end() - (k - 1), a.end());
			window.push_back(x);
			std::sort(window.begin(), window.end());
			if (mode) {
				auto best = window;
				std::vector<int> shifted(k);
				for (int i = 0; i < k; ++i) {
					for (int j = 0; j < k; ++j) {
						int diff = window[(Size(i) + j) % k] - window[i];
						shifted[j] = diff < 0 ? diff + n : diff;
					}
					if (shifted < best) best = shifted;
				}
				window.swap(best);
			}
		};
		Size steps = 0;
		int candidate = 0;
		while (true) {
			const Size pos = a.size();
			if (pos == target + k - 1) {
				if (mode) {
					const int shift = a[target];
					a.resize(length);
					for (Size i = target; i < length; ++i) a[i] = int((a[i - target] + 1LL * shift) % n);
				} else a.resize(length);
				return a;
			}
			if (mode && ++steps > 200000) break;
			if (max_steps && ++total > max_steps) throw std::runtime_error("universal_cycle search limit");
			int limit = mode && pos ? n - 1 : std::min(n - 1, distinct);
			if (pos >= target && (!mode || pos > target)) {
				limit = int((a[pos - target] + (mode ? 1LL * a[target] : 0)) % n);
				candidate = std::max(candidate, limit);
			}
			for (; candidate <= limit; ++candidate) {
				if (mode && pos == target && std::gcd(n, candidate) != 1) continue;
				if (count[candidate] || (!mode && pos < length && freq[candidate] == quota)) continue;
				if (pos >= Size(k - 1)) {
					key(candidate);
					if (!used.insert(window).second) continue;
				}
				break;
			}
			if (candidate <= limit) {
				if (!freq[candidate]++) ++distinct;
				a.push_back(candidate);
				++count[candidate];
				if (a.size() >= Size(k)) --count[a[a.size() - k]];
				candidate = 0;
			} else {
				if (!pos) break;
				const int x = a.back();
				if (pos >= Size(k)) ++count[a[pos - k]];
				--count[x];
				a.pop_back();
				if (!--freq[x]) --distinct;
				if (pos >= Size(k)) {
					key(x);
					used.erase(window);
				}
				candidate = x + 1;
			}
		}
	}
	return std::nullopt;
}

#endif
