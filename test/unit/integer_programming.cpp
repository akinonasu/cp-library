#include "math/integer_programming.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using Int = std::int64_t;
using Wide = __int128_t;
using Term = IntegerProgramming::Term;
constexpr Int low = std::numeric_limits<Int>::min(), high = std::numeric_limits<Int>::max();

struct Row {
	std::vector<Term> terms;
	std::optional<Int> lower, upper;

	Wide sum(const std::vector<Int> &x) const {
		Wide value = 0;
		for (auto [i, a] : terms) value += Wide(a) * x[i];
		return value;
	}
};

struct Problem {
	std::vector<std::pair<Int, Int>> bounds;
	std::vector<Row> rows;
	std::vector<Int> objective;

	bool valid(const std::vector<Int> &x) const {
		if (x.size() != bounds.size()) return false;
		for (int i = 0; i < int(bounds.size()); ++i)
			if (x[i] < bounds[i].first || x[i] > bounds[i].second) return false;
		for (const auto &row : rows) {
			Wide value = row.sum(x);
			if ((row.lower && value < *row.lower) || (row.upper && value > *row.upper)) return false;
		}
		return true;
	}

	Wide score(const std::vector<Int> &x) const {
		Wide value = 0;
		for (int i = 0; i < int(x.size()); ++i) value += Wide(x[i]) * objective[i];
		return value;
	}

	void check(std::optional<Wide> minimum, std::optional<Wide> maximum) const {
		IntegerProgramming problem;
		for (auto [l, r] : bounds) {
			int id = problem.add_variable(l, r);
			assert(id == problem.size() - 1);
		}
		for (const auto &row : rows) {
			if (!row.lower) problem.add_leq(row.terms, *row.upper);
			else if (!row.upper) problem.add_geq(row.terms, *row.lower);
			else if (row.lower == row.upper) problem.add_eq(row.terms, *row.lower);
			else problem.add_constraint(row.terms, *row.lower, *row.upper);
		}
		assert(problem.size() == int(bounds.size()) && problem.constraint_count() == int(rows.size()));
		auto verify = [&](const auto &result, std::optional<Wide> expected) {
			assert(bool(result) == bool(expected));
			if (!result) return;
			assert(valid(result->x));
			assert(result->value == *expected && score(result->x) == *expected);
		};
		verify(problem.maximize(objective), maximum);
		auto witness = problem.feasible();
		assert(bool(witness) == bool(maximum));
		if (witness) assert(witness->value == 0 && valid(witness->x));
		verify(problem.minimize(objective), minimum);
	}

	void brute() const {
		std::optional<Wide> minimum, maximum;
		std::vector<Int> x(bounds.size());
		auto enumerate = [&](auto &self, int i) -> void {
			if (i == int(x.size())) {
				if (!valid(x)) return;
				Wide value = score(x);
				if (!minimum || value < *minimum) minimum = value;
				if (!maximum || value > *maximum) maximum = value;
				return;
			}
			for (x[i] = bounds[i].first;; ++x[i]) {
				self(self, i + 1);
				if (x[i] == bounds[i].second) break;
			}
		};
		enumerate(enumerate, 0);
		check(minimum, maximum);
	}
};

void random_cases() {
	std::mt19937 rng(284791);
	for (int trial = 0; trial < 2000; ++trial) {
		int n = 1 + rng() % 7, m = rng() % 10;
		Problem p;
		std::vector<Int> x(n);
		for (int i = 0; i < n; ++i) {
			Int l = trial % 3 ? int(rng() % 6) - 3 : 0;
			if (trial % 7 == 0) l += (i % 2 ? -1 : 1) * (Int(1) << 55);
			int width = trial % 3 ? rng() % 4 : 1;
			p.bounds.emplace_back(l, l + width);
			x[i] = l + int(rng() % (width + 1));
			p.objective.push_back(int(rng() % 25) - 12);
		}
		for (int j = 0; j < m; ++j) {
			Row row;
			for (int k = 1 + rng() % (2 * n); k; --k) {
				int i = rng() % n;
				row.terms.emplace_back(i, int(rng() % 11) - 5);
			}
			Int rhs = trial % 2 ? Int(row.sum(x)) : int(rng() % 21) - 10;
			switch (rng() % 6) {
			case 0: row.lower = row.upper = rhs; break;
			case 1: case 2: row.lower = rhs - int(rng() % 5); break;
			case 3: case 4: row.upper = rhs + int(rng() % 5); break;
			default: row.lower = rhs - int(rng() % 5); row.upper = rhs + int(rng() % 5);
			}
			p.rows.push_back(row);
		}
		p.brute();
	}
}

