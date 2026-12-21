#define PROBLEM "https://judge.yosupo.jp/problem/addition_of_hex_big_integers"
#include "math/bigint_add.hpp"
#include <cstdio>
#if defined(__linux__)
#include <sys/mman.h>
#include <sys/stat.h>
#endif

constexpr std::size_t capacity = 4 << 20;
#if defined(__linux__)
alignas(1 << 21)
#endif
static char output[capacity];

int main() {
	std::string_view input;
#if defined(__linux__)
	struct stat st;
	if (fstat(0, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
		void *p = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, 0, 0);
		if (p != MAP_FAILED) input = {static_cast<const char *>(p), std::size_t(st.st_size)};
	}
#endif
	if (input.empty()) {
		static char buffer[capacity];
		input = {buffer, std::fread(buffer, 1, sizeof buffer, stdin)};
	}
	while (!input.empty() && input.front() > ' ') input.remove_prefix(1);
	std::setbuf(stdout, nullptr);
	while (!input.empty()) {
		constexpr std::size_t chunk = 1 << 18;
		const auto newline = input.substr(0, 2 * chunk).find('\n', chunk);
		const auto length = newline == input.npos ? input.size() : newline + 1;
#if defined(__linux__)
		if (length >= 1 << 20) madvise(output, sizeof output, MADV_HUGEPAGE);
#endif
		const auto sums = bigint_add_hex_batch(input.substr(0, length), output);
		if (std::fwrite(sums.data(), 1, sums.size(), stdout) != sums.size()) return 1;
		input.remove_prefix(length);
	}
}
