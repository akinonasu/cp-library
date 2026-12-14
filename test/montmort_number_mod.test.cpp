#define PROBLEM "https://judge.yosupo.jp/problem/montmort_number_mod"
#include "../math/montmort_number.hpp"
#include "../components/fast_io.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, k = 0;
	in.read(n);
	in.read(k);
	const auto result = montmort_number(n, k);
	for (std::size_t i = 1; i < result.size(); ++i) {
		out.write(std::uint32_t(result[i]));
		out.write(i + 1 == result.size() ? '\n' : ' ');
	}
}
