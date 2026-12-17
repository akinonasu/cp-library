#define PROBLEM "https://judge.yosupo.jp/problem/counting_squarefrees"
#include "math/squarefree_count.hpp"
#include <charconv>
#include <cstdio>

int main() {
	std::uint64_t n = 0;
	int c;
	do c = std::getchar(); while (c != EOF && c <= ' ');
	for (; '0' <= c && c <= '9'; c = std::getchar()) n = n * 10 + (c - '0');
	char buf[21];
	const auto end = std::to_chars(buf, buf + 20, squarefree_count(n)).ptr;
	*end = '\n';
	std::fwrite(buf, 1, end + 1 - buf, stdout);
}