void wide_cases() {
	Problem p;
	p.bounds = {{-2, 2}, {-2, 2}};
	p.objective = {low, high};
	for (Int a : {low, low + 1, Int(-1), Int(0), Int(1), high}) {
		for (Int b : {low, Int(-1), Int(1), high}) for (Int rhs : {low, Int(-1), Int(0), Int(1), high}) {
			std::vector<Term> terms{{0, a}, {1, b}};
			p.rows = {{terms, {}, rhs}};
			p.brute();
			p.rows = {{terms, rhs, {}}};
			p.brute();
			p.rows = {{terms, rhs, rhs}};
			p.brute();
		}
	}
	p.rows = {{{{0, high}, {1, low}, {0, high}, {0, low}, {1, -1}, {1, 1}}, -2, 2}};
	p.brute();
	p.bounds = {{low, low + 2}, {high - 2, high}};
	p.rows = {{{{0, high}, {1, high}}, low, high}};
	p.brute();
	p.bounds = {{low, high}, {low, high}};
	p.objective = {1, -1};
	p.rows = {{{{0, 1}, {1, 1}}, -1, -1}};
	p.check(Wide(low) - high, Wide(high) - low);
	p.objective = {1, 0};
	p.rows = {{{{0, low}, {1, high}}, low, low}};
	p.check(1 - high, 1);
	p.rows = {{{{0, 7}, {1, -11}}, 5, 5}, {{{0, 1}, {1, 1}}, 0, 1000000000000000}};
	p.check(7, 7 + 11 * ((1000000000000000LL - 11) / 18));
	p.bounds = {{low, high}, {-high, high}, {-1, 1}};
	p.rows.clear();
	p.objective = {low, low, high};
	p.check(2 * Wide(low) * high - high, std::numeric_limits<Wide>::max());
	IntegerProgramming large(1, low, high);
	large.add_variable(-high, high);
	large.add_variable(-1, 1);
	large.add_geq({{0, low}, {1, low}, {2, high}}, low);
	auto answer = large.maximize(p.objective);
	assert(answer && answer->value == std::numeric_limits<Wide>::max());
	assert((answer->x == std::vector<Int>{low, -high, 1}));
	p.bounds = {{low, low + 2}, {-high, -high + 2}, {-1, 1}};
	p.rows = {
		{{{0, 1}, {1, -1}, {2, 2}}, {}, -2},
		{{{0, 1}, {1, -1}, {2, -1}}, -2, {}}
	};
	p.brute();
}

void assignment() {
	std::mt19937 rng(765189);
	for (int n = 2; n <= 6; ++n) {
		Problem p;
		p.bounds.assign(n * n, {0, 1});
		for (int i = 0; i < n; ++i) {
			Row row{{}, 1, 1}, column{{}, 1, 1};
			for (int j = 0; j < n; ++j) {
				row.terms.emplace_back(i * n + j, 1);
				column.terms.emplace_back(j * n + i, 1);
				p.objective.push_back(int(rng() % 101) - 50);
			}
			p.rows.push_back(row);
			p.rows.push_back(column);
		}
		std::vector<int> perm(n);
		std::iota(perm.begin(), perm.end(), 0);
		Int minimum = high, maximum = low;
		do {
			Int value = 0;
			for (int i = 0; i < n; ++i) value += p.objective[i * n + perm[i]];
			minimum = std::min(minimum, value);
			maximum = std::max(maximum, value);
		} while (std::next_permutation(perm.begin(), perm.end()));
		p.check(minimum, maximum);
	}
	Problem rectangular;
	rectangular.bounds.assign(12, {0, 1});
	rectangular.objective = {-9, -8, -7, -6, 8, -9, 7, -5, 3, 5, 6, -10};
	for (int i = 0; i < 3; ++i) {
		Row row{{}, i == 0, 1};
		for (int j = 0; j < 4; ++j) row.terms.emplace_back(4 * i + j, 1);
		rectangular.rows.push_back(row);
	}
	for (int j = 0; j < 4; ++j)
		rectangular.rows.push_back({{{j, 1}, {4 + j, 1}, {8 + j, 1}}, {}, 1});
	rectangular.brute();
	Problem transport;
	transport.bounds.assign(4, {-1, 5});
	transport.objective = {9, -2, -4, 7};
	transport.rows = {
		{{{0, 1}, {1, 1}}, 4, 4},
		{{{2, 1}, {3, 1}}, 3, 3},
		{{{0, 1}, {2, 1}}, {}, 5},
		{{{1, 1}, {3, 1}}, {}, 4}
	};
	transport.brute();
}

