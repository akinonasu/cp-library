#ifndef CP_LIBRARY_INTEGER_SEARCH_HPP
#define CP_LIBRARY_INTEGER_SEARCH_HPP

#include "integer_binary.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace integer_programming_detail {

inline Wide absolute(Wide x) { return x < 0 ? -x : x; }

class Domains {
	using Unsigned = __uint128_t;
	struct Change { int var; Int lo, hi; };
	std::vector<Change> trail;
	std::vector<Wide> activity;
	std::vector<Unsigned> largest;
	std::vector<int> queue;
	std::vector<unsigned char> pending;
	std::size_t budget = 0;
	bool recording = true;

	void schedule(int i) {
		if (pending[i]) return;
		pending[i] = 1;
		queue.push_back(i);
	}
	void clear() {
		for (int i : queue) pending[i] = 0;
		queue.clear();
	}
	void replace(int j, Int l, Int h, bool forward) {
		const Wide dl = Wide(l) - lo[j], dh = Wide(h) - hi[j];
		for (auto [i, a] : columns[j]) {
			const Wide change = a * (a > 0 ? dl : dh);
			if (change) {
				activity[i] += change;
				if (forward) schedule(i);
			}
		}
		upper_bound += model.cost[j] * (model.cost[j] > 0 ? dh : dl);
		lo[j] = l;
		hi[j] = h;
	}

  protected:
	const Model& model;
	std::vector<std::vector<Term>> columns;
	std::vector<Int> lo, hi;
	Wide upper_bound = 0, largest_gain = 0;
	std::size_t mark() const { return trail.size(); }
	void restore(std::size_t target) {
		clear();
		while (trail.size() > target) {
			auto [j, l, h] = trail.back();
			trail.pop_back();
			replace(j, l, h, false);
		}
	}
	void restrict_to(int j, Int l, Int h) {
		if (recording) trail.push_back({j, lo[j], hi[j]});
		replace(j, l, h, true);
	}
	void tighten(int j, Wide a, Unsigned slack) {
		if (lo[j] == hi[j] || !a) return;
		const Wide unit = absolute(a);
		if (slack >= Unsigned(unit * (Wide(hi[j]) - lo[j]))) return;
		const Wide span = Wide(slack) / unit;
		if (a > 0) restrict_to(j, lo[j], Int(lo[j] + span));
		else restrict_to(j, Int(hi[j] - span), hi[j]);
	}
	bool propagate() {
		std::size_t left = budget;
		while (!queue.empty()) {
			const int i = queue.back();
			queue.pop_back();
			pending[i] = 0;
			const auto& row = model.rows[i];
			if (activity[i] > row.rhs) return false;
			const Unsigned slack = Unsigned(row.rhs) - Unsigned(activity[i]);
			if (slack >= largest[i]) continue;
			for (auto [j, a] : row.terms) tighten(j, a, slack);
			if (left <= row.terms.size()) {
				clear();
				break;
			}
			left -= row.terms.size();
		}
		return true;
	}

  public:
	explicit Domains(const Model& input) : activity(input.rows.size()), largest(input.rows.size()),
		pending(input.rows.size()), model(input), columns(input.cost.size()), lo(input.lower), hi(input.upper) {
		for (int j = 0; j < int(lo.size()); ++j) {
			upper_bound += model.cost[j] * (model.cost[j] > 0 ? hi[j] : lo[j]);
			largest_gain = std::max(largest_gain, absolute(model.cost[j]) * (Wide(hi[j]) - lo[j]));
		}
		for (int i = 0; i < int(input.rows.size()); ++i) {
			schedule(i);
			for (auto [j, a] : input.rows[i].terms) {
				columns[j].emplace_back(i, a);
				activity[i] += a * (a > 0 ? lo[j] : hi[j]);
				largest[i] = std::max(largest[i], Unsigned(absolute(a) * (Wide(hi[j]) - lo[j])));
			}
			budget += 8 * input.rows[i].terms.size();
		}
	}
	bool presolve(Model& out) {
		recording = false;
		if (!propagate()) return false;
		out.lower.swap(lo);
		out.upper.swap(hi);
		return true;
	}
};

class Search : private Domains {
	int n;
	Relaxation lp;
	PackingSearch core;
	std::optional<Result> best;
	std::vector<Int> x;
	std::vector<Wide> remaining;
	std::vector<int> order;
	bool packing = true;
	int visited = 0;

