#define PROBLEM "https://judge.yosupo.jp/problem/sparse_matrix_det"
#include "../math/sparse_matrix_det.hpp"
#include "../math/mint.hpp"
#include "../components/fast_io_bulk.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, k = 0;
	in.read(n); in.read(k);
	std::vector<SparseMatrix<mint>::Triplet> values;
	values.reserve(k);
	read_unsigned_records<3>(in, k, [&](int i, int j, unsigned x) {
		values.emplace_back(i, j, mint::raw(x));
	});
	out.println(sparse_matrix_det(SparseMatrix<mint>(n, n, values)).val());
}
