#ifndef CP_LIBRARY_BURNSIDE_HPP
#define CP_LIBRARY_BURNSIDE_HPP

#include "mint.hpp"
#include "../components/assert.hpp"
#include <iterator>

template <class T = mint, class Group, class Fixed>
[[nodiscard]] T burnside(const Group &group, Fixed fixed) {
	assert(std::size(group) != 0);
	T sum(0);
	for (const auto &element : group) sum += T(fixed(element));
	return sum / T(std::size(group));
}

#endif
