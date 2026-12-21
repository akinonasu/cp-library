#define PROBLEM "https://judge.yosupo.jp/problem/division_of_big_integers"
#include "math/bigint.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	while (t--) {
		const auto left = input.token();
		if (left.size() <= 18) {
			std::uint64_t a = 0, b = 0;
			for (char c : left) a = a * 10 + (c - '0');
			const auto right = input.token();
			if (right.size() <= 18) {
				for (char c : right) b = b * 10 + (c - '0');
			} else b = UINT64_MAX;
			output.write(a / b);
			output.write(' ');
			output.println(a % b);
			continue;
		}
		BigInt a(left), b(input.token());
		auto [q, r] = divmod(a, b);
		output.write(q);
		output.write(' ');
		output.println(r);
	}
}
