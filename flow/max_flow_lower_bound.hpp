#ifndef MAX_FLOW_LOWER_BOUND_HPP
#define MAX_FLOW_LOWER_BOUND_HPP

#include "max_flow.hpp"
#include "../components/flow_bounds.hpp"
#include <optional>
#include <utility>

template<class Cap = std::int64_t> class MaxFlowLowerBound {
	using Bounds = flow_detail::CapacityBounds<Cap>;
	using Unsigned = typename Bounds::Residual;
	using Wide = typename Bounds::Wide;

  public:
	using capacity_type = Cap;
	struct Edge { int from, to; Cap cap, flow, lower, upper; };
	struct Result { std::vector<Cap> flow; Cap value; };

  private:
	struct RawEdge { int from, to; Cap lower, upper; };
	std::vector<Cap> supply_;
	std::vector<RawEdge> edges_;
	MaxFlow<Unsigned> residual_;
	int saved_edges_ = -1, nonzero_lower_ = 0;
	int exhausted_source_ = -1, exhausted_sink_ = -1;
	struct State { MaxFlow<Unsigned> graph; Cap value; };
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < size()); }
	void index([[maybe_unused]] int i) const { assert(0 <= i && i < edge_count()); }
	static void append_residual(MaxFlow<Unsigned>& graph, int from, int to, Unsigned forward, Unsigned backward) {
		graph.graph_.arcs.push_back({to, forward});
		graph.graph_.arcs.push_back({from, backward});
	}
	bool zero_feasible(Cap lower, Cap upper) const {
		if (lower > 0 || upper < 0 || std::any_of(supply_.begin(), supply_.end(), [](Cap b) { return b != 0; })) return false;
		return !nonzero_lower_ || std::all_of(edges_.begin(), edges_.end(), [](const auto& e) {
			return e.lower <= 0 && e.upper >= 0;
		});
	}
	template<bool Continuing = false>
	std::optional<State> feasible(int s, int t, Cap lower, Cap upper) const {
		int n = size(), m = edge_count();
		std::vector<Wide> balance;
		if (!Continuing && zero_feasible(lower, upper)) {
			MaxFlow<Unsigned> graph(n);
			graph.reserve(m);
			for (const auto& e : edges_) append_residual(graph, e.from, e.to, Unsigned(e.upper), Unsigned(-Wide(e.lower)));
			return State{std::move(graph), Cap(0)};
		}
		if constexpr (Continuing) balance.resize(n);
		else {
			balance.assign(supply_.begin(), supply_.end());
			Wide sum = 0;
			for (Wide b : balance) sum += b;
			if (sum) return std::nullopt;
		}
		MaxFlow<Unsigned> graph(n + 2);
		graph.reserve(std::size_t(m) + n + 2);
		if constexpr (Continuing) {
			const auto first = residual_.graph_.arcs.begin();
			graph.graph_.arcs.insert(graph.graph_.arcs.end(), first, first + 2 * saved_edges_);
			for (int i = saved_edges_; i < m; ++i) {
				const auto& e = edges_[i];
				Cap base = std::clamp(Cap(0), e.lower, e.upper);
				balance[e.from] -= Wide(base), balance[e.to] += Wide(base);
				append_residual(graph, e.from, e.to, Unsigned(Wide(e.upper) - base), Unsigned(Wide(base) - e.lower));
			}
		} else if (nonzero_lower_) {
			for (const auto& e : edges_)
				balance[e.from] -= Wide(e.lower), balance[e.to] += Wide(e.lower);
		}
		if (s >= 0) balance[t] -= Wide(lower), balance[s] += Wide(lower);
		auto insert = [&](int from, int to, Cap low, Cap high) {
			Unsigned cap = Bounds::capacity(low, high);
			Unsigned amount = 0;
			if (balance[from] > 0 && balance[to] < 0) {
				amount = Unsigned(std::min({Wide(cap), balance[from], -balance[to]}));
				balance[from] -= Wide(amount), balance[to] += Wide(amount);
			}
			append_residual(graph, from, to, Unsigned(cap - amount), amount);
		};
		if constexpr (!Continuing)
			for (const auto& e : edges_) insert(e.from, e.to, e.lower, e.upper);
		if (s >= 0) insert(t, s, lower, upper);
		const int auxiliary_begin = graph.edge_count();
		Wide need = 0;
		for (int v = 0; v < n; ++v) {
			if (balance[v] > 0) graph.add_edge(n, v, Bounds::amount(balance[v])), need += balance[v];
			else if (balance[v] < 0) graph.add_edge(v, n + 1, Bounds::amount(-balance[v]));
		}
		Unsigned required = Bounds::amount(need);
		if (required) {
			if (n <= 256 && graph.edge_count() == auxiliary_begin + 2 && required > 4) {
				graph.graph_.build();
				if (flow_detail::push_relabel_run<Unsigned, std::uint64_t, true>(graph.graph_, n, n + 1) != required)
					return std::nullopt;
			} else if (graph.flow(n, n + 1) != required) return std::nullopt;
		}
		Cap value = s >= 0 ? Bounds::value(Wide(lower) + Wide(graph.get_edge(m).flow)) : Cap(0);
		for (int i = m; i < graph.edge_count(); ++i) graph.change_edge(i, 0, 0);
		return State{std::move(graph), value};
	}
	Result result(const State& state) const {
		Result answer{{}, state.value};
		answer.flow.reserve(edges_.size());
		for (int i = 0; i < edge_count(); ++i)
			answer.flow.push_back(Bounds::value(Wide(edges_[i].lower) + Wide(state.graph.get_edge(i).flow)));
		return answer;
	}
	void validate(int s, int t, [[maybe_unused]] Cap lower, [[maybe_unused]] Cap upper) const {
		vertex(s), vertex(t);
		assert(s != t && lower <= upper);
	}
	std::optional<Result> extreme_flow(int s, int t, Cap lower, Cap upper, bool maximum) const {
		validate(s, t, lower, upper);
		auto state = feasible(s, t, lower, upper);
		if (!state) return std::nullopt;
		if (maximum) {
			Unsigned sent = state->graph.flow(s, t, Bounds::amount(Wide(upper) - Wide(state->value)));
			state->value = Bounds::value(Wide(state->value) + Wide(sent));
		} else {
			Unsigned sent = state->graph.flow(t, s, Bounds::amount(Wide(state->value) - Wide(lower)));
			state->value = Bounds::value(Wide(state->value) - Wide(sent));
		}
		return result(*state);
	}

  public:
	explicit MaxFlowLowerBound(int n = 0) {
		assert(0 <= n && n <= std::numeric_limits<int>::max() / 2 - 3);
		supply_.assign(n, Cap(0));
	}
	int size() const { return int(supply_.size()); }
	int edge_count() const { return int(edges_.size()); }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max() / 2));
		edges_.reserve(m);
	}
	int add_edge(int from, int to, Cap lower, Cap upper) {
		vertex(from), vertex(to);
		Bounds::capacity(lower, upper);
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		int id = edge_count();
		edges_.push_back({from, to, lower, upper});
		nonzero_lower_ += lower != 0;
		exhausted_source_ = -1;
		return id;
	}
	int add_edge(int from, int to, Cap upper) { return add_edge(from, to, Cap(0), upper); }
	int add_edge_lower_bound(int from, int to, Cap lower) {
		return add_edge(from, to, lower, std::numeric_limits<Cap>::max());
	}
	Edge get_edge(int i) const {
		index(i);
		const auto& e = edges_[i];
		Cap flow = i < saved_edges_ ? Bounds::value(Wide(e.lower) + Wide(residual_.get_edge(i).flow)) : Cap(0);
		return {e.from, e.to, e.upper, flow, e.lower, e.upper};
	}
	std::vector<Edge> edges() const {
		std::vector<Edge> result;
		result.reserve(edge_count());
		for (int i = 0; i < edge_count(); ++i) result.push_back(get_edge(i));
		return result;
	}
	void change_edge(int i, Cap lower, Cap upper) {
		index(i);
		Bounds::capacity(lower, upper);
		nonzero_lower_ += (lower != 0) - (edges_[i].lower != 0);
		edges_[i].lower = lower, edges_[i].upper = upper;
		reset_flow();
	}
	Cap supply(int v) const { vertex(v); return supply_[v]; }
	const std::vector<Cap>& supplies() const { return supply_; }
	void set_supply(int v, Cap amount) { vertex(v); supply_[v] = amount; reset_flow(); }
	void add_supply(int v, Cap amount) {
		vertex(v);
		supply_[v] = Bounds::value(Wide(supply_[v]) + Wide(amount));
		reset_flow();
	}
	void reset_supply() { std::fill(supply_.begin(), supply_.end(), Cap(0)); reset_flow(); }
	void reset_flow() { saved_edges_ = -1; exhausted_source_ = -1; }
	void clear() {
		edges_.clear();
		nonzero_lower_ = 0;
		residual_ = MaxFlow<Unsigned>();
		reset_supply();
	}
	std::optional<Result> solve() const {
		auto state = feasible(-1, -1, 0, 0);
		if (!state) return std::nullopt;
		return result(*state);
	}
	std::optional<Result> solve(int s, int t, Cap amount) const { return solve(s, t, amount, amount); }
	std::optional<Result> solve(int s, int t, Cap lower, Cap upper) const {
		validate(s, t, lower, upper);
		auto state = feasible(s, t, lower, upper);
		if (!state) return std::nullopt;
		return result(*state);
	}
	std::optional<Cap> flow(int s, int t, Cap limit = std::numeric_limits<Cap>::max()) {
		validate(s, t, Cap(0), limit);
		Cap value = 0;
		if (saved_edges_ != edge_count()) {
			if (saved_edges_ < 0) residual_ = MaxFlow<Unsigned>();
			auto state = saved_edges_ < 0 ? feasible(s, t, 0, limit) : feasible<true>(s, t, 0, limit);
			if (!state) return std::nullopt;
			value = state->value;
			residual_ = std::move(state->graph);
			saved_edges_ = edge_count();
		} else if (!limit || (exhausted_source_ == s && exhausted_sink_ == t)) return Cap(0);
		Unsigned sent = residual_.flow(s, t, Unsigned(limit - value));
		value += Cap(sent);
		if (value < limit) exhausted_source_ = s, exhausted_sink_ = t;
		else exhausted_source_ = -1;
		return value;
	}
	std::optional<Result> min_flow(int s, int t, Cap lower = 0, Cap upper = std::numeric_limits<Cap>::max()) const {
		return extreme_flow(s, t, lower, upper, false);
	}
	std::optional<Result> max_flow(int s, int t, Cap lower = 0, Cap upper = std::numeric_limits<Cap>::max()) const {
		return extreme_flow(s, t, lower, upper, true);
	}
	std::optional<std::pair<Cap, Cap>> flow_range(int s, int t, Cap lower = 0, Cap upper = std::numeric_limits<Cap>::max()) const {
		validate(s, t, lower, upper);
		auto state = feasible(s, t, lower, upper);
		if (!state) return std::nullopt;
		Unsigned back = state->graph.flow(t, s, Bounds::amount(Wide(state->value) - Wide(lower)));
		Cap minimum = Bounds::value(Wide(state->value) - Wide(back));
		Unsigned forward = state->graph.flow(s, t, Bounds::amount(Wide(upper) - Wide(minimum)));
		Cap maximum = Bounds::value(Wide(minimum) + Wide(forward));
		return std::pair<Cap, Cap>{minimum, maximum};
	}
};

#endif
