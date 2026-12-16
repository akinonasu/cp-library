#ifndef CP_LIBRARY_INTEGER_BINARY_HPP
#define CP_LIBRARY_INTEGER_BINARY_HPP

#include "integer_relaxation.hpp"
#include <array>
#include <bit>

namespace integer_programming_detail {

inline bool set_packing(const Model& model, std::optional<Result>& out) {
	using Mask = std::uint64_t;
	const int n = int(model.cost.size());
	if (n > 64) return false;
	std::array<Mask, 64> conflict{};
	std::array<int, 64> rank{}, order{};
	std::iota(order.begin(), order.begin() + n, 0);
	for (int j = 0; j < n; ++j)
		if (model.lower[j] || model.upper[j] != 1 || model.cost[j] <= 0) return false;
	for (const auto& row : model.rows)
		if (row.rhs != 1) return false;
	std::sort(order.begin(), order.begin() + n, [&](int i, int j) { return model.cost[i] > model.cost[j]; });
	for (int j = 0; j < n; ++j) rank[order[j]] = j;
	for (const auto& row : model.rows) {
		Mask mask = 0;
		for (auto [j, a] : row.terms) {
			if (a != 1) return false;
			mask |= Mask(1) << rank[j];
		}
		for (auto t : row.terms) conflict[rank[t.first]] |= mask;
	}
	Wide best = 0;
	Mask witness = 0;
	auto dfs = [&](auto& self, Mask left, Mask chosen, Wide score) -> void {
		if (score > best) best = score, witness = chosen;
		while (left) {
			Wide upper = score;
			for (Mask rest = left; rest && upper <= best;) {
				upper += model.cost[order[std::countr_zero(rest)]];
				for (Mask clique = rest; clique;) {
					int j = std::countr_zero(clique);
					rest &= ~(Mask(1) << j);
					clique &= conflict[j] & rest;
				}
			}
			if (upper <= best) return;
			int j = std::countr_zero(left);
			left &= left - 1;
			self(self, left & ~conflict[j], chosen | (Mask(1) << j), score + model.cost[order[j]]);
		}
	};
	dfs(dfs, n == 64 ? ~Mask(0) : (Mask(1) << n) - 1, 0, 0);
	out = Result{best, std::vector<Int>(n)};
	for (int j = 0; j < n; ++j) out->x[order[j]] = (witness >> j) & 1;
	return true;
}

inline bool small_binary(const Model& model, std::optional<Result>& out) {
	const int n = int(model.cost.size()), m = int(model.rows.size());
	if (n > 25 || m > 32) return false;
	using Slack = std::array<std::int16_t, 32>;
	struct Column {
		Slack delta[2];
		Int loss;
		int j;
		bool prefer;
	};
	std::vector<Column> columns(n);
	Wide total = 0;
	Int upper = 0;
	for (int j = 0; j < n; ++j) {
		if (model.lower[j] != 0 || model.upper[j] != 1) return false;
		Wide loss = model.cost[j] < 0 ? -model.cost[j] : model.cost[j];
		total += loss;
		if (total >= std::numeric_limits<Int>::max()) return false;
		columns[j].j = j;
		columns[j].prefer = model.cost[j] > 0;
		columns[j].loss = Int(loss);
		if (columns[j].prefer) upper += Int(loss);
	}
	Slack start{};
	for (int i = 0; i < m; ++i) {
		const auto& row = model.rows[i];
		Wide slack = row.rhs, sum = 0;
		for (auto [j, a] : row.terms) {
			Wide d = a < 0 ? -a : a;
			sum += d;
			if (sum > 32767) return false;
			columns[j].delta[a > 0][i] = std::int16_t(d);
			if (a < 0) slack -= a;
		}
		if (slack < 0 || slack > sum) return false;
		start[i] = std::int16_t(slack);
	}
	std::sort(columns.begin(), columns.end(), [](const Column& a, const Column& b) { return a.loss > b.loss; });
	Int best = std::numeric_limits<Int>::min();
	unsigned witness = 0;
	int budget = 32768;
	auto dfs = [&](auto& self, int k, unsigned bits, Int score, const Slack& slack) -> bool {
		if (k == n) {
			best = score;
			witness = bits;
			return true;
		}
		if (--budget < 0) return false;
		const auto& col = columns[k];
		for (int x = col.prefer; ; x ^= 1) {
			if (score <= best) break;
			Slack left;
			int invalid = 0;
			for (int i = 0; i < 32; ++i) {
				left[i] = std::int16_t(slack[i] - col.delta[x][i]);
				invalid |= left[i];
			}
			if (invalid >= 0 && !self(self, k + 1, bits | (unsigned(x) << col.j), score, left)) return false;
			if (x != col.prefer) break;
			score -= col.loss;
		}
		return true;
	};
	if (!dfs(dfs, 0, 0, upper, start)) return false;
	if (best > std::numeric_limits<Int>::min()) {
		out = Result{best, std::vector<Int>(n)};
		for (int j = 0; j < n; ++j) out->x[j] = (witness >> j) & 1;
	}
	return true;
}

class PackingSearch {
	using Slack = std::array<int, 8>;
	struct Flip {
		Int loss;
		int j, change;
		Slack delta;
	};
	const Model& model;
	const Relaxation& lp;
	Result* best;
	std::vector<Slack> weights;
	Slack capacity{};
	std::vector<Int> x;
	std::vector<Flip> add, remove;
	int budget = 2048;
	Int gap;