	bool consider() {
		Wide score = 0;
		for (int j = 0; j < n; ++j) score += model.cost[j] * x[j];
		if (best && score <= best->value) return false;
		for (const auto& row : model.rows) {
			Wide v = 0;
			for (auto [j, a] : row.terms) v += a * x[j];
			if (v > row.rhs) return false;
		}
		best = Result{score, x};
		return true;
	}
	void greedy() {
		x = lo;
		for (int i = 0; i < int(model.rows.size()); ++i) {
			const auto& r = model.rows[i];
			Wide slack = r.rhs;
			for (auto [j, a] : r.terms) slack -= a * lo[j];
			if (slack < 0) return;
			remaining[i] = slack;
		}
		for (int j : order) {
			if (lo[j] == hi[j] || model.cost[j] <= 0) continue;
			Wide amount = Wide(hi[j]) - lo[j];
			for (auto [i, a] : columns[j]) {
				if (remaining[i] < a * amount) amount = remaining[i] / a;
				if (!amount) break;
			}
			if (amount) {
				x[j] = Int(lo[j] + amount);
				for (auto [i, a] : columns[j]) remaining[i] -= a * amount;
			}
		}
		consider();
	}
	struct Split { int var = -1; Int cut = 0; bool upper = false; };
	Split select() {
		if (!propagate() || (best && upper_bound <= best->value)) return {};
		if (best) {
			const auto slack = __uint128_t(upper_bound) - __uint128_t(best->value) - 1;
			if (slack < __uint128_t(largest_gain)) {
				for (int j = 0; j < n; ++j) tighten(j, -model.cost[j], slack);
				if (!propagate() || upper_bound <= best->value) return {};
			}
		}
		for (int j = 0; j < n; ++j) x[j] = model.cost[j] > 0 ? hi[j] : lo[j];
		if (consider()) return {};
		if (packing && visited < 8) greedy();
		if (visited < 8) ++visited;
		double score = -1;
		Split split;
		if (lp.active()) {
			auto certified = lp.solve(lo, hi);
			if (!certified) return {};
			Wide scale = lp.multiplier();
			auto closed = [&] { return best && *certified < (best->value + 1) * scale; };
			if (closed()) return {};
			for (int j = 0; j < n; ++j) {
				double v = lp.primal(j);
				if (!(v > double(lo[j]))) x[j] = lo[j];
				else if (v >= double(hi[j])) x[j] = hi[j];
				else {
					const double t = std::floor(v);
					const auto k = std::clamp(Int(t), lo[j], hi[j]);
					const double f = v - t;
					x[j] = k < hi[j] && f >= 0.5 ? k + 1 : k;
					if (k == hi[j] || f < 1e-7 || f > 1 - 1e-7) continue;
					double weight = f * (1 - f) * (1 + 0.05 * columns[j].size());
					if (weight > score) score = weight, split = {j, k, f >= 0.5};
				}
			}
			if (consider() && closed()) return {};
			if (packing && (visited <= 3 || !best)) {
				std::sort(order.begin(), order.end(), [&](int a, int b) {
					auto gain = [&](int j) {
						double v = lp.primal(j);
						return std::isfinite(v) ? v - double(lo[j]) : 0.;
					};
					return gain(a) > gain(b);
				});
				greedy();
				if (closed()) return {};
			}
			if (best) {
				if (packing && (core.run(lo, hi, *certified, *best) || closed())) return {};
				Wide slack = *certified - (best->value + 1) * scale;
				for (int j = 0; j < n; ++j) tighten(j, -lp.loss(j), __uint128_t(slack));
				if (!propagate() || upper_bound <= best->value) return {};
			}
		}
		if (split.var >= 0) {
			const auto j = split.var;
			const Wide width = Wide(hi[j]) - lo[j];
			if (split.cut >= lo[j] && split.cut < hi[j]) {
				if (width > 1024 && std::min(Wide(split.cut) - lo[j], Wide(hi[j]) - split.cut) < width / 8)
					split.cut = std::midpoint(lo[j], hi[j]);
				return split;
			}
		}
		score = -1;
		split = {};
		for (int j = 0; j < n; ++j) if (lo[j] < hi[j]) {
			double weight = (1. + columns[j].size()) * (1 + std::abs(double(model.cost[j])));
			if (weight > score) score = weight, split = {j, std::midpoint(lo[j], hi[j]), model.cost[j] > 0};
		}
		if (split.var < 0) {
			x = lo;
			consider();
		}
		return split;
	}

  public:
	explicit Search(const Model& input) : Domains(input), n(int(lo.size())), lp(input), core(input, lp),
		x(n), remaining(input.rows.size()), order(n) {
		for (Int l : lo) if (l < 0) packing = false;
		for (const auto& r : input.rows)
			for (auto t : r.terms) if (t.second < 0) packing = false;
		if (packing) {
			std::iota(order.begin(), order.end(), 0);
			std::vector<double> key(n);
			for (int j = 0; j < n; ++j) {
				double weight = 0;
				for (auto [i, a] : columns[j]) weight += double(a) / std::max(1., double(input.rows[i].rhs));
				key[j] = double(input.cost[j]) / std::max(1e-100, weight);
			}
			std::sort(order.begin(), order.end(), [&](int a, int b) { return key[a] > key[b]; });
		}
	}
	std::optional<Result> run() {
		struct Branch { std::size_t checkpoint; int j; Int l, h; };
		std::vector<Branch> stack;
		for (;;) {
			auto [j, cut, upper] = select();
			if (j >= 0) {
				if (upper) {
					stack.push_back({mark(), j, lo[j], cut});
					restrict_to(j, cut + 1, hi[j]);
				} else {
					stack.push_back({mark(), j, cut + 1, hi[j]});
					restrict_to(j, lo[j], cut);
				}
			} else {
				if (stack.empty()) break;
				auto b = stack.back();
				stack.pop_back();
				restore(b.checkpoint);
				restrict_to(b.j, b.l, b.h);
			}
		}
		return std::move(best);
	}
};

}

#endif
