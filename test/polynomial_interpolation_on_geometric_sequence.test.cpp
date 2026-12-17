#define PROBLEM "https://judge.yosupo.jp/problem/polynomial_interpolation_on_geometric_sequence"
#include "fps/interpolate_geometric.hpp"
#include "fixtures/fps_bulk_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, a = 0, r = 0;
	input.read(n), input.read(a), input.read(r);
	write_fps(output, interpolate_geometric(read_fps(input, n), a, r));
}
