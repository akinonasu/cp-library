#line 1 "test/maximum_independent_set.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/maximum_independent_set"
#line 1 "graph/maximum_independent_set.hpp"



#line 1 "components/clique_search.hpp"



#line 1 "components/undirected_csr.hpp"



#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace undirected_csr_detail {
template <bool Oriented = false, class Buffer>
int build(int n, std::span<const std::pair<int, int>> edges, std::vector<int>& start, Buffer& adj) {
	using Arc = std::remove_reference_t<decltype(adj[0])>;
	assert(0 <= n && n < std::numeric_limits<int>::max());
	assert(edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
	start.assign(std::size_t(n) + 1, 0);
	for (auto [u, v] : edges) {
		assert(0 <= u && u < n && 0 <= v && v < n);
		++start[u], ++start[v];
	}
	int maximum = 0, end = 0;
	for (int v = 0; v < n; ++v) {
		if constexpr (Oriented) maximum = std::max(maximum, start[v]);
		end += start[v];
		start[v] = end;
	}
	start[n] = end;
	if constexpr (std::is_same_v<Buffer, std::vector<Arc>>) adj.resize(end);
	else adj.reset(new Arc[end]);
	for (int i = static_cast<int>(edges.size()); i-- > 0;) {
		auto [u, v] = edges[i];
		if constexpr (std::is_same_v<Arc, int>) {
			adj[--start[v]] = u;
			adj[--start[u]] = v;
		} else {
			adj[--start[v]] = {u, Oriented ? 2 * i + 1 : i};
			adj[--start[u]] = {v, Oriented ? 2 * i : i};
		}
	}
	return maximum;
}
}

struct UndirectedCSR {
	struct Arc { int to, id; };
	int n;
	std::vector<int> start;
	std::unique_ptr<Arc[]> adj;
	UndirectedCSR(int n, std::span<const std::pair<int, int>> edges) : n(n) {
		undirected_csr_detail::build(n, edges, start, adj);
	}
	std::span<const Arc> operator[](int v) const {
		assert(0 <= v && v < n);
		return {adj.get() + start[v], std::size_t(start[v + 1] - start[v])};
	}
};

struct UndirectedVertexCSR {
	int n;
	std::vector<int> start;
	std::unique_ptr<int[]> adj;
	UndirectedVertexCSR(int n, std::span<const std::pair<int, int>> edges) : n(n) {
		undirected_csr_detail::build(n, edges, start, adj);
	}
	std::span<const int> operator[](int v) const {
		assert(0 <= v && v < n);
		return {adj.get() + start[v], std::size_t(start[v + 1] - start[v])};
	}
};


#line 6 "components/clique_search.hpp"
#include <bit>
#line 9 "components/clique_search.hpp"
#include <cstdint>
#line 13 "components/clique_search.hpp"
#include <stdexcept>
#line 16 "components/clique_search.hpp"

namespace clique_search_detail {
using Word = std::uint64_t;
using Edges = std::span<const std::pair<int, int>>;

struct Small {
	Word adj[64]{}, answer = 0;
	int best = 0;

