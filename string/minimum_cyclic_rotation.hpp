#ifndef MINIMUM_CYCLIC_ROTATION_HPP
#define MINIMUM_CYCLIC_ROTATION_HPP

#include "../components/sequence_span.hpp"
#include <algorithm>

template<class Sequence>
[[gnu::always_inline]] inline int minimum_cyclic_rotation(const Sequence &sequence) {
	auto s = sequence_span_detail::view(sequence);
	unsigned n = unsigned(s.size()), i = 0, j = 2;
	if (n <= 2) return n == 2 && sequence_span_detail::less(s[1], s[0]);
	if (!sequence_span_detail::less(s[0], s[1])) {
		i = !(s[0] == s[1]);
		while (j < n && s[i] == s[j]) ++j;
		if (j == n) return int(i);
		if (sequence_span_detail::less(s[j], s[i])) i = j;
		++j;
	}
	while (j < n) {
		if (sequence_span_detail::less(s[i], s[j])) {
			++j;
			continue;
		}
		if (!(s[i] == s[j])) {
			i = j++;
			continue;
		}
		unsigned a = i + 1, b = j + 1;
		while (b < n && s[a] == s[b]) ++a, ++b;
		if (b == n) {
			b = 0;
			while (a < n && s[a] == s[b]) ++a, ++b;
			if (a == n || sequence_span_detail::less(s[a], s[b])) break;
		} else if (sequence_span_detail::less(s[a], s[b])) {
			j = b + 1;
			continue;
		}
		i = j;
		j = std::max(a, j) + 1;
	}
	return int(i);
}

#endif