	bool visit(int a, int b, Int spent, int score, Slack slack) {
		if (--budget < 0) return false;
		if (score > best->value) {
			int invalid = 0;
			for (auto v : slack) invalid |= v;
			if (invalid >= 0) {
				gap -= Int((score - best->value) * lp.multiplier());
				*best = {score, x};
			}
		}
		bool take = score <= best->value;
		const auto& next = take ? add : remove;
		for (int k = take ? a : b; k < int(next.size()); ++k) {
			const auto& f = next[k];
			if (spent + f.loss > gap) break;
			x[f.j] ^= 1;
			Slack left;
			for (int i = 0; i < 8; ++i) left[i] = slack[i] + f.delta[i];
			if (!visit(take ? k + 1 : a, take ? b : k + 1, spent + f.loss, score + f.change, left)) return false;
			x[f.j] ^= 1;
		}
		return true;
	}

  public:
	PackingSearch(const Model& input, const Relaxation& relaxation) : model(input), lp(relaxation) {
		const int n = int(input.cost.size()), m = int(input.rows.size());
		if (!lp.active() || n > 512 || m > 8) return;
		Wide total = 0;
		for (int j = 0; j < n; ++j) {
			total += input.cost[j];
			if (input.lower[j] != 0 || input.upper[j] != 1 || input.cost[j] < 0 || total > std::numeric_limits<int>::max()) return;
		}
		weights.resize(n);
		for (int i = 0; i < m; ++i) {
			const auto& row = input.rows[i];
			Wide sum = 0;
			for (auto [j, a] : row.terms) {
				sum += a;
				if (a < 0 || sum > std::numeric_limits<int>::max()) return;
				weights[j][i] = int(a);
			}
			if (row.rhs < 0 || row.rhs > sum) return;
			capacity[i] = int(row.rhs);
		}
		x.resize(n);
	}
	bool run(const std::vector<Int>& lo, const std::vector<Int>& hi, Wide bound, Result& solution) {
		if (x.empty()) return false;
		const Wide diff = bound - (solution.value + 1) * lp.multiplier();
		if (diff < 0 || diff >= (Wide(1) << 62)) return false;
		gap = Int(diff);
		best = &solution;
		budget = 2048;
		int score = 0, cheap = 0;
		Slack slack = capacity;
		add.clear();
		remove.clear();
		for (int j = 0; j < int(x.size()); ++j) {
			const Wide r = lp.loss(j);
			x[j] = r > 0 || (r == 0 && lp.primal(j) > 0.5) ? hi[j] : lo[j];
			if (x[j]) {
				score += int(model.cost[j]);
				for (int i = 0; i < 8; ++i) slack[i] -= weights[j][i];
			}
			if (lo[j] == hi[j]) continue;
			const Wide loss = r < 0 ? -r : r;
			if (loss <= gap / 8 && ++cheap > 6) return false;
			if (loss > gap) continue;
			Flip f{Int(loss), j, int(x[j] ? -model.cost[j] : model.cost[j]), weights[j]};
			if (!x[j]) for (int& w : f.delta) w = -w;
			(x[j] ? remove : add).push_back(f);
		}
		auto cmp = [](const Flip& a, const Flip& b) { return a.loss < b.loss; };
		std::sort(add.begin(), add.end(), cmp);
		std::sort(remove.begin(), remove.end(), cmp);
		return visit(0, 0, 0, score, slack);
	}
};

}

#endif