	void expand(Word candidates, Word chosen, int depth) {
		if (depth > best) best = depth, answer = chosen;
		if (depth + std::popcount(candidates) <= best) return;
		Word branch = candidates;
		for (int color = depth; color < best; ++color) {
			Word available = branch;
			while (available) {
				int v = std::countr_zero(available);
				branch ^= Word(1) << v;
				available = (available & (available - 1)) & ~adj[v];
			}
			if (!branch) return;
		}
		while (branch) {
			int v = std::countr_zero(branch);
			Word bit = Word(1) << v;
			branch &= branch - 1;
			candidates ^= bit;
			expand(candidates & adj[v], chosen | bit, depth + 1);
		}
	}
};

template<class AddEdges>
std::vector<int> search(int n, bool independent, AddEdges add_edges) {
	if (n <= 64) {
		Small s;
		add_edges([&](int u, int v) { s.adj[u] |= Word(1) << v; });
		if (independent)
			for (int i = 0; i < n; ++i) s.adj[i] = ~(s.adj[i] | (Word(1) << i));
		const Word full = ~Word(0) >> (64 - n);
		Word answer = 0, remaining = full;
		while (remaining) {
			Word visit = remaining & -remaining, component = visit;
			while (visit && component != remaining) {
				Word next = remaining & ~component & ~s.adj[std::countr_zero(visit)];
				component |= next;
				visit = (visit & (visit - 1)) | next;
			}
			remaining &= ~component;
			s.answer = 0;
			for (Word left = component; left; left &= s.adj[std::countr_zero(left)])
				s.answer |= left & -left;
			s.best = std::popcount(s.answer);
			s.expand(component, 0, 0);
			answer |= s.answer;
		}
		std::vector<int> result;
		result.reserve(std::popcount(answer));
		for (; answer; answer &= answer - 1) result.push_back(std::countr_zero(answer));
		return result;
	}

	const std::size_t width = (std::size_t(n) + 63) / 64;
	if (std::size_t(n) + 1 > std::vector<Word>().max_size() / width / 3)
		throw std::length_error("clique search");
	auto memory = std::make_unique_for_overwrite<Word[]>((3 * std::size_t(n) + 3) * width);
	auto row = [&](std::size_t i) { return memory.get() + i * width; };
	std::fill(row(0), row(n), Word(0));
	add_edges([&](int u, int v) { row(u)[v / 64] |= Word(1) << (v % 64); });
	if (independent) {
		for (int i = 0; i < n; ++i) row(i)[i / 64] |= Word(1) << (i % 64);
		for (Word *p = row(0); p != row(n); ++p) *p = ~*p;
	}
	auto *available = row(n), *candidates = row(n + 1);
	std::vector<int> path, best, result;
	path.reserve(n), best.reserve(n);
	auto expand = [&] {
		std::copy_n(candidates, width, available);
		for (std::size_t j = 0; j < width; ++j) while (available[j]) {
			int v = int(64 * j + std::countr_zero(available[j]));
			best.push_back(v);
			for (std::size_t k = j; k < width; ++k) available[k] &= row(v)[k];
		}
		for (;;) {
			if (path.size() > best.size()) best = path;
			Word *branch = candidates + width;
			std::copy_n(candidates, width, branch);
			for (std::size_t color = path.size(); color < best.size(); ++color) {
				std::copy_n(branch, width, available);
				bool used = false;
				for (std::size_t j = 0; j < width; ++j) while (available[j]) {
					int b = std::countr_zero(available[j]);
					auto *neighbors = row(64 * j + b);
					used = true;
					available[j] &= available[j] - 1;
					branch[j] ^= Word(1) << b;
					for (std::size_t k = j; k < width; ++k) available[k] &= ~neighbors[k];
				}
				if (!used) break;
			}
			for (;;) {
				std::size_t j = 0;
				while (j < width && !branch[j]) ++j;
				if (j < width) {
					int b = std::countr_zero(branch[j]), v = int(64 * j + b);
					path.push_back(v);
					branch[j] &= branch[j] - 1;
					candidates[j] ^= Word(1) << b;
					auto *next = branch + width, *neighbors = row(v);
					for (std::size_t k = 0; k < width; ++k) next[k] = candidates[k] & neighbors[k];
					candidates = next;
					break;
				}
				if (path.empty()) return;
				path.pop_back();
				candidates -= 2 * width;
				branch -= 2 * width;
			}
		}
	};
	std::vector<Word> remaining(width, ~Word(0));
	remaining.back() >>= (64 - n % 64) % 64;
	if (independent) {
		std::copy_n(remaining.data(), width, candidates);
		expand();
		return best;
	}
	for (std::size_t j = 0; j < width; ++j) while (remaining[j]) {
		std::fill_n(candidates, width, Word(0));
		candidates[j] = remaining[j] & -remaining[j];
		remaining[j] &= remaining[j] - 1;
		path.push_back(int(64 * j + std::countr_zero(candidates[j])));
		for (std::size_t i = 0; i < path.size(); ++i) {
			const auto *neighbors = row(path[i]);
			for (std::size_t k = j; k < width; ++k) {
				Word next = remaining[k] & ~neighbors[k];
				remaining[k] &= neighbors[k];
				candidates[k] |= next;
				for (; next; next &= next - 1) path.push_back(int(64 * k + std::countr_zero(next)));
			}
		}
		path.clear();
		best.clear();
		expand();
		result.insert(result.end(), best.begin(), best.end());
	}
	return result;
}

inline std::vector<int> solve(int n, Edges edges, bool independent) {
	assert(0 <= n && n < std::numeric_limits<int>::max());
	assert(edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
	if (n == 0) return {};
	if (edges.empty()) {
		if (!independent) return {0};
		std::vector<int> answer(n);
		for (int i = 0; i < n; ++i) answer[i] = i;
		return answer;
	}
	if (n <= 64) return search(n, independent, [&](auto add) {
		for (auto [u, v] : edges) {
			assert(0 <= u && u < n && 0 <= v && v < n && u != v);
			add(u, v), add(v, u);
		}
	});

	UndirectedVertexCSR g(n, edges);
	std::vector<int> index(n, -1), vertices, answer;
	for (int root = 0; root < n; ++root) if (index[root] == -1) {
		vertices.clear();
		vertices.push_back(root);
		index[root] = 0;
		for (std::size_t i = 0; i < vertices.size(); ++i) {
			int u = vertices[i];
			for (int v : g[u]) {
				assert(u != v);
				if (index[v] != -1) continue;
				index[v] = int(vertices.size());
				vertices.push_back(v);
			}
		}
		if (!independent && vertices.size() <= answer.size()) continue;
		if (vertices.size() == 1) {
			answer.push_back(root);
			continue;
		}
		auto local = search(int(vertices.size()), independent, [&](auto add) {
			for (int u : vertices) for (int v : g[u]) add(index[u], index[v]);
		});
		if (!independent) {
			if (local.size() <= answer.size()) continue;
			answer.clear();
		}
		for (int id : local) answer.push_back(vertices[id]);
	}
	std::fill(index.begin(), index.end(), 0);
	for (int v : answer) index[v] = 1;
	answer.clear();
	for (int v = 0; v < n; ++v) if (index[v]) answer.push_back(v);
	return answer;
}
}


#line 8 "graph/maximum_independent_set.hpp"

[[nodiscard]] inline std::vector<int> maximum_independent_set(int n, std::span<const std::pair<int, int>> edges) {
	return clique_search_detail::solve(n, edges, true);
}


#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#line 15 "components/fast_io.hpp"
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t capacity = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buffer;
	const char *current = "", *end = current;
	std::string scratch;
	void *mapping = nullptr;
	std::size_t mapped_size = 0;
	bool refill() {
		if (!file) return false;
		std::size_t n = std::fread(buffer.get(), 1, capacity, file);
		current = buffer.get();
		end = current + n;
		return n;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto spaces = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (spaces) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(spaces) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && static_cast<unsigned char>(*p) > ' ') ++p;
		return p;
	}

