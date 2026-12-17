#define PROBLEM "https://judge.yosupo.jp/problem/hafnian_of_matrix"
#include "../math/hafnian.hpp"
#include "math/matrix_light.hpp"
#include "math/mint.hpp"
#include <cstdio>

int main() {
	int n;
	if (std::scanf("%d", &n) != 1) return 0;
	Matrix<mint> a(n);
	for (int i = 0; i < n * n; ++i) {
		unsigned x;
		if (std::scanf("%u", &x) != 1) return 0;
		a.data()[i] = mint::raw(x);
	}
	std::printf("%u\n", hafnian(a).val());
}
