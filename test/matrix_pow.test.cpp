#define PROBLEM "https://judge.yosupo.jp/problem/pow_of_matrix"
#include "components/fast_io_residue_input.hpp"
#include "components/fast_io_residues.hpp"
#include "math/matrix.hpp"
#include "math/modint.hpp"

int main() {
	fast_io_detail::ResidueInput in;
	FastOutput out;
	int n = 0;
	std::uint64_t k = 0;
	in.read(n); in.read(k);
	using T = StaticModint<998244353>;
	Matrix<T> a(n);
	{
		std::vector<unsigned> buf(std::size_t(n) * n);
		read_unsigned(in, buf);
		for (std::size_t i = 0; i < buf.size(); ++i) a.data()[i] = T::raw(buf[i]);
	}
	auto b = a.pow(k);
	std::vector<unsigned> values(n);
	for (int i = 0; i < n; ++i) {
		for (int j = 0; j < n; ++j) values[j] = b(i, j).val();
		fast_io_detail::write_residues(out, values);
	}
}
