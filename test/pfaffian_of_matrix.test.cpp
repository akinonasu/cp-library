#define PROBLEM "https://judge.yosupo.jp/problem/pfaffian_of_matrix"
#include "../math/pfaffian.hpp"
#include "fixtures/matrix_light_io.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	out.println(pfaffian(read_light_matrix(in, 2 * n, 2 * n)).val());
}
