#define PROBLEM "https://judge.yosupo.jp/problem/static_range_mode_query"
#include "../data_structure/range_mode_query.hpp"
#include "../components/fast_io_bulk.hpp"

int main() {
	FastInput in;
	FastOutput out;
	std::uint32_t n = 0, q = 0;
	in.read(n), in.read(q);
	std::vector<std::uint32_t> values(n);
	read_unsigned(in, values);
	if (!q) return 0;
	RangeModeQuery modes(values);
	read_unsigned_records<2>(in, q, [&](std::uint32_t l, std::uint32_t r) {
		auto [value, count] = modes.query(l, r);
		out.write(value), out.write(' '), out.println(count);
	});
}
