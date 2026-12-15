#define PROBLEM "https://judge.yosupo.jp/problem/persistent_unionfind"
#include "data_structure/persistent_union_find.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	OfflinePersistentUnionFind uf(n);
	uf.reserve(q);
	read_signed_records<4>(input, q, [&](int type, int k, int a, int b) {
		if (type == 0) uf.merge(k + 1, a, b);
		else uf.query_same(k + 1, a, b);
	});
	for (int answer : uf.solve()) output.println(bool(answer));
}
