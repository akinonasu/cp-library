#define PROBLEM "https://yukicoder.me/problems/no/3885"
#include "fps/compositional_power.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	std::uint64_t k = 0;
	in.read(n);
	in.read(k);
	fps f(n);
	for (auto &x : f) {
		unsigned v = 0;
		in.read(v);
		x = mint::raw(v);
	}
	auto [row, column] = compositional_power_with_column(f, k);
	for (const auto *values : {&row, &column})
		for (int i = 0; i < n; ++i) {
			out.write((*values)[i].val());
			out.write(i + 1 == n ? '\n' : ' ');
		}
}
