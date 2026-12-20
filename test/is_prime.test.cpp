#define PROBLEM "https://judge.yosupo.jp/problem/primality_test"
#include "math/is_prime_batch.hpp"
#include "components/fast_io_u64.hpp"
#include <cstring>

int main() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	int q = 0;
	input.read(q);
	constexpr int block = 8192;
	std::uint64_t values[block];
	char text[4 * block];
	while (q > 0) {
		int size = std::min(q, block);
		std::span<std::uint64_t> a(values, size);
		fast_io_detail::read_u64(input, a);
		int length = 0;
		for (auto prime : is_prime_batch(a)) {
			std::memcpy(text + length, prime ? "Yes\n" : "No\n", 4);
			length += 3 + prime;
		}
		output.write(std::string_view(text, length));
		q -= size;
	}
}
