#define PROBLEM "https://judge.yosupo.jp/problem/number_of_substrings"
#include "string/distinct_substrings.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	output.println(distinct_substrings(input.token()));
}
