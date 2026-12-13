#define PROBLEM "https://judge.yosupo.jp/problem/number_of_subsequences"
#include "../math/count_distinct_subsequences.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int n; std::cin >> n;
	std::vector<int> a(n);
	for (auto &x : a) std::cin >> x;
	std::cout << count_distinct_subsequences(a).val() << '\n';
}
