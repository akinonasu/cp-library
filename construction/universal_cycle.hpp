#ifndef UNIVERSAL_CYCLE_HPP
#define UNIVERSAL_CYCLE_HPP

#include "../graph/eulerian_trail.hpp"
#include "../string/minimum_cyclic_rotation.hpp"
#include <algorithm>
#include <bit>
#include <climits>
#include <cstddef>
#include <cstdint>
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
		std::set<std::uint64_t> masks;
		std::vector<std::uint64_t> seen;
		if (n <= 24) {
			Size words = ((Size(1) << n) + 63) / 64;
			if (words <= length && (!max_steps || words <= max_steps)) seen.resize(words);
		}
		std::uint64_t mask = 0;
		std::vector<int> window;
		std::vector<char> present(n);
		auto toggle = [&](int x) {
			present[x] ^= 1;
			if (n <= 64) mask ^= std::uint64_t(1) << x;
		};
		std::vector<Size> freq(n);
		int distinct = 0;
		auto mark = [&](int x, bool insert) {
			if (n <= 64) {
				auto bits = mask | (std::uint64_t(1) << x);
				auto canonical = bits;
				if (mode) for (auto rest = bits & ~std::uint64_t(1); rest; rest &= rest - 1) {
					int shift = std::countr_zero(rest);
					auto low = bits & ((std::uint64_t(1) << shift) - 1);
					canonical = std::min(canonical, (bits >> shift) | (low << (n - shift)));
				}
				if (!seen.empty()) {
					auto &word = seen[canonical >> 6];
					auto bit = std::uint64_t(1) << (canonical & 63);
					if (insert && (word & bit)) return false;
					word ^= bit;
					return true;
				}
				return insert ? masks.insert(canonical).second : masks.erase(canonical) != 0;
			}
			window.assign(a.end() - (k - 1), a.end());
			window.push_back(x);
			std::sort(window.begin(), window.end());
			if (mode) {
				int wrap = n - window.back() + window.front();
				for (int i = k - 1; i > 0; --i) window[i] -= window[i - 1];
				window[0] = wrap;
				std::rotate(window.begin(), window.begin() + minimum_cyclic_rotation(window), window.end());
			}
			return insert ? used.insert(window).second : used.erase(window) != 0;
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
				if (present[candidate] || (!mode && pos < length && freq[candidate] == quota)) continue;
				if (pos >= Size(k - 1) && !mark(candidate, true)) continue;
				break;
			}
			if (candidate <= limit) {
				if (!freq[candidate]++) ++distinct;
				a.push_back(candidate);
				toggle(candidate);
				if (a.size() >= Size(k)) toggle(a[a.size() - k]);
				candidate = 0;
			} else {
				if (!pos) break;
				const int x = a.back();
				if (pos >= Size(k)) toggle(a[pos - k]);
				toggle(x);
				a.pop_back();
				if (!--freq[x]) --distinct;
				if (pos >= Size(k)) mark(x, false);
				candidate = x + 1;
			}
		}
	}
	return std::nullopt;
}

#endif
