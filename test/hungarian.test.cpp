#define PROBLEM "https://judge.yosupo.jp/problem/assignment"
#include "../graph/hungarian.hpp"
#include "../components/fast_io_bulk.hpp"
#include <cstdint>
#include <vector>

int main() {
	FastInput in;
	FastOutput out;
	int n;
	in.read(n);
	std::vector<std::int32_t> a;
	const auto count = std::size_t(n) * n;
	a.reserve(count);
	read_signed_blocks(in, count, [&](const std::int32_t *values, std::size_t size) {
		a.insert(a.end(), values, values + size);
	});
	Hungarian res(n, n, a.data());
	out.write(res.cost);
	out.write('\n');
	for (int i = 0; i < n; ++i) {
		if (i) out.write(' ');
		out.write(res.row_to_col[i]);
	}
	out.write('\n');
}
