#include "math/polya.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <set>
#include <vector>

int main() {
	const int fixed[] = {5, 1};
	assert(burnside<int>(fixed, [](int x) { return x; }) == 3);
	for (int n = 0; n <= 8; ++n) {
		std::vector<std::vector<int>> group;
		std::vector<int> p(n);
		std::iota(p.begin(), p.end(), 0);
		do {
			group.push_back(p);
			if (n) std::rotate(p.begin(), p.begin() + 1, p.end());
		} while (n && p[0]);
		PolyaEnumeration poly(group);
		for (int c = 0; c <= 3; ++c) {
			std::set<std::vector<int>> orbits;
			int size = 1;
			for (int i = 0; i < n; ++i) size *= c;
			for (int x = 0; x < size; ++x) {
				std::vector<int> a(n), best, current(n);
				int v = x;
				for (int &i : a) i = v % c, v /= c;
				best = a;
				for (const auto &perm : group) {
					for (int i = 0; i < n; ++i) current[i] = a[perm[i]];
					best = std::min(best, current);
				}
				orbits.insert(best);
			}
			assert(poly.count(c) == mint(orbits.size()));
			assert(poly.count<std::uint64_t>(c) == orbits.size());
			assert(poly.cycle_index(std::vector<mint>(n, c)) == mint(orbits.size()));
			auto from_fixed = burnside(group, [&](const auto &perm) {
				int count = 0;
				for (int x = 0; x < size; ++x) {
					std::vector<int> a(n);
					int v = x;
					for (int &i : a) i = v % c, v /= c;
					bool same = true;
					for (int i = 0; i < n; ++i) same &= a[i] == a[perm[i]];
					count += same;
				}
				return count;
			});
			assert(from_fixed == mint(orbits.size()));
			std::vector<mint> weights(n);
			for (int i = 1; i <= n; ++i)
				for (int k = 1; k <= c; ++k) weights[i - 1] += mint(k).pow(i);
			mint expected = 0;
			for (const auto &a : orbits) {
				mint value = 1;
				for (int i : a) value *= mint(i + 1);
				expected += value;
			}
			assert(poly.cycle_index(weights) == expected);
		}
	}
	std::vector<int> p{0, 1, 2, 3, 4};
	std::vector<std::vector<int>> permutations;
	do permutations.push_back(p); while (std::next_permutation(p.begin(), p.end()));
	assert(PolyaEnumeration(permutations).count(3) == 21);
}
