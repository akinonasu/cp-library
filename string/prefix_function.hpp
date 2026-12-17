#ifndef PREFIX_FUNCTION_HPP
#define PREFIX_FUNCTION_HPP

#include "../components/sequence_span.hpp"
#include <algorithm>
#include <vector>

template<class Sequence>
std::vector<int> prefix_function(const Sequence &sequence) {
	auto s = sequence_span_detail::view(sequence);
	std::vector<int> pi(s.size());
	for (int i = 1, j = 0; i < int(s.size()); ++i) {
		while (j && !(s[j] == s[i])) j = pi[j - 1];
		if (s[j] == s[i]) ++j;
		pi[i] = j;
	}
	return pi;
}

template<class Sequence>
std::vector<int> borders(const Sequence &sequence) {
	auto pi = prefix_function(sequence);
	std::vector<int> result;
	if (!pi.empty()) for (int i = pi.back(); i; i = pi[i - 1]) result.push_back(i);
	std::reverse(result.begin(), result.end());
	return result;
}

template<class Sequence>
std::vector<int> periods(const Sequence &sequence) {
	auto pi = prefix_function(sequence);
	std::vector<int> result;
	for (int i = int(pi.size()); i; i = pi[i - 1]) result.push_back(int(pi.size()) - pi[i - 1]);
	return result;
}

template<class Sequence>
int minimum_period(const Sequence &sequence) {
	auto pi = prefix_function(sequence);
	return pi.empty() ? 0 : int(pi.size()) - pi.back();
}

#endif
