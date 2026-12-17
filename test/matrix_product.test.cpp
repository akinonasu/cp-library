#define PROBLEM "https://judge.yosupo.jp/problem/matrix_product"
#include "components/fast_io_residue_input.hpp"
#include "components/fast_io_residues.hpp"
#include "math/matrix_product.hpp"

#include <optional>

int main() {
#if CP_GCC_LINUX64
	std::optional<fast_io_detail::ResidueInput> input(std::in_place, stdin, 1u << 25);
	auto &in = *input;
#else
	FastInput in;
#endif
	FastOutput out;
	int n = 0, k = 0, m = 0;
	in.read(n); in.read(k); in.read(m);
#if CP_GCC_LINUX64
	if (matrix_detail::winograd::fits(n, k, m)) {
		matrix_detail::winograd::Product<unsigned> plan(n, k, m);
		auto a = plan.buffer(true);
		read_unsigned(in, a);
		plan.left(a.data());
		auto b = plan.buffer(false);
		read_unsigned(in, b);
		input.reset();
		plan.right(b.data());
		plan.multiply([&](int, std::span<const unsigned> row) { fast_io_detail::write_residues(out, row); });
		return 0;
	}
#endif
	auto read = [&](int h, int w) {
		Matrix<mint> a(h, w);
		std::vector<unsigned> values(std::size_t(h) * w);
		read_unsigned(in, values);
		for (std::size_t i = 0; i < values.size(); ++i) a.data()[i] = mint::raw(values[i]);
		return a;
	};
	auto a = read(n, k), b = read(k, m);
	auto c = matrix_product(a, b);
	for (int i = 0; i < n; ++i) fps_detail::write_coefficients(out, c.data() + std::size_t(i) * m, m);
}
