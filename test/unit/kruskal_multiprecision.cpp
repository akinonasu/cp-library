#include "graph/kruskal.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <cassert>

int main() {
	using boost::multiprecision::cpp_int;
	using boost::multiprecision::int256_t;
	Kruskal<__int128_t, cpp_int> wide(3);
	wide.add_edge(0, 1, __int128_t(1) << 126);
	wide.add_edge(1, 2, __int128_t(1) << 126);
	assert(wide.solve().cost == (cpp_int(1) << 127));
	Kruskal<cpp_int> graph(3);
	cpp_int x = cpp_int(1) << 300;
	graph.add_edge(0, 1, -2 * x);
	graph.add_edge(1, 2, x);
	graph.add_edge(0, 2, x);
	auto result = graph.solve();
	assert(result.cost == -x && result.edges == std::vector<int>({0, 1}));
	for (int sign : {-1, 1}) {
		Kruskal<int256_t> fixed(3);
		fixed.add_edge(0, 1, sign * std::numeric_limits<int256_t>::max());
		fixed.add_edge(1, 2, sign);
		bool caught = false;
		try { fixed.solve(); } catch (const std::overflow_error &) { caught = true; }
		assert(caught);
	}
}
