#define PROBLEM "https://judge.yosupo.jp/problem/sharp_p_subset_sum"
#include "../math/subset_sum_count.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int n, t; std::cin >> n >> t;
	std::vector<int> a(n);
	for (auto &x : a) std::cin >> x;
	const auto result = subset_sum_count(a, t);
	for (int i = 1; i < int(result.size()); ++i)
		std::cout << result[i].val() << (i + 1 == int(result.size()) ? '\n' : ' ');
}
