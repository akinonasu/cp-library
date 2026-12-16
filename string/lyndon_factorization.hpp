#ifndef LYNDON_FACTORIZATION_HPP
#define LYNDON_FACTORIZATION_HPP

#include "../components/sequence_compare.hpp"
#include "../components/sequence_span.hpp"
#include <vector>

template<class Sequence>
std::vector<int> lyndon_factorization(const Sequence &sequence) {
	auto s = sequence_span_detail::view(sequence);
	int n = int(s.size());
	std::vector<int> result{0};
	for (int i = 0; i < n;) {
		int j = i + 1, k = i;
		while (j < n) {
			if (s[k] == s[j]) {
				int same = 1 + sequence_compare_detail::prefix(s.data() + k + 1, s.data() + j + 1, n - j - 1);
				k += same, j += same;
			} else if (sequence_span_detail::less(s[k], s[j])) {
				k = i;
				++j;
			} else break;
		}
		int step = j - k;
		do {
			i += step;
			result.push_back(i);
		} while (i <= k);
	}
	return result;
}

#endif
