#ifndef CP_MATH_SINGLE_SUBSET_SUM_COUNT_HPP
#define CP_MATH_SINGLE_SUBSET_SUM_COUNT_HPP

#include "subset_sum_count.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <numeric>
#include <vector>

[[nodiscard]] inline mint single_subset_sum_count(const std::vector<int> &a, long long target) {
	if (target < 0) return 0;
	long long sum = 0;
	mint scale = 1;
	for (int x : a) {
		assert(x >= 0);
		sum += x;
		if (!x) scale += scale;
	}
	if (target > sum) return 0;
	target = std::min(target, sum - target);
	if (!target) return scale;
	int g = 0;
	for (int x : a) if (x <= target) g = std::gcd(g, x);
	if (!g || target % g) return 0;
	assert(target / g < (1 << 22));
	if (g == 1) return subset_sum_count(a, int(target)).back();
	std::vector<int> reduced;
	for (int x : a) if (x && x <= target) reduced.push_back(x / g);
	return scale * subset_sum_count(reduced, int(target / g)).back();
}

#endif
