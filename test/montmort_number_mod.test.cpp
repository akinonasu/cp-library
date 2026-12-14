#define PROBLEM "https://judge.yosupo.jp/problem/montmort_number_mod"
#include "../math/montmort_number.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int n, k; std::cin >> n >> k;
	const auto result = montmort_number(n, k);
	for (int i = 1; i < int(result.size()); ++i)
		std::cout << result[i] << (i + 1 == int(result.size()) ? '\n' : ' ');
}
