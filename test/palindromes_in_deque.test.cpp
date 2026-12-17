#define PROBLEM "https://judge.yosupo.jp/problem/palindromes_in_deque"
#include "components/fast_io.hpp"
#include "string/double_ended_eertree.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int q = 0;
	input.read(q);
	DoubleEndedEertree tree;
	tree.reserve(q);
	while (q--) {
		int type = input.token()[0] - '0';
		if (type == 0) tree.push_front(input.token()[0]);
		else if (type == 1) tree.push_back(input.token()[0]);
		else if (type == 2) tree.pop_front();
		else tree.pop_back();
		output.write(unsigned(tree.distinct_count()));
		output.write(' ');
		output.write(unsigned(tree.longest_prefix()));
		output.write(' ');
		output.println(unsigned(tree.longest_suffix()));
	}
}
