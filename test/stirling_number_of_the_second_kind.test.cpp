#define PROBLEM "https://judge.yosupo.jp/problem/stirling_number_of_the_second_kind"
#include "../math/stirling_number_second.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int n; std::cin >> n;
	const auto result = stirling_number_second(n);
	for (int i = 0; i < int(result.size()); ++i)
		std::cout << result[i].val() << (i + 1 == int(result.size()) ? '\n' : ' ');
}
