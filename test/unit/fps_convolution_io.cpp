#include "fps/convolution_io.hpp"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

static void require(bool ok) { if (!ok) std::abort(); }

int main() {
	std::mt19937 rng(810);
	constexpr unsigned mod = 998244353;
	std::string text;
	std::vector<unsigned> expected;
	std::vector<std::pair<int, int>> sizes;
	auto add = [&](int n, int m, int mode = 0) {
		sizes.emplace_back(n, m);
		std::vector<unsigned> a(n), b(m);
		for (auto *v : {&a, &b}) {
			for (auto &x : *v) x = mode == 1 ? mod - 1 : rng() % mod;
			if (mode == 2) v->front() = v->back() = 0;
			if (mode == 3) std::fill(v->begin() + 1, v->end() - 1, 0);
			for (auto x : *v) text += std::to_string(x) + (rng() % 8 ? " " : "\n\t");
		}
		const auto start = expected.size();
		if (n && m) expected.resize(start + n + m - 1);
		for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) {
			auto &x = expected[start + i + j];
			x = (x + 1ULL * a[i] * b[j]) % mod;
		}
	};
	add(0, 0);
	add(0, 5);
	add(8, 0);
	add(1, 7);
	add(2049, 2048);
	add(2049, 2049);
	add(3001, 2608);
	add(4096, 4096);
	add(4096, 4096, 1);
	add(4096, 117, 2);
	add(32768, 100);
	for (int n : {25599, 25600, 25601}) add(953, n - 952);
	add(28923, 953, 3);
	text += "42";
	FastInput input{std::string_view(text)};
	auto file = std::tmpfile();
	require(file != nullptr);
	{
		FastOutput output(file);
		for (auto [n, m] : sizes) convolution_io(input, output, n, m);
	}
	unsigned x = 0;
	require(input.read(x) && x == 42);
	std::rewind(file);
	{
		FastInput result(file);
		for (auto value : expected) require(result.read(x) && x == value);
		require(!result.read(x));
	}
	std::fclose(file);
}