void knapsack() {
	std::mt19937 rng(51571);
	auto check = [](int capacity, int count, const std::vector<Int> &weight, const std::vector<Int> &value) {
		Problem p;
		Row row{{}, {}, capacity};
		std::vector<Wide> dp(capacity + 1);
		for (int i = 0; i < int(weight.size()); ++i) {
			p.bounds.emplace_back(0, count);
			row.terms.emplace_back(i, weight[i]);
			for (int k = 0; k < count; ++k) for (int j = capacity; j >= weight[i]; --j)
				dp[j] = std::max(dp[j], dp[j - weight[i]] + value[i]);
		}
		p.objective = value;
		p.rows.push_back(row);
		p.check(0, dp[capacity]);
	};
	for (int trial = 0; trial < 16; ++trial) {
		std::vector<Int> weight(18), value(18);
		for (int i = 0; i < 18; ++i) {
			weight[i] = 1 + rng() % 20;
			value[i] = trial % 2 ? 1 + int(rng() % 100) : high - int(rng() % 100);
		}
		check(40, 1, weight, value);
	}
	std::vector<Int> subset{100, 102, 104, 106, 100, 102, 104, 106};
	check(3971, 10, subset, subset);
	Problem mixed;
	mixed.bounds = {{-4, 12}, {1, 8}, {-20, 5}, {-7, 9}};
	mixed.rows = {{{{0, -7}, {1, 11}, {2, 9}, {3, 0}}, {}, 39}};
	mixed.objective = {-13, 17, 8, 1};
	mixed.brute();
}

void binary_packing() {
	Problem signed_rows;
	signed_rows.bounds.assign(6, {0, 1});
	signed_rows.objective = {7, -5, 13, 8, -1, -7};
	signed_rows.rows = {
		{{{0, 16383}, {1, -16382}, {2, 2}}, {}, 1},
		{{{1, 2}, {2, -5}, {3, 1}, {4, 3}}, -2, 2},
		{{{0, 1}, {3, 1}, {5, 1}}, 1, 1}
	};
	signed_rows.brute();

	Problem intervals;
	intervals.bounds.assign(64, {0, 1});
	std::vector<Wide> best(65);
	for (int i = 0; i < 64; ++i) {
		Int value = 1 + i * 73 % 97;
		intervals.objective.push_back(value);
		if (i >= 2) intervals.rows.push_back({{{i - 2, 1}, {i - 1, 1}, {i, 1}}, {}, 1});
		best[i + 1] = std::max(best[i], best[std::max(i - 2, 0)] + value);
	}
	intervals.check(0, best.back());

	const int groups = 3, n = 30, capacity = 48;
	Problem p;
	p.bounds.assign(groups * n, {0, 1});
	p.objective.resize(groups * n);
	std::mt19937 rng(49081);
	Int total = 0;
	for (int g = 0; g < groups; ++g) {
		Row first{{}, {}, capacity}, second{{}, {}, capacity};
		std::vector<std::vector<Int>> dp(capacity + 1, std::vector<Int>(capacity + 1));
		for (int i = 0; i < n; ++i) {
			int j = i * groups + g;
			int a = 1 + rng() % 12, b = 1 + rng() % 12;
			p.objective[j] = 1 + rng() % 1000;
			first.terms.emplace_back(j, a);
			second.terms.emplace_back(j, b);
			for (int x = capacity; x >= a; --x) for (int y = capacity; y >= b; --y)
				dp[x][y] = std::max(dp[x][y], dp[x - a][y - b] + p.objective[j]);
		}
		p.rows.push_back(first);
		p.rows.push_back(second);
		total += dp[capacity][capacity];
	}
	p.check(0, total);
}

