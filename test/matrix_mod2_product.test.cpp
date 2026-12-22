#define PROBLEM "https://judge.yosupo.jp/problem/matrix_product_mod_2"
#include "fixtures/matrix_mod2_packed_io.hpp"

#if CP_GCC_LINUX64
namespace {
int packed_product() {
	PackedInput input;
	int n = input.dimension(), k = input.dimension(), m = input.dimension();
	if (!n || !k || !m) return -1;
	matrix_mod2_detail::PackedProduct plan(n, k, m);
	alignas(1 << 21) static Word work[(3 * limit + 16) * (limit / 64)];
	assert(plan.storage() <= int(std::size(work)));
	madvise(work, sizeof(work), MADV_HUGEPAGE);
	if (!input.read(n, k, plan.inner * 64, plan.pitch, [&](int i, int j) { return plan.left(work, i, j); })) return 1;
	if (!input.read(k, m, plan.width * 64, 1, [&](int i, int j) { return plan.right(work, i, j); })) return 1;
	input.close();
	plan.run(work);
	return write_packed(n, m, plan.rows, plan.width, [&](int i, int j) { return plan.output(work, i, j); });
}
}
#endif

int main() {
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) {
		int result = packed_product();
		if (result >= 0) return result;
	}
#endif
	FastInput input;
	FastOutput output;
	int n = 0, m = 0, k = 0;
	input.read(n); input.read(m); input.read(k);
	auto a = read_matrix_mod2(input, n, m);
	auto b = read_matrix_mod2(input, m, k);
	write_matrix_mod2(output, a * b);
}
