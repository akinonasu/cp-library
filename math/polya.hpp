#ifndef CP_LIBRARY_POLYA_HPP
#define CP_LIBRARY_POLYA_HPP

#include "burnside.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

class PolyaEnumeration {
	using Term = std::vector<std::pair<int, int>>;
	std::vector<Term> terms;
	std::vector<std::size_t> frequency;

public:
	explicit PolyaEnumeration(const std::vector<std::vector<int>> &group) {
		assert(!group.empty() && group.front().size() < std::size_t(std::numeric_limits<int>::max()));
		const int n = int(group.front().size());
		terms.reserve(group.size());
		frequency.resize(n + 1);
		std::vector<unsigned char> seen(n);
		std::vector<int> multiplicity(n + 1);
		for (const auto &p : group) {
			assert(p.size() == std::size_t(n));
			std::fill(seen.begin(), seen.end(), 0);
			int cycles = 0;
			for (int i = 0; i < n; ++i) {
				if (seen[i]) continue;
				int len = 0, j = i;
				do {
					assert(0 <= j && j < n && !seen[j]);
					seen[j] = 1;
					++len;
					j = p[j];
				} while (j != i);
				++multiplicity[len];
				++cycles;
			}
			++frequency[cycles];
			auto &term = terms.emplace_back();
			for (int i = 1; i <= n; ++i) {
				if (multiplicity[i]) term.emplace_back(i, multiplicity[i]);
				multiplicity[i] = 0;
			}
		}
	}

	template <class T = mint>
	[[nodiscard]] T count(std::uint64_t colors) const {
		T sum(0), c(colors);
		for (std::size_t i = frequency.size(); i-- > 0;) sum = sum * c + T(frequency[i]);
		return sum / T(terms.size());
	}

	template <class T>
	[[nodiscard]] T cycle_index(const std::vector<T> &weights) const {
		assert(weights.size() == frequency.size() - 1);
		return burnside<T>(terms, [&](const Term &term) {
			T value(1);
			for (auto [length, count] : term) {
				T x = weights[length - 1];
				for (;;) {
					if (count & 1) value *= x;
					count >>= 1;
					if (!count) break;
					x *= x;
				}
			}
			return value;
		});
	}
};

#endif
