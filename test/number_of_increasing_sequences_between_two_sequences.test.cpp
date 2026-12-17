#define PROBLEM "https://judge.yosupo.jp/problem/number_of_increasing_sequences_between_two_sequences"
#include "../math/count_bounded_increasing_sequences.hpp"
#include "../components/fast_io.hpp"
#include <utility>

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n), in.read(m);
	std::vector<int> lower(n), upper(n);
	for (int &x : lower) in.read(x);
	for (int &x : upper) in.read(x);
	out.println(count_bounded_increasing_sequences(std::move(lower), std::move(upper)).val());
}
