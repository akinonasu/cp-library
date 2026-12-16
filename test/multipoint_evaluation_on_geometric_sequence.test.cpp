#define PROBLEM "https://judge.yosupo.jp/problem/multipoint_evaluation_on_geometric_sequence"
#include "fps/multipoint_eval_geometric.hpp"
#include "fixtures/fps_bulk_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0, a = 0, r = 0;
	input.read(n), input.read(m), input.read(a), input.read(r);
	write_fps(output, multipoint_eval_geometric(read_fps(input, n), a, r, m));
}
