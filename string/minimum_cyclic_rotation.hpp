#ifndef MINIMUM_CYCLIC_ROTATION_HPP
#define MINIMUM_CYCLIC_ROTATION_HPP

#include "../components/sequence_span.hpp"
#include <algorithm>

template<class Sequence>
int minimum_cyclic_rotation(const Sequence &sequence) {
	auto s = sequence_span_detail::view(sequence);
	unsigned n = unsigned(s.size()), i = 0, j = 1, k = 0;
	while (i < n && j < n && k < n) {
		const auto &a = s[i + k < n ? i + k : i + k - n];
		const auto &b = s[j + k < n ? j + k : j + k - n];
		if (a == b) {
			++k;
			continue;
		}
		if (sequence_span_detail::less(a, b)) {
			j += k + 1;
			if (i == j) ++j;
		} else {
			i += k + 1;
			if (i == j) ++i;
		}
		k = 0;
	}
	return int(std::min(i, j));
}

#endif
