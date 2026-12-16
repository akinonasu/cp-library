#ifndef STRING_KMP_HPP
#define STRING_KMP_HPP

#include "prefix_function.hpp"
#include <numeric>
#include <vector>

template<class Text, class Pattern>
std::vector<int> kmp_search(const Text &text, const Pattern &pattern) {
	auto s = sequence_span_detail::view(text);
	auto p = sequence_span_detail::view(pattern);
	int n = int(s.size()), m = int(p.size());
	if (!m) {
		std::vector<int> result(s.size() + 1);
		std::iota(result.begin(), result.end(), std::size_t(0));
		return result;
	}
	if (m > n) return {};
	std::vector<int> result;
	if (m == 1) {
		for (int i = 0; i < n; ++i) if (p[0] == s[i]) result.push_back(i);
		return result;
	}
	auto pi = prefix_function(p);
	for (int i = 0, j = 0; i < n; ++i) {
		while (j && !(p[j] == s[i])) j = pi[j - 1];
		if (p[j] == s[i]) ++j;
		if (j == m) {
			result.push_back(i + 1 - m);
			j = pi[m - 1];
		}
	}
	return result;
}

#endif
