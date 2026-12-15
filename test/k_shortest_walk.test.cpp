#define PROBLEM "https://judge.yosupo.jp/problem/k_shortest_walk"
#include "../graph/k_shortest_walk.hpp"
#include "../components/directed_csr.hpp"
#include "../components/fast_io_bulk.hpp"
#include <cstdint>

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0, s = 0, t = 0, k = 0;
	in.read(n), in.read(m), in.read(s), in.read(t), in.read(k);
	using Graph = DirectedCSR<std::uint32_t>;
	Graph graph(n, m, [&](auto emit) {
		read_unsigned_records<3>(in, m, [&](std::uint32_t from, std::uint32_t to, std::uint32_t weight) {
			emit(Graph::Edge{int(from), int(to), weight});
		});
	});
	const auto answer = k_shortest_walk(graph, s, t, k);
	for (int i = 0; i < k; ++i) out.println(i < int(answer.size()) ? answer[i] : -1);
}
