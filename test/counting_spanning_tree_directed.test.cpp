#define PROBLEM "https://judge.yosupo.jp/problem/counting_spanning_tree_directed"
#include "../graph/matrix_tree.hpp"
#include "../components/fast_io_bulk.hpp"
#include <utility>

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0, root = 0;
	in.read(n), in.read(m), in.read(root);
	MatrixTree tree(n);
	read_unsigned_records<2>(in, m, [&](int u, int v) { tree.add_directed_edge(u, v); });
	out.println(std::move(tree).count(root).val());
}
