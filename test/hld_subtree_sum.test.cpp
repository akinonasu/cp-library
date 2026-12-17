#define PROBLEM "https://judge.yosupo.jp/problem/vertex_add_subtree_sum"
#include "../data_structure/fenwick_tree.hpp"
#include "../tree/subtree_index.hpp"
#include "components/fast_io_bulk.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n, q;
	input.read(n), input.read(q);
	std::vector<std::uint32_t> a(n);
	read_unsigned(input, a);
	std::vector<int> parents(n, -1);
	std::size_t offset = 1;
	read_unsigned_blocks(input, n - 1, [&](const std::uint32_t *values, std::size_t count) {
		for (std::size_t i = 0; i < count; ++i) parents[offset++] = values[i];
	});
	SubtreeIndex tree;
	tree.build_from_parents(std::move(parents));

	std::vector<long long> ordered(n);
	for (int v = 0; v < n; ++v) ordered[v] = a[tree.order[v]];
	FenwickTree<long long, true, true> seg(ordered);
	constexpr std::size_t batch = 1 << 13, ahead = 12;
	std::uint32_t queries[batch + 2];
	struct Operation { unsigned type, l, x; };
	Operation ops[batch / 2];
	while (q) {
		const auto count = std::min(batch, 2 * std::size_t(q));
		read_unsigned(input, {queries, count});
		std::size_t used = 0;
		for (std::size_t i = 0; i < count;) {
			unsigned type = queries[i];
			auto end = i + 2 + !type;
			if (end > count) read_unsigned(input, {queries + count, end - count});
			unsigned v = queries[i + 1];
			ops[used++] = {type, unsigned(tree.in[v]), type ? unsigned(tree.out[v]) : queries[i + 2]};
			i = end;
		}
		for (std::size_t i = 0; i < used; ++i) {
			if (i + ahead < used) {
				auto [type, l, x] = ops[i + ahead];
				seg.prefetch(l);
				seg.prefetch(l ^ ((l ^ x) & (0u - type)));
			}
			auto [type, l, x] = ops[i];
			if (!type) seg.add(l, x);
			else output.println(seg.sum(l, x));
		}
		q -= int(used);
	}
}
