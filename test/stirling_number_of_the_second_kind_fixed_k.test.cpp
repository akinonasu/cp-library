#define PROBLEM "https://judge.yosupo.jp/problem/stirling_number_of_the_second_kind_fixed_k"
#include "math/stirling_number_second.hpp"
#include "components/fps_write.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n, k; input.read(n), input.read(k);
	const auto result = stirling_number_second_fixed_k(n, k);
	const auto start = std::min(result.size(), std::size_t(k));
	fps_detail::write_coefficients(output, result.data() + start, result.size() - start);
}
