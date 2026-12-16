#define PROBLEM "https://judge.yosupo.jp/problem/k_shortest_walk"
#include "../graph/k_shortest_walk.hpp"
#include "../components/directed_csr.hpp"
#include "../components/fast_io_bulk.hpp"
#include <charconv>
#include <cstdint>
#include <cstdio>

#if defined(__linux__)
#include <cerrno>
#include <unistd.h>
#endif

int solve(FastInput &in, char (&buffer)[8192]) {
	int n = 0, m = 0, s = 0, t = 0, k = 0;
	in.read(n), in.read(m), in.read(s), in.read(t), in.read(k);
	using Graph = DirectedCSR<std::uint32_t>;
	Graph graph(n, m, [&](auto emit) {
		if (m < 32) {
			for (int i = 0; i < m; ++i) {
				Graph::Edge edge{};
				in.read(edge.from), in.read(edge.to), in.read(edge.weight);
				emit(edge);
			}
			return;
		}
		read_unsigned_records<3>(in, m, [&](std::uint32_t from, std::uint32_t to, std::uint32_t weight) {
			emit(Graph::Edge{int(from), int(to), weight});
		});
	});
	const auto answer = k_shortest_walk(graph, s, t, k);
	char *end = buffer;
	auto flush = [&] {
		for (const char *p = buffer; p != end;) {
#if defined(__linux__)
			auto n = ::write(STDOUT_FILENO, p, end - p);
			if (n == -1 && errno == EINTR) continue;
#else
			auto n = std::fwrite(p, 1, end - p, stdout);
#endif
			if (n <= 0) return false;
			p += n;
		}
		end = buffer;
		return true;
	};
	for (auto cost : answer) {
		if (end > buffer + sizeof(buffer) - 21 && !flush()) return 1;
		end = std::to_chars(end, end + 20, cost).ptr;
		*end++ = '\n';
	}
	for (std::size_t count = k - answer.size(); count;) {
		const auto n = std::min<std::size_t>(count, (buffer + sizeof(buffer) - end) / 3);
		for (std::size_t i = 0; i < n; ++i) {
			*end++ = '-';
			*end++ = '1';
			*end++ = '\n';
		}
		count -= n;
		if (count && !flush()) return 1;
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
			FastInput in(std::string_view(data, st.st_size - offset));
			return solve(in, data);
		}
	}
#endif
	FastInput in;
	return solve(in, data);
}
