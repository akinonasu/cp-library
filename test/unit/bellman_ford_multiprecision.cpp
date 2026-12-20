#include "graph/bellman_ford.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <cassert>

int main() {
	using T = boost::multiprecision::int256_t;
	T x = T(1) << 200;
	std::vector<DirectedCSR<T>::Edge> edges{{0, 3, -x}, {3, 2, x - 1}, {2, 1, -x}, {1, 2, x}};
	DirectedCSR<T> graph(5, edges);
	for (auto result : {bellman_ford<T>(graph, 0), goldberg_radzik<T>(graph, 0)}) {
		assert(!result.has_negative_cycle() && !result.reachable(4));
		assert(result.distance[1] == -x - 1 && result.distance[2] == -1);
		assert(result.path(1) == std::vector<int>({0, 3, 2, 1}));
	}
	edges.back().weight -= 1;
	graph.build(5, edges);
	assert(bellman_ford<T>(graph, 0).has_negative_cycle());
	assert(goldberg_radzik<T>(graph, 0).has_negative_cycle());
	T limit = std::numeric_limits<T>::max();
	for (auto [a, b] : std::vector<std::pair<T, T>>{{limit - 1, 1}, {limit - 1, 2}, {-limit, -1}}) {
		std::vector<std::vector<std::pair<int, T>>> path{{{1, a}}, {{2, b}}, {}};
		bool caught = false;
		try { (void)bellman_ford<T>(path, 0); } catch (const std::overflow_error &) { caught = true; }
		assert(caught);
	}
}
