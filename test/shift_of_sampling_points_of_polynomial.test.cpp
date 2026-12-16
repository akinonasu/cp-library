#define PROBLEM "https://judge.yosupo.jp/problem/shift_of_sampling_points_of_polynomial"
#include "fps/shift_of_sampling_points.hpp"
#include "test/fixtures/fps_bulk_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0, c = 0;
	input.read(n), input.read(m), input.read(c);
	write_fps(output, shift_of_sampling_points(read_fps(input, n), c, m));
}
