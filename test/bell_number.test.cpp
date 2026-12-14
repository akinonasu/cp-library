#define PROBLEM "https://judge.yosupo.jp/problem/bell_number"
#include "math/bell_number.hpp"
#include "components/fps_write.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n; input.read(n);
	const auto result = bell_number(n);
	fps_detail::write_coefficients(output, result.data(), result.size());
}