void independent_set() {
	std::mt19937 rng(179231);
	Problem p;
	for (int i = 0; i < 15; ++i) {
		p.bounds.emplace_back(0, 1);
		p.objective.push_back(1 + rng() % 25);
		for (int j = 0; j < i; ++j) if (rng() % 3 == 0) p.rows.push_back({{{i, 1}, {j, 1}}, {}, 1});
	}
	p.brute();
	p.objective.assign(15, 1);
	for (auto &row : p.rows) std::swap(row.lower, row.upper);
	p.brute();
	const int groups = 12;
	Problem triangles;
	triangles.bounds.assign(3 * groups, {0, 1});
	triangles.objective.assign(3 * groups, 1);
	for (int i = 0; i < groups; ++i) for (int j = 0; j < 3; ++j) {
		int u = i + j * groups, v = i + (j + 1) % 3 * groups;
		triangles.rows.push_back({{{u, 1}, {v, 1}}, {}, 1});
	}
	triangles.bounds.emplace_back(-7, 4);
	triangles.objective.push_back(3);
	triangles.check(-21, groups + 12);
	triangles.rows.push_back({{{0, 1}, {groups, 1}, {2 * groups, 1}}, 2, {}});
	triangles.check(std::nullopt, std::nullopt);
}

template<class Exception, class F>
void expect_exception(F operation) {
	bool caught = false;
	try { operation(); } catch (const Exception &) { caught = true; }
	assert(caught);
}

void invalid_inputs() {
	IntegerProgramming p(2);
	expect_exception<std::invalid_argument>([] { IntegerProgramming problem(-1); });
	expect_exception<std::invalid_argument>([] { IntegerProgramming problem(2, 1, 0); });
	expect_exception<std::invalid_argument>([&] { p.add_variable(1, 0); });
	expect_exception<std::invalid_argument>([&] { p.set_bounds(0, 1, 0); });
	expect_exception<std::invalid_argument>([&] { p.add_constraint({}, 1, 0); });
	expect_exception<std::invalid_argument>([&] { (void)p.minimize({0}); });
	expect_exception<std::invalid_argument>([&] { (void)p.maximize({0, 0, 0}); });
	for (int i : {-1, 2}) {
		expect_exception<std::out_of_range>([&] { p.set_bounds(i, 0, 1); });
		expect_exception<std::out_of_range>([&] { p.add_eq({{i, 0}}, 0); });
	}
	expect_exception<std::overflow_error>([&] { p.add_leq({{0, high}, {0, 1}}, 0); });
	expect_exception<std::overflow_error>([&] { p.add_geq({{1, low}, {1, -1}}, 0); });
	assert(p.size() == 2 && p.constraint_count() == 0);
	auto result = p.maximize({1, 1});
	assert(result && result->value == 2);
	IntegerProgramming large(2, low, high);
	expect_exception<std::overflow_error>([&] { (void)large.minimize({low, low}); });
	large.add_eq({{0, low}, {1, low}}, 0);
	expect_exception<std::overflow_error>([&] { (void)large.feasible(); });
	large.set_bounds(1, 0, 0);
	assert(large.feasible());
}

int main() {
	Problem empty;
	empty.brute();
	empty.rows = {{{}, 0, 0}, {{}, -1, 2}};
	empty.brute();
	empty.rows.push_back({{}, 1, {}});
	empty.brute();
	IntegerProgramming problem(1);
	int id = problem.add_variable();
	assert(id == 1 && problem.size() == 2);
	problem.add_eq({{0, 1}, {1, 1}}, 1);
	auto initial = problem.maximize({1, -2});
	assert(initial && initial->value == 1);
	problem.set_bounds(0, 3, 4);
	assert(!problem.feasible());
	problem.set_bounds(1, -4, -2);
	auto updated = problem.minimize({1, -2});
	assert(updated && updated->value == 7);
	assert((initial->x == std::vector<Int>{1, 0}));
	problem.add_leq({{0, -2}, {1, 0}, {0, 2}}, -1);
	assert(!problem.maximize({0, 0}));
	IntegerProgramming parity(2, -50, 50);
	parity.add_eq({{0, 6}, {1, -10}}, 1);
	assert(!parity.feasible());
	random_cases();
	wide_cases();
	assignment();
	knapsack();
	binary_packing();
	independent_set();
	invalid_inputs();
}
