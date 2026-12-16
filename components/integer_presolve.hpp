#ifndef CP_LIBRARY_INTEGER_PRESOLVE_HPP
#define CP_LIBRARY_INTEGER_PRESOLVE_HPP

#include "integer_knapsack.hpp"
#include "integer_network.hpp"
#include "integer_search.hpp"
#include "../data_structure/dsu.hpp"
#include <stdexcept>

namespace integer_programming_detail {

inline void validate(const Model& m) {
	auto accumulate = [&](Wide& sum, int j, Wide a) {
		Wide term = absolute(a) * std::max(absolute(m.lower[j]), absolute(m.upper[j]));
		if (std::numeric_limits<Wide>::max() - sum < term) throw std::overflow_error("integer programming sum");
		sum += term;
	};
	Wide sum = 0;
	for (int j = 0; j < int(m.cost.size()); ++j) accumulate(sum, j, m.cost[j]);
	for (auto& r : m.rows) {
		sum = 0;
		for (auto [j, a] : r.terms) accumulate(sum, j, a);
	}
}

inline void normalize(Row& r) {
	std::uint64_t g = 0;
	for (auto t : r.terms) {
		g = std::gcd(g, std::uint64_t(absolute(t.second)));
		if (g == 1) return;
	}
	if (!g) return;
	for (auto& t : r.terms) t.second /= g;
	r.rhs = r.rhs / g - (r.rhs % g < 0);
}

inline bool simplify(Model& m) {
	for (auto& r : m.rows) normalize(r);
	for (int pass = 0; pass < 4; ++pass) {
		if (!Domains(m).presolve(m)) return false;
		std::vector<unsigned char> signs(m.cost.size());
		int used = 0;
		bool changed = false;
		for (auto& r : m.rows) {
			Wide low = 0, high = 0, fixed = 0;
			int count = 0;
			for (auto [j, a] : r.terms) {
				if (m.lower[j] == m.upper[j]) fixed += a * m.lower[j];
				else {
					low += a * (a > 0 ? m.lower[j] : m.upper[j]);
					high += a * (a > 0 ? m.upper[j] : m.lower[j]);
					r.terms[count++] = {j, a};
				}
			}
			if (fixed + low > r.rhs) return false;
			if (fixed + high <= r.rhs) continue;
			if (count != int(r.terms.size())) {
				r.terms.resize(count);
				r.rhs -= fixed;
				normalize(r);
				changed = true;
			}
			if (used && r.rhs < -m.rows[used - 1].rhs) {
				const auto& prev = m.rows[used - 1].terms;
				if (std::equal(r.terms.begin(), r.terms.end(), prev.begin(), prev.end(),
					[](Term a, Term b) { return a.first == b.first && a.second == -b.second; })) return false;
			}
			for (auto [j, a] : r.terms) signs[j] |= a > 0 ? 1 : 2;
			if (&r != &m.rows[used]) m.rows[used] = std::move(r);
			++used;
		}
		m.rows.resize(used);
		if (!used || pass == 3) break;
		for (int j = 0; j < int(signs.size()); ++j) {
			if (!signs[j]) continue;
			if (signs[j] == 1 && m.cost[j] <= 0) m.upper[j] = m.lower[j], changed = true;
			if (signs[j] == 2 && m.cost[j] >= 0) m.lower[j] = m.upper[j], changed = true;
		}
		if (!changed) break;
	}
	return true;
}

inline bool equation(const Model& m, std::optional<Result>& out) {
	if (m.cost.size() != 2) return false;
	for (int i = 1; i < int(m.rows.size()); ++i) {
		const auto& r = m.rows[i - 1];
		const auto& s = m.rows[i];
		if (r.terms.size() != 2 || s.terms.size() != 2) continue;
		const Wide a = r.terms[0].second, b = r.terms[1].second;
		if (a != -s.terms[0].second || b != -s.terms[1].second) continue;
		if (r.rhs < -s.rhs) return true;
		if (r.rhs != -s.rhs) continue;
		const Wide step = absolute(b);
		Wide u = 1, v = 0, p = absolute(a), q = step;
		while (q) {
			u -= p / q * v;
			p %= q;
			std::swap(u, v);
			std::swap(p, q);
		}
		Wide x = m.lower[0];
		const Wide residue = r.rhs % step * (a < 0 ? -u : u) % step;
		x += ((residue - x) % step + step) % step;
		if (x > m.upper[0]) return true;
		Wide left = 0, right = (m.upper[0] - x) / step;
		auto restrict = [&](auto value, bool increasing, Wide limit) {
			if (increasing) {
				if (value(left) > limit) return false;
				if (value(right) <= limit) return true;
			} else {
				if (value(right) > limit) return false;
				if (value(left) <= limit) return true;
			}
			Wide l = left, h = right;
			while (l + 1 < h) {
				Wide k = (l + h) / 2;
				if ((value(k) <= limit) == increasing) l = k;
				else h = k;
			}
			if (increasing) right = l;
			else left = h;
			return true;
		};
		Wide low = b * (b > 0 ? m.lower[1] : m.upper[1]);
		Wide high = b * (b > 0 ? m.upper[1] : m.lower[1]);
		if (!restrict([&](Wide k) { return a * (x + step * k) + low; }, a > 0, r.rhs) ||
			!restrict([&](Wide k) { return -a * (x + step * k) - high; }, a < 0, -r.rhs)) return true;
		auto y = [&](Wide t) { return (r.rhs - a * t) / b; };
		for (const auto& row : m.rows) {
			auto value = [&](Wide k) {
				Wide t = x + step * k;
				Wide sum = 0;
				for (auto [j, c] : row.terms) sum += c * (j == 0 ? t : y(t));
				return sum;
			};
			if (!restrict(value, value(left) <= value(right), row.rhs)) return true;
		}
		auto score = [&](Wide t) { return m.cost[0] * t + m.cost[1] * y(t); };
		Wide first = x + step * left, last = x + step * right;
		Wide t = score(first) >= score(last) ? first : last;
		out = Result{score(t), {Int(t), Int(y(t))}};
		return true;
	}
	return false;
}

inline std::optional<Result> solve_component(Model& m) {
	std::optional<Result> ans;
	if (knapsack(m, ans) || equation(m, ans) || network(m, ans) || set_packing(m, ans) || small_binary(m, ans)) return ans;
	std::uint64_t g = 0;
	for (Wide c : m.cost) {
		g = std::gcd(g, std::uint64_t(absolute(c)));
		if (g == 1) break;
	}
	if (g <= 1) return Search(m).run();
	for (auto& c : m.cost) c /= g;
	ans = Search(m).run();
	if (ans) ans->value *= g;
	return ans;
}

inline std::optional<Result> optimize(Model& m) {
	validate(m);
	if (!simplify(m)) return std::nullopt;
	const int n = int(m.cost.size());
	dsu sets(n);
	std::vector<int> id(n, -1), index(n, -1);
	for (const auto& r : m.rows) {
		const int first = r.terms[0].first;
		for (auto t : r.terms) {
			sets.merge(first, t.first);
			index[t.first] = 0;
		}
	}
	if (n > 0 && index[0] == 0 && sets.size(0) == n) return solve_component(m);
	Result ans{0, m.lower};
	std::vector<Model> parts;
	for (int j = 0; j < n; ++j) {
		if (index[j] < 0) {
			if (m.cost[j] > 0) ans.x[j] = m.upper[j];
			ans.value += ans.x[j] * m.cost[j];
			continue;
		}
		int& k = id[sets.leader(j)];
		if (k == -1) {
			k = int(parts.size());
			parts.emplace_back();
		}
		auto& p = parts[k];
		index[j] = int(p.cost.size());
		p.cost.push_back(m.cost[j]);
		p.lower.push_back(m.lower[j]);
		p.upper.push_back(m.upper[j]);
	}
	for (auto& r : m.rows) {
		auto& p = parts[id[sets.leader(r.terms[0].first)]];
		for (auto& t : r.terms) t.first = index[t.first];
		p.rows.push_back(std::move(r));
	}
	for (auto& p : parts) {
		auto solution = solve_component(p);
		if (!solution) return std::nullopt;
		ans.value += solution->value;
		p.lower = std::move(solution->x);
	}
	for (int j = 0; j < n; ++j)
		if (index[j] >= 0) ans.x[j] = parts[id[sets.leader(j)]].lower[index[j]];
	return ans;
}

}

#endif
