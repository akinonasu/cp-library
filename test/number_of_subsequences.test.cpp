#define PROBLEM "https://judge.yosupo.jp/problem/number_of_subsequences"
#include "../math/count_distinct_subsequences.hpp"
#include "../components/fast_io_bulk.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	std::vector<std::uint32_t> a(n);
	read_unsigned(in, a);
	out.println(count_distinct_subsequences(a).val());
}
