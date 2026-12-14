#define PROBLEM "https://judge.yosupo.jp/problem/partition_function"
#include "math/partition_number.hpp"
#include "components/fps_write.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n; input.read(n);
	const auto result = partition_number(n);
	fps_detail::write_coefficients(output, result.data(), result.size());
}
