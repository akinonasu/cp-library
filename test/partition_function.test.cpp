#define PROBLEM "https://judge.yosupo.jp/problem/partition_function"
#include "../math/partition_number.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int n; std::cin >> n;
	const auto result = partition_number(n);
	for (int i = 0; i < int(result.size()); ++i)
		std::cout << result[i].val() << (i + 1 == int(result.size()) ? '\n' : ' ');
}
