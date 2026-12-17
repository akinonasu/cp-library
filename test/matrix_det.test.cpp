#define PROBLEM "https://judge.yosupo.jp/problem/matrix_det"
#include "components/fast_io_residue_input.hpp"
#include "math/matrix.hpp"
#include "math/mint.hpp"

int main() {
	fast_io_detail::ResidueInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	std::vector<unsigned> a(std::size_t(n) * n);
	read_unsigned(in, a);
	if (n < 32) {
		Matrix<mint> b(n);
		for (std::size_t i = 0; i < a.size(); ++i) b.data()[i] = mint::raw(a[i]);
		out.println(b.det().val());
		return 0;
	}
	using Ops = matrix_detail::ModularField<mint>;
	auto r = matrix_detail::ModularElimination<Ops>::run(a, n, n, n, false);
	out.println(int(r.pivots.size()) == n ? r.determinant : 0u);
}
