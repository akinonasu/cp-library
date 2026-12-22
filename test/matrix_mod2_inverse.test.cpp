#define PROBLEM "https://judge.yosupo.jp/problem/inverse_matrix_mod_2"
#include "fixtures/matrix_mod2_packed_io.hpp"

#if CP_GCC_LINUX64
namespace {
int packed_inverse() {
	PackedInput input;
	int n = input.dimension();
	if (!n) return -1;
	matrix_mod2_detail::PackedInverse plan(n);
	alignas(1 << 21) static Word work[limit * (limit / 64)];
	madvise(work, sizeof(work), MADV_HUGEPAGE);
	if (!input.read(n, n, 512, 1, [&](int i, int j) { return plan.at(work, i, j * 8); })) return 1;
	input.close();
	if (!plan.run(work)) return std::puts("-1") < 0;
	return write_packed(n, n, plan.rows, plan.width, [&](int i, int) { return plan.at(work, i, 0); });
}
}
#endif

int main() {
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) {
		int result = packed_inverse();
		if (result >= 0) return result;
	}
#endif
	FastInput input;
	FastOutput output;
	int n = 0;
	input.read(n);
	auto inverse = read_matrix_mod2(input, n, n).inverse();
	if (inverse) write_matrix_mod2(output, *inverse);
	else output.println(-1);
}
