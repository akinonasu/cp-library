#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_exponential_times_polynomial"
#include "../math/sum_of_exponential_times_polynomial.hpp"
#include <iostream>

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	int r, d; std::cin >> r >> d;
	long long n; std::cin >> n;
	std::cout << sum_of_exponential_times_polynomial(r, d, n).val() << '\n';
}
