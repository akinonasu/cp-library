#ifndef CP_LIBRARY_INTEGER_KNAPSACK_HPP
#define CP_LIBRARY_INTEGER_KNAPSACK_HPP

#include "integer_programming_model.hpp"
#include <algorithm>
#include <numeric>

namespace integer_programming_detail {

struct KnapsackItem {
	int index;
	std::uint64_t weight, profit, count, take;

	std::uint64_t fit(__uint128_t room) const {
		return room >= __uint128_t(count) * weight ? count : std::uint64_t(room / weight);
	}
};

inline bool knapsack_search(std::vector<KnapsackItem>& items, __uint128_t room,
	std::uint64_t weight, __uint128_t& gap, int budget) {
	int n = int(items.size()), i = n, split = n;
	std::vector<std::uint64_t> path(n);
	__uint128_t best = 0;
	for (int j = 0; j < n; ++j) {
		const auto& t = items[j];
		path[j] = t.take;
		if (split == n && t.take < t.count) split = j;
		room -= __uint128_t(t.take) * t.weight;
		best += __uint128_t(t.take) * t.profit;
	}
	auto value = best;
	if (split < n) {
		int drop = split;
		for (int j = 0; j < split; ++j) {
			if (path[j] && room + items[j].weight >= items[split].weight && items[j].profit < items[drop].profit)
				drop = j;
		}
		if (drop != split) {
			--items[drop].take, ++items[split].take;
			auto gain = items[split].profit - items[drop].profit;
			best += gain;
			gap -= __uint128_t(gain) * weight;
			if (gap < weight) return true;
		}
	}
	while (i) {
		if (--budget < 0) return false;
		const auto& t = items[--i];
		if (!path[i]) continue;
		--path[i];
		room += t.weight;
		value -= t.profit;
		auto remaining = room, bound = value;
		for (int j = i + 1; j < n; ++j) {
			if (--budget < 0) return false;
			const auto& u = items[j];
			auto k = u.fit(remaining);
			remaining -= __uint128_t(k) * u.weight;
			bound += __uint128_t(k) * u.profit;
			if (k < u.count) {
				bound += remaining * u.profit / u.weight;
				break;
			}
		}
		if (bound <= best) {
			room += __uint128_t(path[i]) * t.weight;
			value -= __uint128_t(path[i]) * t.profit;
			continue;
		}
		for (++i; i < n; ++i) {
			const auto& u = items[i];
			path[i] = u.fit(room);
			room -= __uint128_t(path[i]) * u.weight;
			value += __uint128_t(path[i]) * u.profit;
		}
		if (value > best) {
			gap -= (value - best) * weight;
			best = value;
			for (int j = 0; j < n; ++j) items[j].take = path[j];
			if (gap < weight) return true;
			if ((budget -= n) < 0) return false;
		}
	}
	return true;
}

inline bool knapsack_dp(std::vector<KnapsackItem>& items, int capacity, KnapsackItem pivot, __uint128_t gap) {
	struct Step {
		int index, count, lo, hi;
	};
	std::vector<Step> steps;
	int prefix = 0, cells = 0;
	int slack = int(std::min<__uint128_t>(capacity, gap / pivot.profit));
	for (int i = 0; i < int(items.size()); ++i) {
		const auto& t = items[i];
		auto p = __uint128_t(t.profit) * pivot.weight, q = __uint128_t(t.weight) * pivot.profit;
		int margin = capacity;
		if (p != q) {
			auto k = gap / (p > q ? p - q : q - p);
			if (k < unsigned(capacity)) margin = int(std::min<__uint128_t>(capacity, (k + 1) * t.weight));
		}
		int left = int(t.count);
		for (int step = 1; left; step *= 2) {
			int k = std::min(step, left), weight = k * int(t.weight);
			prefix = std::min(capacity, prefix + weight);
			int lo = std::max(weight, (p > q ? prefix : capacity) - margin);
			int hi = std::min(capacity, prefix + slack);
			if (lo > hi) return false;
			cells += hi - lo + 1;
			if (cells > (1 << 27) || steps.size() >= (1 << 18)) return false;
			steps.push_back({i, k, lo, hi});
			left -= k;
		}
	}
	std::vector<Wide> dp(capacity + 1);
	std::vector<bool> used(cells);
	int offset = 0;
	for (auto [i, k, lo, hi] : steps) {
		int weight = k * int(items[i].weight);
		Wide profit = Wide(k) * items[i].profit;
		for (int j = hi; j >= lo; --j) {
			Wide v = dp[j - weight] + profit;
			if (v > dp[j]) dp[j] = v, used[offset + j - lo] = true;
		}
		offset += hi - lo + 1;
	}
	for (auto& t : items) t.take = 0;
	int room = capacity;
	for (int s = int(steps.size()); s--;) {
		auto [i, k, lo, hi] = steps[s];
		offset -= hi - lo + 1;
		if (room < lo || room > hi || !used[offset + room - lo]) continue;
		items[i].take += k;
		room -= k * int(items[i].weight);
	}
	return true;
}

inline bool knapsack(const Model& model, std::optional<Result>& out) {
	if (model.rows.size() != 1) return false;
	using Amount = __uint128_t;
	using Count = std::uint64_t;
	const auto& row = model.rows.front();
	auto x = model.lower;
	for (std::size_t j = 0; j < x.size(); ++j) if (model.cost[j] > 0) x[j] = model.upper[j];
	Wide minimum = 0;
	std::vector<KnapsackItem> items;
	for (auto [j, a] : row.terms) if (a) {
		x[j] = a > 0 ? model.lower[j] : model.upper[j];
		minimum += a * x[j];
		Wide profit = a > 0 ? model.cost[j] : -model.cost[j];
		if (profit > 0 && model.lower[j] < model.upper[j]) {
			Count count = Count(Wide(model.upper[j]) - model.lower[j]);
			items.push_back({j, Count(a > 0 ? a : -a), Count(profit), count, 0});
		}
	}
	if (minimum > row.rhs) {
		out.reset();
		return true;
	}
	Amount capacity = Amount(row.rhs) - Amount(minimum);
	for (auto& t : items) t.count = t.fit(capacity);
	std::erase_if(items, [](const auto& t) { return !t.count; });
	std::sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
		return Amount(a.profit) * b.weight > Amount(b.profit) * a.weight;
	});
	auto add = [&](int j, Count k) { x[j] = Int(x[j] + (model.cost[j] > 0 ? Wide(k) : -Wide(k))); };
	int n = int(items.size()), split = n;
	Amount room = capacity, gap = 0;
	for (int i = 0; i < n; ++i) {
		auto& t = items[i];
		t.take = t.fit(room);
		room -= Amount(t.take) * t.weight;
		if (split < n) gap -= Amount(t.take) * t.profit * items[split].weight;
		else if (t.take < t.count) split = i, gap = room * t.profit;
	}
	if (split < n && gap >= items[split].weight) {
		auto b = items[split];
		for (int i = 0; i < n; ++i) {
			auto& t = items[i];
			Amount p = Amount(t.profit) * b.weight, q = Amount(t.weight) * b.profit;
			if (p == q) continue;
			Count limit = Count(std::min<Amount>(t.count, gap / (p > q ? p - q : q - p)));
			if (i < split) {
				add(t.index, t.count - limit);
				capacity -= Amount(t.count - limit) * t.weight;
				t.take = limit;
			}
			t.count = limit;
		}
		std::erase_if(items, [](const auto& t) { return !t.count; });
		Count divisor = 0;
		for (const auto& t : items) divisor = std::gcd(divisor, t.weight);
		capacity /= divisor;
		b.weight /= divisor;
		gap /= divisor;
		for (auto& t : items) {
			t.weight /= divisor;
			t.count = t.fit(capacity);
		}
		bool small = capacity < (1 << 20);
		if (!knapsack_search(items, capacity, b.weight, gap, small ? 65536 : 4000000)) {
			if (!small || !knapsack_dp(items, int(capacity), b, gap)) return false;
		}
	}
	for (const auto& t : items) add(t.index, t.take);
	Wide value = 0;
	for (std::size_t j = 0; j < x.size(); ++j) value += model.cost[j] * x[j];
	out.emplace(value, std::move(x));
	return true;
}

}

#endif
