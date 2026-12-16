#ifndef CP_LIBRARY_INTEGER_RELAXATION_HPP
#define CP_LIBRARY_INTEGER_RELAXATION_HPP

#include "integer_programming_model.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace integer_programming_detail {

class Relaxation {
	const Model& model;
	int n, m, stride;
	std::vector<double> tableau, value, price, endpoints;
	std::vector<int> basic, nonbasic;
	std::vector<unsigned char> high;
	std::vector<Wide> reduced;
	Wide scale = 0, cap = 0;
	int pivots = 0;

	double* row(int i) { return tableau.data() + std::size_t(i) * stride; }
	void reset() {
		std::fill(tableau.begin(), tableau.end(), 0.);
		std::iota(basic.begin(), basic.end(), n);
		std::iota(nonbasic.begin(), nonbasic.end(), 0);
		for (int i = 0; i < m; ++i) {
			for (auto [j, a] : model.rows[i].terms) row(i)[j] = double(a);
			row(i)[n] = double(model.rows[i].rhs);
		}
		for (int j = 0; j < n; ++j) {
			row(m)[j] = -double(model.cost[j]);
			high[j] = model.cost[j] > 0;
		}
		pivots = 0;
	}
	void pivot(int i, int j, double target, bool upper) {
		auto* p = row(i);
		const double inv = 1 / p[j], move = (value[basic[i]] - target) * inv;
		for (int k = 0; k <= n; ++k) p[k] *= inv;
		p[j] = inv;
		for (int h = 0; h <= m; ++h) {
			if (h == i) continue;
			auto* q = row(h);
			const double a = q[j];
			if (a == 0) continue;
			if (h < m) value[basic[h]] -= a * move;
			for (int k = 0; k <= n; ++k) q[k] -= a * p[k];
			q[j] = -a * inv;
		}
		value[basic[i]] = target;
		value[nonbasic[j]] += move;
		high[j] = upper;
		std::swap(basic[i], nonbasic[j]);
		++pivots;
	}
	Wide certify(const std::vector<Int>& lo, const std::vector<Int>& hi, bool ray) {
		for (int j = 0; j < n; ++j) reduced[j] = ray ? 0 : scale * model.cost[j];
		Wide bound = 0;
		for (int i = 0; i < m; ++i) {
			if (!(price[i] > 0)) continue;
			const double x = price[i] * double(scale);
			Wide q = x >= double(cap) ? cap : std::min(cap, Wide(x + 0.5));
			if (!q) continue;
			bound += q * model.rows[i].rhs;
			for (auto [j, a] : model.rows[i].terms) reduced[j] -= q * a;
		}
		for (int j = 0; j < n; ++j) bound += reduced[j] * (reduced[j] < 0 ? lo[j] : hi[j]);
		return bound;
	}

  public:
	explicit Relaxation(const Model& input) : model(input), n(int(input.cost.size())), m(int(input.rows.size())), stride(0) {
		if (!n || !m || n > 2048 || m > 2048 || n * m > 196608) return;
		auto magnitude = [](Wide x) { return x < 0 ? -x : x; };
		auto weight = [&](int j) { return std::max({Wide(1), magnitude(input.lower[j]), magnitude(input.upper[j])}); };
		Wide peak = 0;
		for (int j = 0; j < n; ++j) peak += magnitude(input.cost[j]) * weight(j);
		for (const auto& r : input.rows) {
			Wide total = 0;
			for (auto [j, a] : r.terms) total += magnitude(a) * weight(j);
			peak = std::max({peak, total, magnitude(r.rhs)});
		}
		cap = std::min(Wide(1) << 50, (Wide(1) << 123) / std::max(Wide(1), peak) / (m + 1));
		if (cap < 16) return;
		scale = std::min(Wide(1) << 30, cap / 8);
		stride = n + 1;
		tableau.resize((m + 1) * stride);
		basic.resize(m);
		nonbasic.resize(n);
		high.resize(n);
		price.resize(m);
		value.resize(n + m);
		endpoints.resize(n);
		reduced.resize(n);
		reset();
	}
	bool active() const { return scale != 0; }
	double primal(int j) const { return value[j]; }
	Wide multiplier() const { return scale; }
	Wide loss(int j) const { return reduced[j]; }

	std::optional<Wide> solve(const std::vector<Int>& lo, const std::vector<Int>& hi) {
		if (pivots > 4096) reset();
		for (int j = 0; j < n; ++j) {
			const int v = nonbasic[j];
			endpoints[j] = value[v] = v >= n ? 0. : double(high[j] ? hi[v] : lo[v]);
		}
		for (int i = 0; i < m; ++i) {
			const auto* a = row(i);
			double x = a[n];
			for (int j = 0; j < n; ++j) x -= a[j] * endpoints[j];
			value[basic[i]] = x;
		}
		const int limit = 4 * (n + m) + 32;
		for (int step = 0; step < limit; ++step) {
			double worst = 1e-8, target = 0;
			int i = -1;
			bool upper = false;
			for (int h = 0; h < m; ++h) {
				const int v = basic[h];
				const double low = v < n ? double(lo[v]) : 0;
				if (low - value[v] > worst) {
					i = h, target = low, worst = low - value[v], upper = false;
				} else if (v < n && value[v] - double(hi[v]) > worst) {
					i = h, target = double(hi[v]), worst = value[v] - target, upper = true;
				}
			}
			if (i < 0) break;
			int j = -1;
			double best = std::numeric_limits<double>::infinity();
			const double sign = upper ? -1 : 1;
			for (int k = 0; k < n; ++k) {
				const double slope = row(i)[k] * (high[k] ? sign : -sign);
				if (!(slope > 1e-10)) continue;
				const double ratio = std::abs(row(m)[k]) / slope;
				if (ratio < best) j = k, best = ratio;
			}
			if (j < 0) {
				std::fill(price.begin(), price.end(), 0.);
				if (basic[i] >= n) price[basic[i] - n] = sign;
				for (int k = 0; k < n; ++k)
					if (nonbasic[k] >= n) price[nonbasic[k] - n] = sign * row(i)[k];
				if (certify(lo, hi, true) < 0) return std::nullopt;
				break;
			}
			pivot(i, j, target, upper);
			if (step + 1 == limit) pivots = 4097;
		}
		std::fill(price.begin(), price.end(), 0.);
		for (int j = 0; j < n; ++j)
			if (nonbasic[j] >= n) price[nonbasic[j] - n] = row(m)[j];
		return certify(lo, hi, false);
	}
};

}

#endif
