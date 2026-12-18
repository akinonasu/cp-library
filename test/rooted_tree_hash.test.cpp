#define PROBLEM "https://judge.yosupo.jp/problem/rooted_tree_isomorphism_classification"
#include "tree/rooted_tree_hash.hpp"
#include "components/fast_io_bulk.hpp"
#include <cerrno>
#include <charconv>
#include <cstdio>

int solve(FastInput &input, char (&buffer)[8192]) {
	int n = 0;
	input.read(n);
	std::vector<int> parents(n, -1);
	int vertex = 1;
	read_unsigned_records<1>(input, n - 1, [&](unsigned p) { parents[vertex++] = p; });
	RootedTreeHash tree;
	tree.build_parents(parents);
	auto answer = tree.classify();
	int count = *std::max_element(answer.begin(), answer.end()) + 1;
	char *end = buffer;
	auto flush = [&] {
		for (char *p = buffer; p != end;) {
#if defined(__linux__)
			const auto written = write(STDOUT_FILENO, p, end - p);
			if (written < 0 && errno == EINTR) continue;
#else
			const auto written = std::fwrite(p, 1, end - p, stdout);
#endif
			if (written <= 0) return false;
			p += written;
		}
		end = buffer;
		return true;
	};
	end = std::to_chars(end, end + 10, count).ptr;
	*end++ = '\n';
	for (unsigned id : answer) {
		if (end > buffer + sizeof(buffer) - 11 && !flush()) return 1;
		end = std::to_chars(end, end + 10, id).ptr;
		*end++ = '\n';
	}
	return !flush();
}

int main() {
	char data[8192];
#if defined(__linux__)
	struct stat st;
	if (!fstat(STDIN_FILENO, &st) && S_ISREG(st.st_mode) && st.st_size <= off_t(sizeof(data))) {
		const auto offset = ftello(stdin);
		if (offset >= 0 && offset < st.st_size && pread(STDIN_FILENO, data, st.st_size - offset, offset) == st.st_size - offset) {
			FastInput input(std::string_view(data, st.st_size - offset));
			return solve(input, data);
		}
	}
#endif
	FastInput input;
	return solve(input, data);
}
