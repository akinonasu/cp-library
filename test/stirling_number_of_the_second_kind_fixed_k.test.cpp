#define PROBLEM "https://judge.yosupo.jp/problem/stirling_number_of_the_second_kind_fixed_k"
#include "../math/stirling_number_second.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int n, k; std::cin >> n >> k;
	const auto result = stirling_number_second_fixed_k(n, k);
	for (int i = k; i < int(result.size()); ++i)
		std::cout << result[i].val() << (i + 1 == int(result.size()) ? '\n' : ' ');
}
