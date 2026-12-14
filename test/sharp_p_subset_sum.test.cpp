#define PROBLEM "https://judge.yosupo.jp/problem/sharp_p_subset_sum"
#include "math/subset_sum_count.hpp"
#include "components/fps_write.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n, t; input.read(n), input.read(t);
	std::vector<int> a(n);
	for (auto &x : a) input.read(x);
	const auto result = subset_sum_count(a, t);
	fps_detail::write_coefficients(output, result.data() + 1, result.size() - 1);
}
