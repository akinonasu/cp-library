#define PROBLEM "https://judge.yosupo.jp/problem/stirling_number_of_the_first_kind"
#include "math/stirling_number_first.hpp"
#include "components/fps_write.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n; input.read(n);
	const auto result = stirling_number_first(n);
	fps_detail::write_coefficients(output, result.data(), result.size());
}
