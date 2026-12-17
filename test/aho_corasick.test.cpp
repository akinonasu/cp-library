#define PROBLEM "https://judge.yosupo.jp/problem/aho_corasick"
#include "string/aho_corasick.hpp"
#include "components/fast_io_output_values.hpp"
#include <array>
#include <string_view>
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n;
	input.read(n);
	std::vector<char> storage;
	storage.reserve(1000000);
	std::vector<std::string_view> patterns;
	patterns.reserve(n);
	for (int i = 0; i < n; ++i) {
		auto s = input.token();
		auto offset = storage.size();
		storage.insert(storage.end(), s.begin(), s.end());
		patterns.emplace_back(storage.data() + offset, s.size());
	}
	const auto links = aho_corasick_links(patterns);
	output.println(links.parent.size());
	write_unsigned_records<2>(output, links.parent.size() - 1, [&](std::size_t i) {
		return std::array{links.parent[i + 1], links.suffix_link[i + 1]};
	});
	write_unsigned_values<unsigned>(output, n, [&](std::size_t i) { return links.terminal[i]; });
}
