#ifndef CP_LIBRARY_MAXIMUM_INDEPENDENT_SET_HPP
#define CP_LIBRARY_MAXIMUM_INDEPENDENT_SET_HPP

#include "../components/clique_search.hpp"
#include <span>
#include <utility>
#include <vector>

[[nodiscard]] inline std::vector<int> maximum_independent_set(int n, std::span<const std::pair<int, int>> edges) {
	return clique_search_detail::solve(n, edges, true);
}

#endif
