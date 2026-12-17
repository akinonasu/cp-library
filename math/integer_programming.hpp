#ifndef CP_LIBRARY_INTEGER_PROGRAMMING_HPP
#define CP_LIBRARY_INTEGER_PROGRAMMING_HPP

#include "../components/integer_presolve.hpp"

class IntegerProgramming {
  public:
	using Int = std::int64_t;
	using Wide = __int128_t;
	using Term = std::pair<int, Int>;
	using Result = integer_programming_detail::Result;

	explicit IntegerProgramming(int n = 0, Int lower = 0, Int upper = 1) {
		if (n < 0 || lower > upper) throw std::invalid_argument("variable bounds");
		model.lower.assign(n, lower);
		model.upper.assign(n, upper);
	}
	int size() const { return int(model.lower.size()); }
	int constraint_count() const { return count; }
	int add_variable(Int lower = 0, Int upper = 1) {
		if (lower > upper) throw std::invalid_argument("variable bounds");
		if (size() == std::numeric_limits<int>::max()) throw std::length_error("variables");
		model.lower.push_back(lower);
		model.upper.push_back(upper);
		return size() - 1;
	}
	void set_bounds(int i, Int lower, Int upper) {
		if (lower > upper) throw std::invalid_argument("variable bounds");
		model.lower.at(i) = lower;
		model.upper[i] = upper;
	}
	void add_leq(std::vector<Term> terms, Int rhs) { add(terms, {}, rhs); }
	void add_geq(std::vector<Term> terms, Int rhs) { add(terms, rhs, {}); }
	void add_eq(std::vector<Term> terms, Int rhs) { add(terms, rhs, rhs); }
	void add_constraint(std::vector<Term> terms, Int lower, Int upper) {
		if (lower > upper) throw std::invalid_argument("constraint bounds");
		add(terms, lower, upper);
	}
	[[nodiscard]] std::optional<Result> maximize(const std::vector<Int>& objective) const { return solve(objective, 1); }
	[[nodiscard]] std::optional<Result> minimize(const std::vector<Int>& objective) const { return solve(objective, -1); }
	[[nodiscard]] std::optional<Result> feasible() const { return maximize(std::vector<Int>(size())); }

  private:
	integer_programming_detail::Model model;
	int count = 0;
	void add(std::vector<Term>& terms, std::optional<Int> lower, std::optional<Int> upper) {
		if (model.rows.size() + bool(lower) + bool(upper) > std::size_t(std::numeric_limits<int>::max()))
			throw std::length_error("constraints");
		if (!std::is_sorted(terms.begin(), terms.end())) std::sort(terms.begin(), terms.end());
		integer_programming_detail::Row r;
		r.terms.reserve(terms.size());
		for (std::size_t i = 0; i < terms.size();) {
			int j = terms[i].first;
			if (j < 0 || j >= size()) throw std::out_of_range("variable");
			Wide a = 0;
			do a += terms[i++].second; while (i < terms.size() && terms[i].first == j);
			if (a < std::numeric_limits<Int>::min() || a > std::numeric_limits<Int>::max())
				throw std::overflow_error("coefficient");
			if (a) r.terms.emplace_back(j, a);
		}
		if (upper) {
			r.rhs = *upper;
			if (lower) model.rows.push_back(r);
			else model.rows.push_back(std::move(r));
		}
		if (lower) {
			r.rhs = -Wide(*lower);
			for (auto& t : r.terms) t.second = -t.second;
			model.rows.push_back(std::move(r));
		}
		++count;
	}
	std::optional<Result> solve(const std::vector<Int>& objective, int sign) const {
		if (objective.size() != model.lower.size()) throw std::invalid_argument("objective size");
		auto work = model;
		work.cost.reserve(objective.size());
		for (Int c : objective) work.cost.push_back(Wide(c) * sign);
		auto result = integer_programming_detail::optimize(work);
		if (result && sign < 0) result->value = -result->value;
		return result;
	}
};

#endif
