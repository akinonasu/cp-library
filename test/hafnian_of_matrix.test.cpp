#define PROBLEM "https://judge.yosupo.jp/problem/hafnian_of_matrix"
#include "../math/hafnian.hpp"
#include "fixtures/matrix_light_io.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	out.println(hafnian(read_light_matrix(in, n, n)).val());
}
