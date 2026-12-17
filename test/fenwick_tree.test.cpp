#define PROBLEM "https://judge.yosupo.jp/problem/point_add_range_sum"
#include "data_structure/fenwick_tree.hpp"
#include "components/fast_io_bulk.hpp"
#include <algorithm>

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, q = 0;
	in.read(n), in.read(q);
	std::vector<long long> a(n);
	std::size_t position = 0;
	read_unsigned_blocks(in, n, [&](const std::uint32_t *block, std::size_t count) {
		for (std::size_t i = 0; i < count; ++i) a[position++] = block[i];
	});
	FenwickTree<long long, true, true> tree(a);
	constexpr int batch = 4096, ahead = 12;
	std::uint32_t queries[3 * batch];
	while (q) {
		int count = std::min(q, batch);
		read_unsigned(in, {queries, 3 * std::size_t(count)});
		for (int i = 0; i < count; ++i) {
			if (i + ahead < count) {
				auto *p = queries + 3 * (i + ahead);
				tree.prefetch(p[1]);
				tree.prefetch(p[1] ^ ((p[1] ^ p[2]) & (0u - p[0])));
			}
			auto *p = queries + 3 * i;
			if (!p[0]) tree.add(p[1], p[2]);
			else out.println(tree.sum(p[1], p[2]));
		}
		q -= count;
	}
}
