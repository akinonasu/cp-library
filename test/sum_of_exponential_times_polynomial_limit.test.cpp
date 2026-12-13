#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_exponential_times_polynomial_limit"
#include "../math/sum_of_exponential_times_polynomial.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int r, d; std::cin >> r >> d;
	std::cout << sum_of_exponential_times_polynomial_limit(r, d).val() << '\n';
}
