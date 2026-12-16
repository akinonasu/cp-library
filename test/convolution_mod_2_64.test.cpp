#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod_2_64"
#include "../convolution/convolution_mod_2_64.hpp"
#include "../components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n);
	input.read(m);
	std::vector<std::uint64_t> a(n), b(m);
	for (auto &v : a) input.read(v);
	for (auto &v : b) input.read(v);
	auto result = convolution_mod_2_64(a, b);
	for (std::size_t i = 0; i < result.size(); ++i) {
		output.write(result[i]);
		output.write(i + 1 == result.size() ? '\n' : ' ');
	}
}
