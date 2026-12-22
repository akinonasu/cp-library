#define PROBLEM "https://judge.yosupo.jp/problem/inverse_matrix"
#include "fixtures/matrix_common.hpp"
#include "components/fast_io_residues.hpp"
#include "math/matrix_inverse.hpp"

#if CP_GCC_LINUX64
[[gnu::target("avx2")]] void write_inverse(FastOutput& out, const Matrix<mint>& a) {
	int n = a.rows();
	alignas(32) unsigned row[1024];
	for (int i = 0; i < n; ++i) {
		int j = 0;
		const mint* p = a.data() + i * n;
		for (; j + 8 <= n; j += 8) {
			__m256i x;
			std::memcpy(&x, p + j, 32);
			_mm256_store_si256(reinterpret_cast<__m256i*>(row + j), fps_detail::io_values(x));
		}
		for (; j < n; ++j) row[j] = p[j].val();
		fast_io_detail::write_fields<1024>(out, {row, std::size_t(n)});
	}
}
#endif

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	auto inverse = matrix_inverse(read_matrix(in, n, n));
	if (!inverse) out.println(-1);
#if CP_GCC_LINUX64
	else if (n <= 1024 && __builtin_cpu_supports("avx2")) write_inverse(out, *inverse);
#endif
	else write_matrix(out, *inverse);
}
