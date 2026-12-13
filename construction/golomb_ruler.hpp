#ifndef GOLOMB_RULER_HPP
#define GOLOMB_RULER_HPP

#include <optional>
#include "sidon_sequence.hpp"
#include <vector>

[[nodiscard]] inline std::optional<std::vector<unsigned long long>> golomb_ruler(int n) {
	return sidon_sequence(n);
}

#endif
