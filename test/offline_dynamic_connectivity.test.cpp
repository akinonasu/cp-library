#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_graph_vertex_add_component_sum"
#include "graph/offline_dynamic_connectivity.hpp"
#include "components/fast_io_bulk.hpp"
#include <cstdint>
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	std::vector<std::int64_t> sum;
	sum.reserve(n);
	read_unsigned_blocks(input, n, [&](const std::uint32_t *block, std::size_t count) {
		sum.insert(sum.end(), block, block + count);
	});
	OfflineDynamicConnectivity graph(n);
	graph.reserve(q, q);
	struct Query { int vertex, delta; };
	std::vector<Query> queries;
	queries.reserve(q);
	for (int i = 0; i < q; ++i) {
		int type = 0, u = 0, v = -1;
		input.read(type), input.read(u);
		if (type < 3) input.read(v);
		if (type == 0) graph.link(u, v);
		else if (type == 1) graph.cut(u, v);
		else {
			if (type == 3) graph.query();
			queries.push_back({u, v});
		}
	}
	std::vector<int> parent(n, -1);
	auto next = queries.begin();
	graph.run([&](int root, int child) {
		parent[child] = root, sum[root] += sum[child];
	}, [&](int root, int child) {
		sum[root] -= sum[child], parent[child] = -1;
	}, [&](int, const RollbackUnionFind &uf) {
		while (next->delta != -1) {
			for (int v = next->vertex; v != -1; v = parent[v]) sum[v] += next->delta;
			++next;
		}
		output.println(sum[uf.leader(next->vertex)]);
		++next;
	});
}
