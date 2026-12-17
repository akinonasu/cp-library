#include "math/sparse_matrix_det.hpp"
#include "math/matrix_light.hpp"
#include "math/mint.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <random>
#include <vector>

void check_csr() {
	std::mt19937 rng(379);
	assert(SparseMatrix<int>().empty());
	assert(!SparseMatrix<int>(3).empty());
	for (int n = 0; n < 12; ++n) for (int m = 0; m < 12; ++m) {
		Matrix<int> a(n, m);
		std::vector<SparseMatrix<int>::Triplet> values;
		for (int k = 0; k < 2 * n * m; ++k) {
			int i = rng() % n, j = rng() % m, x = int(rng() % 5) - 2;
			values.emplace_back(i, j, x);
			a[i][j] += x;
		}
		SparseMatrix<int> b(n, m, values);
		auto c = b.transpose();
		assert(b.rows() == n && b.cols() == m && b.empty() == (n == 0 || m == 0));
		assert(c.rows() == m && c.cols() == n && c.nnz() == b.nnz());
		int nnz = 0;
		for (int i = 0; i < n; ++i) {
			int last = -1;
			for (const auto &[j, x] : b[i]) {
				assert(j > last && x && a[i][j] == x);
				last = j;
			}
			for (int j = 0; j < m; ++j) {
				assert(b(i, j) == a[i][j] && c(j, i) == a[i][j]);
				nnz += a[i][j] != 0;
			}
		}
		assert(nnz == b.nnz());
		std::vector<int> x(m);
		for (int &v : x) v = int(rng() % 7) - 3;
		assert(b * x == a * x);
		assert(c.multiply_transpose(x) == a * x);
	}
}

template <class T>
void check_det() {
	std::mt19937 rng(985);
	for (int n = 0; n < 24; ++n) for (int t = 0; t < 36; ++t) {
		std::vector<typename SparseMatrix<T>::Triplet> values;
		Matrix<T> a(n);
		for (int k = 0; k < n * (t % 7); ++k) {
			int i = rng() % n, j = rng() % n;
			T x = rng();
			a[i][j] += x;
			values.emplace_back(i, j, x);
		}
		if (t & 1) for (int i = 0; i < n; ++i) {
			a[i][i] += T(1);
			values.emplace_back(i, i, 1);
		}
		SparseMatrix<T> b(n, n, values);
		T expected = a.det();
		assert(sparse_matrix_det(b, t) == expected);
		auto result = try_sparse_matrix_det(b, rng());
		if (result) assert(*result == expected);
	}
}

void check_fallback() {
	using F = StaticModint<2>;
	std::vector<SparseMatrix<F>::Triplet> values;
	for (int k : {0, 3}) for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
		if (!i || !j || i == j) values.emplace_back(k + i, k + j, 1);
	SparseMatrix<F> repeated(6, 6, values);
	assert(!try_sparse_matrix_det(repeated));
	assert(sparse_matrix_det(repeated) == F(1));
	SparseMatrix<mint> singular(2, 2, { {0, 0, 1}, {0, 1, 2}, {1, 0, 3}, {1, 1, 6} });
	assert(sparse_matrix_det(singular) == mint(0));
}

int main() {
	check_fallback();
	check_csr();
	check_det<mint>();
	check_det<StaticModint<2>>();
	check_det<StaticModint<97>>();
	DynamicModint<90>::set_mod(11);
	check_det<DynamicModint<90>>();
	SparseMatrix<mint> a(3, 3, { {0, 2, 2}, {1, 0, 3}, {2, 1, 4}, {0, 0, 5}, {0, 0, -5} });
	assert(sparse_matrix_det(a) == mint(24));
	assert(try_sparse_matrix_det(a) == mint(24));
	assert(sparse_matrix_det(SparseMatrix<mint>(100000)) == mint(0));
}