public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat status;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &status) && S_ISREG(status.st_mode) && status.st_size > offset) {
			mapped_size = status.st_size;
			mapping = mmap(nullptr, mapped_size, PROT_READ, MAP_PRIVATE, fd, 0);
			if (mapping != MAP_FAILED) {
				current = static_cast<const char *>(mapping) + offset;
				end = static_cast<const char *>(mapping) + mapped_size;
				return;
			}
			mapping = nullptr;
		}
#endif
		file = input;
		buffer = std::make_unique_for_overwrite<char[]>(capacity);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (mapping) munmap(mapping, mapped_size);
#endif
	}
	std::string_view token() {
		while (true) {
			while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
			if (current != end) break;
			if (!refill()) return {};
		}
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buffer.get(), std::size_t(current - buffer.get()));
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			while (true) {
				while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
				if (current != end) break;
				if (!refill()) return false;
			}
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && static_cast<unsigned char>(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (static_cast<unsigned char>(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T parsed{};
			auto result = std::from_chars(current, end, parsed);
			if (result.ec == std::errc{} && (result.ptr != end ? static_cast<unsigned char>(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = parsed;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	std::unique_ptr<char[]> buffer = std::make_unique_for_overwrite<char[]>(1 << 16);
	std::size_t capacity = 1 << 16, length = 0;
	char *reserve(std::size_t n) {
		if (n > capacity - length) {
			if (!flush()) throw std::runtime_error("output failed");
			if (n > capacity) {
				std::size_t next = std::max(n, 2 * capacity);
				buffer = std::make_unique_for_overwrite<char[]>(next);
				capacity = next;
			}
		}
		return buffer.get() + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(buffer.get() + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(buffer.get(), buffer.get() + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t magnitude = __uint128_t(value);
		if (value < 0) write('-'), magnitude = 0 - magnitude;
		write(magnitude);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 6 "test/maximum_independent_set.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<std::pair<int, int>> edges(m);
	for (auto &[u, v] : edges) input.read(u), input.read(v);
	auto answer = maximum_independent_set(n, edges);
	output.println(answer.size());
	for (int v : answer) output.write(v), output.write(' ');
	output.write('\n');
}
