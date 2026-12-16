#define PROBLEM "https://judge.yosupo.jp/problem/stirling_number_of_the_second_kind_small_p_large_n"
#include "../math/stirling_number_small_prime.hpp"
#include "../components/fast_io.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int t = 0, p = 0;
	in.read(t), in.read(p);
	StirlingNumberSmallPrime stirling(p);
	while (t--) {
		std::int64_t n = 0, k = 0;
		in.read(n), in.read(k);
		out.println(stirling.second(n, k));
	}
}
