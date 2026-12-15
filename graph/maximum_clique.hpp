#ifndef CP_LIBRARY_MAXIMUM_CLIQUE_HPP
#define CP_LIBRARY_MAXIMUM_CLIQUE_HPP

#include "../components/clique_search.hpp"
#include <span>
#include <utility>
#include <vector>

[[nodiscard]] inline std::vector<int> maximum_clique(int n, std::span<const std::pair<int, int>> edges) {
	return clique_search_detail::solve(n, edges, false);
}

#endif
