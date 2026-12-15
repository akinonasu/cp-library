#line 1 "test/general_weighted_matching.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/general_weighted_matching"
#line 1 "components/fast_io.hpp"



#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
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


#line 1 "graph/general_weighted_matching.hpp"



#line 1 "graph/general_matching.hpp"



#line 1 "components/incremental_tree_union.hpp"



#line 8 "components/incremental_tree_union.hpp"
#include <limits>
#include <vector>

namespace matching_detail {
class IncrementalTreeUnion {
	using Word = unsigned;
	static constexpr int width = std::numeric_limits<Word>::digits;
	struct Block {
		int above, size = 0;
		Word marked = 0;
		std::array<int, width> vertices{};
	};
	struct Node {
		int parent = 0, block = -1;
		Word path = 0, bit = 0;
		int group, next = -1, last, size = 1, top;
	};
	std::vector<Node> nodes;
	std::vector<Block> blocks;
	int capacity;

	void append(int id, int v, bool marked) {
		auto &block = blocks[id];
		auto &node = nodes[v];
		node.bit = Word(1) << block.size;
		node.path = node.bit;
		if (v && node.parent != block.above) node.path |= nodes[node.parent].path;
		node.block = id;
		if (marked) block.marked |= node.bit;
		block.vertices[block.size++] = v;
	}
	void split(int id) {
		Block old = blocks[id];
		blocks[id].size = 0;
		blocks[id].marked = 0;
		std::array<Word, width + 1> pending{};
		auto emit = [&](int dest, Word bits) {
			while (bits) {
				int i = std::countr_zero(bits);
				append(dest, old.vertices[i], (old.marked >> i) & 1);
				bits &= bits - 1;
			}
		};
		for (int i = capacity - 1; i >= 0; --i) {
			int v = old.vertices[i], p = nodes[v].parent;
			int j = v && p != old.above ? std::countr_zero(nodes[p].bit) : capacity;
			pending[j] |= pending[i] | (Word(1) << i);
			if (std::popcount(pending[j]) >= capacity / 4) {
				int dest = static_cast<int>(blocks.size());
				blocks.emplace_back(j == capacity ? old.above : p);
				emit(dest, pending[j]);
				pending[j] = 0;
			}
		}
		emit(id, pending[capacity]);
	}
	int join_groups(int a, int b) {
		int top = nodes[b].top;
		if (nodes[a].size < nodes[b].size) std::swap(a, b);
		for (int v = b; v >= 0; v = nodes[v].next) nodes[v].group = a;
		nodes[nodes[a].last].next = b;
		nodes[a].last = nodes[b].last;
		nodes[a].size += nodes[b].size;
		nodes[a].top = top;
		return a;
	}
public:
	explicit IncrementalTreeUnion(int n) : nodes(static_cast<std::size_t>(n) + 1),
		capacity(std::max(8, static_cast<int>(std::bit_width(static_cast<Word>(n))))) {
		reset();
	}
	void reset() {
		for (std::size_t v = 0; v < nodes.size(); ++v) {
			int index = static_cast<int>(v);
			nodes[v] = {.group = index, .last = index, .top = index};
		}
		blocks.clear();
		blocks.emplace_back(-1);
		append(0, 0, true);
	}
	void grow(int p, int v) {
		assert(nodes[v].block < 0);
		nodes[v].parent = p;
		int id = nodes[p].block;
		append(id, v, true);
		if (blocks[id].size == capacity) split(id);
	}
	void link(int v) { blocks[nodes[v].block].marked &= ~nodes[v].bit; }
	int find(int v) {
		if (nodes[v].block < 0) return v;
		int group = -1;
		for (;;) {
			const auto &block = blocks[nodes[v].block];
			Word ancestors = nodes[v].path & block.marked;
			if (ancestors) return block.vertices[std::bit_width(ancestors) - 1];
			int above = nodes[block.above].group;
			group = group < 0 ? above : join_groups(group, above);
			v = nodes[group].top;
		}
	}
};
}


#line 9 "graph/general_matching.hpp"
#include <numeric>
#include <utility>
#line 12 "graph/general_matching.hpp"

class GeneralMatching {
	using Edge = std::pair<int, int>;
	int n, cardinality = 0;
	bool solved = true;
	std::vector<Edge> input;

	struct Search {
		int n, active = 0;
		std::vector<int> start, to, mate, label, base, seen, queue;
		std::vector<std::int64_t> potential;
		std::vector<Edge> bridge, contractions;
		std::vector<int> bucket, next, source, member, sibling;
		int clock = 0, stamp = 0;

		template <class Index>
		Search(int count, const std::vector<Edge> &edges, Index index, int cardinality)
			: n(count), start(static_cast<std::size_t>(n) + 2) {
			for (auto [u, v] : edges) ++start[index(u)], ++start[index(v)];
			for (int v = 1; v <= n; ++v) {
				active += start[v] != 0;
				start[v] += start[v - 1];
			}
			if (cardinality == active / 2) return;
			start[n + 1] = start[n];
			to.resize(start[n]);
			for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
				auto [u, v] = *it;
				int a = index(u), b = index(v);
				to[--start[a]] = b;
				to[--start[b]] = a;
			}
			mate.resize(n + 1);
		}
		Search(const Search &graph, const std::vector<int> &vertices, const std::vector<int> &index)
			: n(static_cast<int>(vertices.size())), active(n),
			start(static_cast<std::size_t>(n) + 2), mate(n + 1) {
			for (int v = 1; v <= n; ++v) {
				int u = vertices[v - 1];
				start[v + 1] = start[v] + (graph.start[u + 1] - graph.start[u]);
				mate[v] = index[graph.mate[u]];
			}
			to.reserve(start[n + 1]);
			for (int u : vertices)
				for (int e = graph.start[u]; e < graph.start[u + 1]; ++e) to.push_back(index[graph.to[e]]);
		}
		void contract(matching_detail::IncrementalTreeUnion &tree, int x, int y) {
			int a = tree.find(x), b = tree.find(y);
			int u = a, v = b;
			++stamp;
			seen[u] = seen[v] = stamp;
			for (;;) {
				if (mate[v]) std::swap(u, v);
				u = tree.find(bridge[u].first);
				if (seen[u] == stamp) break;
				seen[u] = stamp;
			}
			for (int w : {a, b}) while (w != u) {
				int inner = mate[w], above = tree.find(bridge[w].first);
				bridge[inner] = {x, y};
				label[inner] = label[x];
				potential[inner] = 2LL * clock + 1 - potential[inner];
				queue.push_back(inner);
				tree.link(w);
				tree.link(inner);
				contractions.emplace_back(w, u);
				contractions.emplace_back(inner, u);
				w = above;
			}
		}
		bool distances(matching_detail::IncrementalTreeUnion &tree) {
			std::fill(label.begin(), label.end(), 0);
			std::fill(seen.begin(), seen.end(), 0);
			std::fill(potential.begin(), potential.end(), 1);
			std::fill(bucket.begin(), bucket.end(), -1);
			queue.clear();
			contractions.clear();
			stamp = 0;
			for (int v = 1; v <= n; ++v) if (!mate[v] && start[v] != start[v + 1]) {
				tree.grow(0, v);
				label[v] = v;
				queue.push_back(v);
			}
			auto grow = [&](int x, int y) {
				int z = mate[y];
				tree.grow(x, y);
				tree.grow(y, z);
				label[y] = -1;
				label[z] = label[x];
				potential[y] = clock;
				potential[z] = clock + 1;
				bridge[z] = {x, y};
				queue.push_back(z);
			};
			int shortest = n / 2 + 1;
			std::size_t head = 0, keep = 0;
			for (clock = 0; clock <= n / 2; ++clock) {
				keep = contractions.size();
				if (clock == shortest) break;
				for (int e = bucket[clock]; e >= 0; e = next[e]) {
					int y = to[e], x = source[e];
					if (!label[y]) grow(x, y);
					else if (label[y] > 0 && potential[x] + potential[y] == 2LL * clock) {
						if (label[x] != label[y]) { shortest = clock; break; }
						if (tree.find(x) != tree.find(y)) contract(tree, x, y);
					}
				}
				while (clock < shortest && head < queue.size()) {
					int x = queue[head++];
					for (int e = start[x]; e < start[x + 1]; ++e) {
						int y = to[e];
						if (label[y] < 0) continue;
						auto t = label[y] ? (potential[x] + potential[y]) / 2 : potential[x] + 1;
						if (label[y] && label[y] != label[x]) {
							if (t < shortest) shortest = static_cast<int>(t);
							if (clock == shortest) break;
						} else if (!label[y] || tree.find(x) != tree.find(y)) {
							if (t == clock) {
								if (label[y]) contract(tree, x, y);
								else grow(x, y);
							} else if (t <= n / 2) {
								source[e] = x;
								next[e] = bucket[t];
								bucket[t] = e;
							}
						}
					}
				}
				if (clock == shortest) break;
			}
			if (clock > n / 2) return false;
			for (int v = 1; v <= n; ++v) {
				if (label[v] > 0) potential[v] -= clock;
				if (label[v] < 0) potential[v] = 1 + clock - potential[v];
			}
			std::iota(base.begin(), base.end(), 0);
			while (keep) {
				auto [v, b] = contractions[--keep];
				base[v] = base[b];
			}
			return true;
		}
		int augment(matching_detail::IncrementalTreeUnion &tree) {
			auto find = [&](int v) { return tree.find(base[v]); };
			std::fill(label.begin(), label.end(), 0);
			std::fill(member.begin(), member.end(), 0);
			for (int v = 1; v <= n; ++v) {
				sibling[v] = member[base[v]];
				member[base[v]] = v;
			}
			std::vector<Edge> flips;
			auto flip = [&](int x, int y) {
				flips = {{y, x}, {x, y}};
				while (!flips.empty()) {
					auto [v, w] = flips.back();
					flips.pop_back();
					int t = mate[v];
					mate[v] = w;
					if (mate[t] != v) continue;
					auto [a, b] = bridge[v];
					if (find(b) == b) {
						mate[t] = a;
						flips.emplace_back(a, t);
					} else {
						flips.emplace_back(b, a);
						flips.emplace_back(a, b);
					}
				}
			};
			struct Frame { int vertex, outer, edge; };
			std::vector<Frame> stack;
			auto scan = [&](int b, int outer) {
				int v = member[b];
				stack.push_back({v, outer, start[v]});
			};
			int paths = 0, order = 0;
			for (int root = 1; root <= n; ++root) if (!mate[root] && start[root] != start[root + 1] && !label[base[root]]) {
				int r = base[root];
				tree.grow(0, r);
				label[r] = ++order;
				scan(r, r);
				while (!stack.empty()) {
					auto &[x, bx, edge] = stack.back();
					if (edge == start[x + 1]) {
						x = sibling[x];
						if (x) edge = start[x];
						else stack.pop_back();
						continue;
					}
					int y = to[edge++];
					if (potential[x] + potential[y] != 0) continue;
					int by = find(y);
					if (!label[by]) {
						label[by] = -1;
						if (!mate[by]) {
							flip(x, y);
							++paths;
							stack.clear();
							continue;
						}
						int bz = find(mate[by]);
						tree.grow(bx, by);
						tree.grow(by, bz);
						bridge[bz] = {x, y};
						label[bz] = ++order;
						scan(bz, bz);
					} else if (label[bx] < label[by]) {
						int outer = bx, from = x;
						while (by != outer) {
							int inner = find(mate[by]), above = find(bridge[by].first);
							bridge[inner] = {from, y};
							tree.link(by);
							tree.link(inner);
							scan(inner, outer);
							by = above;
						}
					}
				}
			}
			assert(paths > 0);
			return paths;
		}
		int peel() {
			std::vector<int> degree(n + 1);
			queue.clear();
			for (int v = 1; v <= n; ++v) {
				degree[v] = start[v + 1] - start[v];
				if (degree[v] == 1) queue.push_back(v);
			}
			if (queue.empty()) return 0;
			int remaining = start[n + 1] / 2;
			int pairs = 0;
			for (std::size_t i = 0; i < queue.size(); ++i) {
				int u = queue[i];
				if (degree[u] != 1) continue;
				int e = start[u];
				while (degree[to[e]] < 0) ++e;
				int v = to[e];
				remaining -= degree[v];
				degree[u] = -v;
				degree[v] = -u;
				for (int j = start[v]; j < start[v + 1]; ++j) {
					int w = to[j];
					if (degree[w] > 0 && --degree[w] == 1) queue.push_back(w);
				}
				++pairs;
			}
			active = 0;
			if (!remaining) {
				for (int v = 1; v <= n; ++v) mate[v] = -degree[v];
				return pairs;
			}
			int end = 0;
			for (int v = 1; v <= n; ++v) {
				int begin = start[v];
				start[v] = end;
				if (degree[v] <= 0) mate[v] = -degree[v];
				else {
					++active;
					if (degree[mate[v]] < 0) mate[v] = 0;
					for (int e = begin; e < start[v + 1]; ++e) if (degree[to[e]] > 0) to[end++] = to[e];
				}
			}
			start[n + 1] = end;
			return pairs;
		}
		int augment_length_three(int count, int bound) {
			auto cursor = start;
			std::vector<int> skipped_root(n + 1);
			for (int u = 1; u <= n && count < bound; ++u) if (!mate[u]) {
				for (int e = start[u]; e < start[u + 1]; ++e) {
					int v = to[e], w = mate[v];
					int x = skipped_root[w];
					if (x == u || mate[x]) x = 0;
					int &pos = cursor[w];
					while (!x && pos < start[w + 1]) {
						int candidate = to[pos++];
						if (candidate == u) skipped_root[w] = u;
						else if (!mate[candidate]) x = candidate;
					}
					if (x) {
						mate[u] = v;
						mate[v] = u;
						mate[w] = x;
						mate[x] = w;
						++count;
						break;
					}
				}
			}
			return count;
		}
		int solve_components(int count, int bound) {
			std::vector<int> index(n + 1), vertices;
			for (int root = 1; root <= n && count < bound; ++root) {
				if (mate[root] || index[root] || start[root] == start[root + 1]) continue;
				vertices.clear();
				vertices.push_back(root);
				index[root] = 1;
				int free = 0;
				for (std::size_t head = 0; head < vertices.size(); ++head) {
					int u = vertices[head];
					free += !mate[u];
					for (int e = start[u]; e < start[u + 1]; ++e) {
						int v = to[e];
						if (index[v]) continue;
						vertices.push_back(v);
						index[v] = static_cast<int>(vertices.size());
					}
				}
				int size = static_cast<int>(vertices.size());
				if (size == active && active >= n / 2) return -1;
				if (free < 2) continue;
				Search part(*this, vertices, index);
				int initial = (size - free) / 2;
				count += part.solve_phases(initial, size / 2, false) - initial;
				for (int v = 1; v <= size; ++v)
					mate[vertices[v - 1]] = part.mate[v] ? vertices[part.mate[v] - 1] : 0;
			}
			return count;
		}
		int solve_phases(int count, int bound, bool split) {
			label.resize(n + 1);
			base.resize(n + 1);
			seen.resize(n + 1);
			potential.resize(n + 1);
			bridge.resize(n + 1);
			member.resize(n + 1);
			sibling.resize(n + 1);
			bucket.resize(n / 2 + 1);
			next.resize(start[n + 1]);
			source.resize(start[n + 1]);
			matching_detail::IncrementalTreeUnion tree(n);
			int phases = 0;
			while (distances(tree)) {
				tree.reset();
				count += augment(tree);
				if (count == bound) break;
				if (split && ++phases == 2 && bound - count >= 8) {
					int result = solve_components(count, bound);
					if (result >= 0) return result;
				}
				tree.reset();
			}
			return count;
		}
		bool certified() {
			std::vector<unsigned char> reachable(n + 1);
			queue.clear();
			for (int u = 1; u <= n; ++u) if (!mate[u] && start[u] < start[u + 1]) {
				queue.push_back(u);
				reachable[u] = 1;
			}
			for (std::size_t i = 0; i < queue.size(); ++i) {
				int u = queue[i];
				for (int e = start[u]; e < start[u + 1]; ++e) {
					int v = to[e], w = mate[v];
					if (!w || reachable[v]) return false;
					if (!reachable[w]) {
						queue.push_back(w);
						reachable[w] = 1;
					}
				}
			}
			return true;
		}
		int compress_paths() {
			auto two = [&](int v) { return start[v + 1] - start[v] == 2; };
			auto other = [&](int v, int previous) { return to[start[v]] ^ to[start[v] + 1] ^ previous; };
			std::vector<int> index(n + 1);
			auto &vertices = queue;
			vertices.clear();
			auto retain = [&](int v) {
				vertices.push_back(v);
				index[v] = static_cast<int>(vertices.size());
			};
			for (int v = 1; v <= n; ++v) if (start[v + 1] != start[v]) {
				mate[v] = 0;
				if (!two(v)) retain(v);
			}

			std::vector<Edge> reduced;
			struct Path { int u, first, v; };
			std::vector<Path> paths;
			int count = 0, pairs = 0;
			auto emit = [&](int u, int v) {
				reduced.emplace_back(u, v);
				if (!mate[u] && !mate[v]) mate[u] = v, mate[v] = u, ++count;
			};
			auto remove = [&](int u, int v) {
				index[u] = index[v] = -1;
				mate[u] = v, mate[v] = u;
				++pairs;
			};
			for (int u = 1; u <= n; ++u) if (!two(u)) {
				for (int e = start[u]; e < start[u + 1]; ++e) {
					int v = to[e];
					if (!two(v)) {
						if (u < v) emit(u, v);
						continue;
					}
					if (index[v]) continue;
					int first = v, previous = u;
					while (two(v)) {
						int w = other(v, previous);
						if (!two(w)) {
							retain(v);
							emit(v, w);
							break;
						}
						remove(v, w);
						previous = w;
						v = other(w, v);
					}
					if (u != v) {
						emit(u, v);
						if (v != first) paths.push_back({u, first, v});
					}
				}
			}
			for (int u = 1; u <= n; ++u) if (!index[u] && two(u)) {
				int v = u;
				while (!index[v]) {
					int w = to[start[v]];
					if (index[w]) w = to[start[v] + 1];
					if (index[w]) break;
					remove(v, w);
					v = other(w, v);
				}
			}
			int size = static_cast<int>(vertices.size());
			if (count < size / 2) {
				Search part(size, reduced, [&](int v) { return index[v]; }, count);
				if (count < part.active / 2) {
					for (int v : vertices) part.mate[index[v]] = index[mate[v]];
					count = part.solve(count, false);
					for (int v : vertices) mate[v] = part.mate[index[v]] ? vertices[part.mate[index[v]] - 1] : 0;
				}
			}
			for (auto [u, first, v] : paths) if (mate[u] == v) {
				int x = u, y = first;
				while (y != v) {
					int w = mate[y];
					mate[x] = y, mate[y] = x;
					x = w;
					y = other(w, y);
				}
				mate[x] = v, mate[v] = x;
			}
			return pairs + count;
		}
		int solve(int count, bool compress = true) {
			int forced = peel();
			if (forced) {
				if (!active) return forced;
				count = forced;
				for (int v = 1; v <= n; ++v) if (start[v] != start[v + 1]) {
					if (!mate[v]) {
						for (int e = start[v]; e < start[v + 1]; ++e) if (!mate[to[e]]) {
							mate[v] = to[e];
							mate[to[e]] = v;
							break;
						}
					}
					count += v < mate[v];
				}
			}
			int bound = forced + active / 2;
			if (count == bound) return count;
			count = augment_length_three(count, bound);
			if (count == bound) return count;
			if (compress && start[n + 1] / 2 - active <= active / 4) return forced + compress_paths();
			if (bound - count > active / 16 && certified()) return count;
			return solve_phases(count, bound, true);
		}
	};
	bool augment_dense() {
		std::vector<int> neighbor(n, -1);
		auto first = input.end() - std::min(input.size(), std::size_t(n) * 32);
		for (auto it = input.end(); it != first;) {
			auto [u, v] = *--it;
			if (mate[u] >= 0) std::swap(u, v);
			if (mate[u] >= 0) continue;
			int w = mate[v];
			if (w >= 0) {
				int x = neighbor[w];
				if (x < 0 || x == u || mate[x] >= 0) {
					neighbor[v] = u;
					continue;
				}
				mate[w] = x, mate[x] = w;
			}
			mate[u] = v, mate[v] = u;
			if (++cardinality == n / 2) return true;
		}
		return false;
	}
public:
	std::vector<int> mate;
	explicit GeneralMatching(int n) : n(n), mate(n, -1) { assert(n >= 0); }
	int size() const { return n; }
	void reserve(std::size_t m) { input.reserve(m); }
	void add_edge(int u, int v) {
		assert(0 <= u && u < n && 0 <= v && v < n);
		if (u == v || cardinality == n / 2) return;
		input.emplace_back(u, v);
		solved = false;
		if (mate[u] == -1 && mate[v] == -1) {
			mate[u] = v;
			mate[v] = u;
			++cardinality;
		}
	}
	int build() {
		if (solved || cardinality == n / 2) return cardinality;
		if (input.size() / 8 >= std::size_t(n) && cardinality >= n / 2 - n / 8 && augment_dense()) return cardinality;
		auto run = [&](int count, auto index, auto vertex) {
			Search search(count, input, index, cardinality);
			if (cardinality == search.active / 2) return;
			for (int v = 1; v <= count; ++v) {
				int w = mate[vertex(v)];
				if (w >= 0) search.mate[v] = index(w);
			}
			cardinality = search.solve(cardinality);
			for (int v = 1; v <= count; ++v) {
				int w = search.mate[v];
				mate[vertex(v)] = w ? vertex(w) : -1;
			}
		};
		if (input.size() >= static_cast<std::size_t>(n) / 2) {
			run(n, [](int v) { return v + 1; }, [](int v) { return v - 1; });
		} else {
			std::vector<int> id(n), vertex;
			for (auto [u, v] : input) for (int x : {u, v}) if (!id[x]) {
				vertex.push_back(x);
				id[x] = static_cast<int>(vertex.size());
			}
			run(static_cast<int>(vertex.size()), [&](int v) { return id[v]; }, [&](int v) { return vertex[v - 1]; });
		}
		solved = true;
		return cardinality;
	}
	int matching_size() { return build(); }
	std::vector<std::pair<int, int>> maximum_matching() { build(); return edges(); }
	std::vector<std::pair<int, int>> edges() const {
		std::vector<std::pair<int, int>> result;
		result.reserve(cardinality);
		for (int u = 0; u < n; ++u) if (u < mate[u]) result.emplace_back(u, mate[u]);
		return result;
	}
};


#line 1 "components/sparse_weighted_blossom.hpp"



#line 1 "components/radix_sort.hpp"



#line 11 "components/radix_sort.hpp"

template <int Bits, class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key &&key) {
	static_assert(1 <= Bits && Bits <= 16);
	constexpr unsigned buckets = 1U << Bits, mask = buckets - 1;
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	static_assert(std::is_integral_v<K> && std::is_unsigned_v<K> && sizeof(K) <= sizeof(std::uint64_t));
	if (values.size() < 2) return;
	if (values.size() < 256) {
		std::stable_sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
		return;
	}
	std::uint64_t first = key(values.front()), previous = first, varying = 0;
	bool sorted = true;
	for (std::size_t i = 1; i < values.size(); ++i) {
		std::uint64_t current = key(values[i]);
		varying |= first ^ current;
		sorted &= previous <= current;
		previous = current;
	}
	if (sorted) return;
	std::vector<T> scratch(values.size());
	if constexpr (Bits == 11 && sizeof(K) <= 4) {
		if (values.size() <= UINT32_MAX && (varying & mask) && ((varying >> 11) & mask) && (varying >> 22)) {
			std::array<std::array<std::uint32_t, buckets>, 3> counts{};
			for (const auto &value : values) {
				std::uint32_t k = key(value);
				++counts[0][k & mask];
				++counts[1][(k >> 11) & mask];
				++counts[2][k >> 22];
			}
			for (int pass = 0; pass < 3; ++pass) {
				auto &count = counts[pass];
				std::uint32_t sum = 0;
				for (auto &x : count) {
					auto n = x;
					x = sum, sum += n;
				}
				for (auto &&value : values) scratch[count[(std::uint32_t(key(value)) >> (11 * pass)) & mask]++] = std::move(value);
				values.swap(scratch);
			}
			return;
		}
	}
	using Counts = std::conditional_t<(Bits <= 11), std::array<std::size_t, buckets>, std::vector<std::size_t>>;
	Counts count = [] {
		if constexpr (Bits <= 11) return Counts{};
		else return Counts(buckets);
	}();
	for (int shift = 0; shift < 64; shift += Bits) {
		if (!((varying >> shift) & mask)) continue;
		std::fill(count.begin(), count.end(), 0);
		for (const auto &value : values) ++count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask];
		std::size_t sum = 0;
		for (auto &x : count) {
			auto n = x;
			x = sum, sum += n;
		}
		for (auto &&value : values) scratch[count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask]++] = std::move(value);
		values.swap(scratch);
	}
}

template <class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key key) {
	stable_radix_sort<8>(values, std::move(key));
}

namespace radix_sort_detail {
template <int Bits = 8, class T, class Key>
void sort_by_key(std::vector<T> &values, Key key) {
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	if constexpr (std::is_integral_v<K> && !std::is_same_v<K, bool> && sizeof(K) <= 8 && std::is_default_constructible_v<T>) {
		using U = std::make_unsigned_t<K>;
		constexpr U sign = std::is_signed_v<K> ? U(1) << (sizeof(K) * 8 - 1) : U(0);
		stable_radix_sort<Bits>(values, [&](const T &value) { return U(U(key(value)) ^ sign); });
	} else std::sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
}
}


#line 14 "components/sparse_weighted_blossom.hpp"

namespace weighted_matching_detail {

template <class T>
class SparseBlossom {
	enum Label : unsigned char { free_node, outer, inner };
	struct Edge { int v; T w; };
	struct Link { int u, v; };
	struct Arc { int child; Link edge; };
	struct Node {
		int parent = -1, base, group, first, last, size;
		Label label;
		T dual = 0, offset;
		Link incoming;
		std::vector<Arc> cycle;
	};
	struct Event { std::uint64_t when; int u, v; std::size_t next; };
	struct Slack { T key; int from, child[2]; };
	int n;
	std::vector<int> &mate;
	std::vector<Node> nodes;
	std::vector<std::size_t> start;
	std::vector<Edge> adj;
	std::vector<int> group, owner, position, next, available, queue, todo, heap;
	std::vector<unsigned char> scanned;
	std::vector<T> dual;
	std::vector<Slack> slack;
	std::vector<Link> path, work;
	std::vector<unsigned> seen;
	unsigned stamp = 0;
	T now = 0, limit, cutoff;
	std::size_t at = 0;
	static constexpr auto nil = std::size_t(-1);
	std::array<std::size_t, 64> bucket;
	std::vector<Event> events;

	void push(std::size_t i) {
		auto &e = events[i];
		int b = std::bit_width(e.when ^ std::uint64_t(now));
		e.next = std::exchange(bucket[b], i);
	}
	void schedule(T when, int u, int v) {
		if (when >= cutoff) return;
		assert(when >= now);
		events.push_back({std::uint64_t(when), u, v, nil});
		push(events.size() - 1);
	}
	bool pop(Link &e) {
		if (bucket[0] == nil) {
			int b = 1;
			while (b < 64 && bucket[b] == nil) ++b;
			if (b == 64) return false;
			auto first = std::exchange(bucket[b], nil);
			auto time = events[first].when;
			for (auto i = first; i != nil; i = events[i].next) time = std::min(time, events[i].when);
			now = T(time);
			for (auto i = first; i != nil;) {
				auto j = events[i].next;
				push(i);
				i = j;
			}
		}
		auto &item = events[bucket[0]];
		bucket[0] = item.next;
		e = {item.u, item.v};
		return true;
	}

	int top(int v) const { return owner[group[v]]; }
	int previous(int b) const {
		int v = mate[nodes[b].base];
		return v < 0 ? -1 : top(nodes[top(v)].incoming.u);
	}
	int ancestor(int a, int b) {
		if (!++stamp) std::fill(seen.begin(), seen.end(), 0), ++stamp;
		for (; a >= 0 || b >= 0; std::swap(a, b)) if (a >= 0) {
			if (seen[a] == stamp) return a;
			seen[a] = stamp;
			a = previous(a);
		}
		return -1;
	}
	template <class F>
	void each(int b, F visit) {
		for (int v = nodes[b].first;; v = next[v]) {
			visit(v);
			if (v == nodes[b].last) break;
		}
	}
	int heavy(int b) const {
		int best = nodes[b].cycle.front().child;
		for (auto &arc : nodes[b].cycle) if (nodes[arc.child].size > nodes[best].size) best = arc.child;
		return best;
	}
	void join(int b, bool initial) {
		Node &x = nodes[b];
		x.size = 0;
		for (auto &arc : x.cycle) {
			Node &y = nodes[arc.child];
			if (!x.size) x.first = y.first;
			else next[x.last] = y.first;
			x.last = y.last;
			x.size += y.size;
		}
		x.group = nodes[heavy(b)].group;
		if (!initial) {
			for (auto &arc : x.cycle) if (nodes[arc.child].group != x.group)
				each(arc.child, [&](int v) { group[v] = x.group; });
		}
		owner[x.group] = b;
	}

	static int branch(int v, int depth) { return unsigned(v) >> depth & 1; }
	void insert(int g, int v) {
		int *p = &heap[g];
		for (int d = 0; *p >= 0; ++d) {
			if (slack[v].key < slack[*p].key) {
				for (int k = 0; k < 2; ++k) slack[v].child[k] = slack[*p].child[k];
				std::swap(*p, v);
			}
			p = &slack[*p].child[branch(v, d)];
		}
		*p = v;
		slack[v].child[0] = slack[v].child[1] = -1;
	}
	void erase(int g, int v) {
		int *p = &heap[g];
		for (int d = 0; *p != v; ++d) p = &slack[*p].child[branch(v, d)];
		for (;;) {
			auto &s = slack[*p];
			int a = s.child[0], b = s.child[1];
			if (a < 0 && b < 0) { *p = -1; break; }
			int side = a < 0 || (b >= 0 && slack[b].key < slack[a].key);
			*p = s.child[side];
			for (int k = 0; k < 2; ++k) std::swap(slack[*p].child[k], s.child[k]);
			p = &slack[*p].child[side];
			*p = v;
		}
	}
	void relax(int u, int v, int b, T key) {
		auto &s = slack[v];
		if (s.from >= 0 && key >= s.key) return;
		int g = group[v];
		if (s.from >= 0) erase(g, v);
		s.from = u;
		s.key = key;
		insert(g, v);
		if (nodes[b].label == free_node && heap[g] == v) schedule(key + nodes[b].offset, b, -1);
	}
	void expose(int b) {
		auto &x = nodes[b];
		x.label = outer;
		if (b >= n) x.dual -= now;
		each(b, [&](int v) {
			dual[v] += x.offset + now;
			queue.push_back(v);
		});
	}
	void hide(int b, Link edge) {
		auto &x = nodes[b];
		x.label = inner;
		x.incoming = edge;
		x.offset -= now;
		if (b >= n) {
			x.dual += now;
			schedule(x.dual, -1, b);
		}
	}
	void grow(int b) {
		auto &x = nodes[b];
		if (x.parent != -1 || x.label != free_node) return;
		int v = heap[x.group];
		assert(v >= 0 && slack[v].key + x.offset == now);
		hide(b, {slack[v].from, v});
		expose(top(mate[x.base]));
	}

	void trace(int x, int root) {
		while (x != root) {
			int u = nodes[x].base, v = mate[u];
			if (v < 0) { assert(root == -1); break; }
			path.push_back({u, v});
			auto e = nodes[top(v)].incoming;
			path.push_back({e.v, e.u});
			x = top(e.u);
		}
	}
	void contract(int a, int b, Link edge, int root) {
		path.clear();
		trace(a, root);
		std::reverse(path.begin(), path.end());
		for (auto &e : path) std::swap(e.u, e.v);
		path.push_back(edge);
		trace(b, root);

		int id = available.back();
		available.pop_back();
		auto &x = nodes[id];
		x.parent = -1;
		x.base = nodes[root].base;
		x.dual = -now;
		x.label = outer;
		x.cycle.reserve(path.size());
		for (auto e : path) {
			int c = top(e.u);
			x.cycle.push_back({c, e});
			Node &y = nodes[c];
			y.parent = id;
			if (y.label == inner) {
				if (c >= n) y.dual -= now;
				each(c, [&](int v) {
					dual[v] += y.offset + 2 * now;
					queue.push_back(v);
				});
			} else if (c >= n) y.dual += now;
		}
		join(id, false);
	}
	int orient(int b, int child) {
		auto &cycle = nodes[b].cycle;
		int k = 0;
		while (cycle[k].child != child) ++k;
		if (k & 1) {
			std::reverse(cycle.begin() + 1, cycle.end());
			Link first = cycle[0].edge;
			for (int i = 0; i < int(cycle.size()); ++i) {
				const auto e = i + 1 == int(cycle.size()) ? first : cycle[i + 1].edge;
				cycle[i].edge = {e.v, e.u};
			}
			k = int(cycle.size()) - k;
		}
		return k;
	}
	void expand(int b) {
		auto &x = nodes[b];
		if (x.parent != -1 || x.label != inner) return;
		int entry = -1, pos = position[x.incoming.v];
		for (const auto &arc : x.cycle) {
			const auto &child = nodes[arc.child];
			if (position[child.first] <= pos && pos <= position[child.last]) {
				entry = arc.child;
				break;
			}
		}
		assert(entry >= 0);
		int k = orient(b, entry);
		for (auto &arc : x.cycle) {
			Node &c = nodes[arc.child];
			c.parent = -1;
			c.offset = x.offset + now;
			owner[c.group] = arc.child;
			if (c.group != x.group) {
				heap[c.group] = -1;
				each(arc.child, [&](int v) {
					group[v] = c.group;
					if (slack[v].from >= 0) {
						erase(x.group, v);
						insert(c.group, v);
					}
				});
			}
		}
		for (int i = 0; i < k; i += 2) {
			auto e = x.cycle[i].edge;
			hide(x.cycle[i].child, {e.v, e.u});
			expose(x.cycle[i + 1].child);
		}
		hide(entry, x.incoming);
		for (int i = k + 1; i < int(x.cycle.size()); ++i) {
			int c = x.cycle[i].child;
			nodes[c].label = free_node;
			int v = heap[nodes[c].group];
			if (v >= 0) schedule(slack[v].key + nodes[c].offset, c, -1);
		}
		std::vector<Arc>().swap(x.cycle);
		x.parent = -2;
		available.push_back(b);
	}

	void flip(Link e) {
		mate[e.u] = e.v;
		mate[e.v] = e.u;
	}
	void augment(int a, int b, Link edge) {
		path.clear();
		trace(a, -1);
		trace(b, -1);
		path.push_back(edge);
		work.clear();
		for (std::size_t i = 1; i < path.size() - 1; i += 2) {
			auto e = path[i];
			flip(e);
			work.push_back({top(e.u), e.u});
			work.push_back({top(e.v), e.v});
		}
		flip(edge);
		work.push_back({a, edge.u});
		work.push_back({b, edge.v});
		while (!work.empty()) {
			auto [stop, v] = work.back();
			work.pop_back();
			for (int c = v; c != stop;) {
				int id = nodes[c].parent;
				auto &x = nodes[id];
				int k = orient(id, c);
				for (int i = 0; i < k; i += 2) {
					auto e = x.cycle[i].edge;
					flip(e);
					work.push_back({x.cycle[i].child, e.u});
					work.push_back({x.cycle[i + 1].child, e.v});
				}
				std::rotate(x.cycle.begin(), x.cycle.begin() + k, x.cycle.end());
				x.base = v;
				c = id;
			}
		}
	}
	void prepare(int b) {
		todo.clear();
		todo.push_back(b);
		while (!todo.empty()) {
			int x = todo.back();
			todo.pop_back();
			if (x < 0) join(~x, true);
			else if (x >= n) {
				todo.push_back(~x);
				for (auto &arc : nodes[x].cycle) todo.push_back(arc.child);
			}
		}
		Node &x = nodes[b];
		x.offset = 0;
		x.label = free_node;
		owner[x.group] = b;
		if (b >= n) {
			int index = 0;
			each(b, [&](int v) { group[v] = x.group; position[v] = index++; });
		} else group[b] = b;
		if (mate[x.base] < 0) expose(b);
	}
	void finish() {
		limit -= now;
		for (int b = 0; b < 2 * n; ++b) if (nodes[b].parent == -1) {
			Node &x = nodes[b];
			T delta = x.label == outer ? -now : x.label == inner ? x.offset + now : x.offset;
			if (b >= n && x.label != free_node) x.dual += x.label == inner ? -now : now;
			each(b, [&](int v) { dual[v] += delta; });
		}
	}
	template <class Edges>
	bool step(const Edges &initial) {
		if (!limit) return false;
		now = 0;
		while (at < initial.size() && (mate[initial[at].u] >= 0 || mate[initial[at].v] >= 0)) ++at;
		cutoff = at < initial.size() ? limit - initial[at].w : limit;
		assert(cutoff >= 0);
		if (!cutoff) {
			flip({initial[at].u, initial[at].v});
			++at;
			return true;
		}
		bucket.fill(nil);
		events.clear();
		queue.clear();
		for (int v = 0; v < n; ++v) {
			scanned[v] = 0;
			heap[v] = slack[v].from = -1;
		}
		for (int b = 0; b < 2 * n; ++b)
			if (nodes[b].parent == -1) prepare(b);
		std::size_t head = 0;
		for (;;) {
			while (head < queue.size()) {
				int u = queue[head++], a = top(u);
				const T minimum = dual[u] + limit - 2 * cutoff;
				scanned[u] = 1;
				for (auto i = start[u]; i < start[u + 1]; ++i) {
					auto [v, weight] = adj[i];
					if (weight <= minimum) break;
					T cost = dual[u] + dual[v] - weight;
					if (cost >= 2 * cutoff) continue;
					int b = top(v);
					if (a == b) continue;
					if (nodes[b].label != outer) {
						if (cost < cutoff) relax(u, v, b, cost);
					} else if (scanned[v]) schedule(cost / 2, u, v);
				}
			}
			Link e;
			if (!pop(e)) {
				if (cutoff == limit) return false;
				now = cutoff;
				e = {initial[at].u, initial[at].v};
				++at;
			}
			if (e.u < 0) expand(e.v);
			else if (e.v < 0) grow(e.u);
			else {
				int a = top(e.u), b = top(e.v);
				if (a == b) continue;
				int root = ancestor(a, b);
				if (root < 0) {
					finish();
					augment(a, b, e);
					return true;
				}
				contract(a, b, e, root);
			}
		}
	}
public:
	template <class Edges>
	SparseBlossom(int n, const Edges &edges, std::vector<int> &mate, T maximum)
		: n(n), mate(mate), nodes(2 * n), start(n + 1), adj(2 * edges.size()), group(n), owner(n),
		  position(n), next(n), heap(n), scanned(n), dual(n, maximum), slack(n), seen(2 * n), limit(maximum) {
		for (auto &e : edges) ++start[e.u], ++start[e.v];
		for (int v = 1; v <= n; ++v) start[v] += start[v - 1];
		for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
			const auto &e = *it;
			adj[--start[e.u]] = {e.v, T(e.w) * 2};
			adj[--start[e.v]] = {e.u, T(e.w) * 2};
		}
		for (int v = 0; v < n; ++v) {
			auto &x = nodes[v];
			x.base = x.first = x.last = x.group = v;
			x.size = 1;
			nodes[v + n].parent = -2;
			available.push_back(v + n);
		}
		while (step(edges)) {}
	}
};

template <class Edge>
void sparse_solve(int n, std::vector<Edge> &edges, std::vector<int> &mate) {
	if (edges.empty()) return;
	stable_radix_sort<10>(edges, [](const Edge &e) { return ~std::uint64_t(e.w); });
	const std::int64_t maximum = edges.front().w;
	if (maximum <= std::numeric_limits<std::int32_t>::max() / 16)
		SparseBlossom<std::int32_t>(n, edges, mate, std::int32_t(maximum));
	else if (maximum <= std::numeric_limits<std::int64_t>::max() / 16)
		SparseBlossom<std::int64_t>(n, edges, mate, maximum);
	else SparseBlossom<__int128_t>(n, edges, mate, maximum);
}
}


#line 1 "components/weighted_blossom.hpp"



#line 1 "components/default_init_allocator.hpp"



#line 5 "components/default_init_allocator.hpp"
#include <new>

template <class T>
struct DefaultInitAllocator : std::allocator<T> {
	template <class U>
	struct rebind {
		using other = DefaultInitAllocator<U>;
	};
	DefaultInitAllocator() = default;
	template <class U>
	DefaultInitAllocator(const DefaultInitAllocator<U> &) noexcept {}
	template <class U>
	void construct(U *p) { ::new (static_cast<void *>(p)) U; }
};


#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 11 "components/weighted_blossom.hpp"
#include <span>
#line 14 "components/weighted_blossom.hpp"

namespace weighted_matching_detail {
template <class T> class Blossom {
	struct Edge { int u, v; T weight; };
	int n, stride, nodes;
	std::size_t head = 0;
	std::uint32_t stamp = 0;
	std::vector<Edge, DefaultInitAllocator<Edge>> graph;
	std::vector<T> dual, best, twice;
	T elapsed = 0;
	std::vector<int> match, base, parent, slack, queue, adjacent;
	std::vector<int, DefaultInitAllocator<int>> from;
	std::vector<std::size_t> start;
	std::vector<int> state;
	std::vector<std::uint32_t> seen;
	std::vector<std::vector<int>> children;
	Edge &edge(int u, int v) { return graph[std::size_t(u) * stride + v]; }
	int &child(int b, int v) { return from[std::size_t(b - n - 1) * (n + 1) + v]; }
	T gap(const Edge &e) const { return dual[e.u] + dual[e.v] - e.weight * 2; }
	void relax(int u, int b, T d) {
		if (state[b] == 1) return;
		T value = d + elapsed + (state[b] == 0 ? elapsed : 0);
		if (!slack[b] || value < best[b]) slack[b] = u, best[b] = value;
	}
	void reset_slack(int b) {
		slack[b] = 0;
		for (int u = 1; u <= n; ++u)
			if (base[u] != b && state[base[u]] == 0 && edge(u, b).weight > 0) relax(u, b, gap(edge(u, b)));
	}
	void enqueue(int b) {
		if (b <= n) queue.push_back(b);
		else for (int c : children[b]) enqueue(c);
	}
	void set_base(int b, int root) {
		base[b] = root;
		if (b > n) for (int c : children[b]) set_base(c, root);
	}
	int orient(int b, int c) {
		auto &list = children[b];
		int p = std::find(list.begin(), list.end(), c) - list.begin();
		assert(p < int(list.size()));
		if (p & 1) { std::reverse(list.begin() + 1, list.end()); p = int(list.size()) - p; }
		return p;
	}
	void set_match(int b, int v) {
		Edge e = edge(b, v);
		match[b] = e.v;
		if (b <= n) return;
		int c = child(b, e.u), p = orient(b, c);
		auto &list = children[b];
		for (int i = 0; i < p; ++i) set_match(list[i], list[i ^ 1]);
		set_match(c, v);
		std::rotate(list.begin(), list.begin() + p, list.end());
	}
	void augment(int u, int v) {
		while (u) {
			int next = base[match[u]];
			set_match(u, v);
			if (!next) break;
			u = base[parent[next]];
			set_match(next, u);
			v = next;
		}
	}
	int lca(int u, int v) {
		if (!++stamp) std::fill(seen.begin(), seen.end(), 0), ++stamp;
		for (; u || v; std::swap(u, v)) if (u) {
			if (seen[u] == stamp) return u;
			seen[u] = stamp;
			u = base[match[u]];
			if (u) u = base[parent[u]];
		}
		return 0;
	}
	void contract(int u, int v, int root) {
		int b = n + 1;
		while (b <= nodes && base[b]) ++b;
		nodes = std::max(nodes, b);
		dual[b] = 0; state[b] = 0; match[b] = match[root];
		auto &list = children[b];
		list.clear(); list.push_back(root);
		for (int x = u; x != root;) {
			int y = base[match[x]];
			list.push_back(x); list.push_back(y); enqueue(y);
			x = base[parent[y]];
		}
		std::reverse(list.begin() + 1, list.end());
		for (int x = v; x != root;) {
			int y = base[match[x]];
			list.push_back(x); list.push_back(y); enqueue(y);
			x = base[parent[y]];
		}
		set_base(b, b);
		for (int x = 1; x <= nodes; ++x) edge(b, x) = edge(x, b) = Edge{};
		std::fill_n(from.begin() + std::size_t(b - n - 1) * (n + 1), n + 1, 0);
		for (int c : list) {
			for (int x = 1; x <= nodes; ++x) if (edge(c, x).weight > 0) {
				if (!edge(b, x).weight || gap(edge(c, x)) < gap(edge(b, x))) {
					edge(b, x) = edge(c, x); edge(x, b) = edge(x, c);
				}
			}
			if (c <= n) child(b, c) = c;
			else for (int x = 1; x <= n; ++x) if (child(c, x)) child(b, x) = c;
		}
		reset_slack(b);
	}
	void expand(int b) {
		for (int c : children[b]) set_base(c, c);
		int entry = child(b, edge(b, parent[b]).u), p = orient(b, entry);
		auto &list = children[b];
		for (int i = 0; i < p; i += 2) {
			int u = list[i], v = list[i + 1];
			parent[u] = edge(v, u).u;
			state[u] = 1; state[v] = 0; slack[u] = 0;
			reset_slack(v); enqueue(v);
		}
		state[entry] = 1; parent[entry] = parent[b]; slack[entry] = 0;
		for (int i = p + 1; i < int(list.size()); ++i) {
			state[list[i]] = -1; reset_slack(list[i]);
		}
		base[b] = 0;
	}
	bool found(const Edge &e) {
		int u = base[e.u], v = base[e.v];
		if (state[v] == -1) {
			parent[v] = e.u; state[v] = 1;
			int next = base[match[v]];
			assert(next);
			slack[v] = slack[next] = 0; state[next] = 0; enqueue(next);
		} else if (state[v] == 0) {
			int root = lca(u, v);
			if (!root) { augment(u, v); augment(v, u); return true; }
			contract(u, v, root);
		}
		return false;
	}
#if CP_GCC_X86
	[[gnu::optimize("O3")]]
#endif
	bool bulk(int u) {
		const T *row = twice.data() + std::size_t(u) * (n + 1);
		const T label = dual[u], time = elapsed;
		const int size = n;
		int tight = 0;
		for (int v = 1; v <= size; ++v) {
			T d = label + dual[v] - row[v];
			T key = d + time + (state[v] == 0 ? time : 0);
			int active = int(row[v] > 0) & (state[v] != 1) & (base[v] == v);
			int update = active & (int(slack[v] == 0) | (key < best[v]));
			best[v] = update ? key : best[v];
			slack[v] = update ? u : slack[v];
			tight |= active & (d == 0);
		}
		if (tight) return false;
		for (int b = n + 1; b <= nodes; ++b) {
			if (base[b] != b || b == base[u] || state[b] == 1 || !edge(u, b).weight) continue;
			T d = gap(edge(u, b));
			if (!d) return false;
			relax(u, b, d);
		}
		return true;
	}
	bool step() {
		elapsed = 0;
		std::fill(state.begin(), state.end(), -1);
		std::fill(slack.begin(), slack.end(), 0);
		queue.clear(); head = 0;
		for (int b = 1; b <= nodes; ++b) if (base[b] == b && !match[b]) {
			parent[b] = 0; state[b] = 0; enqueue(b);
		}
		if (queue.empty()) return false;
		for (;;) {
			while (head < queue.size()) {
				int u = queue[head++];
				if (state[base[u]] != 0) continue;
				if (!twice.empty() && bulk(u)) continue;
				for (std::size_t i = start[u]; i < start[u + 1]; ++i) {
					int v = adjacent[i];
					if (base[u] == base[v]) continue;
					T d = dual[u] + dual[v] - edge(u, v).weight * 2;
					if (!d) { if (found(edge(u, v))) return true; }
					else relax(u, base[v], d);
				}
			}
			T delta = std::numeric_limits<T>::max() / 2;
			for (int b = n + 1; b <= nodes; ++b)
				if (base[b] == b && state[b] == 1) delta = std::min(delta, dual[b] / 2);
			for (int b = 1; b <= nodes; ++b) if (base[b] == b && slack[b]) {
				T d = gap(edge(slack[b], b));
				if (state[b] == -1) delta = std::min(delta, d);
				else if (state[b] == 0) delta = std::min(delta, d / 2);
			}
			for (int u = 1; u <= n; ++u) {
				if (state[base[u]] == 0) {
					if (dual[u] <= delta) return false;
					dual[u] -= delta;
				} else if (state[base[u]] == 1) dual[u] += delta;
			}
			for (int b = n + 1; b <= nodes; ++b) if (base[b] == b) {
				if (state[b] == 0) dual[b] += delta * 2;
				else if (state[b] == 1) dual[b] -= delta * 2;
			}
			elapsed += delta;
			queue.clear(); head = 0;
			for (int b = 1; b <= nodes; ++b)
				if (base[b] == b && slack[b] && base[slack[b]] != b && !gap(edge(slack[b], b)))
					if (found(edge(slack[b], b))) return true;
			for (int b = n + 1; b <= nodes; ++b)
				if (base[b] == b && state[b] == 1 && !dual[b]) expand(b);
		}
	}
public:
	Blossom(int n, std::span<const std::int64_t> weights, T maximum)
		: n(n), stride(n + n / 2 + 1), nodes(n), graph(std::size_t(stride) * stride), dual(stride), best(stride),
		match(stride), base(stride), parent(stride), slack(stride), from(std::size_t(n / 2) * (n + 1)),
		start(n + 2), state(stride, -1), seen(stride), children(stride) {
		for (int u = 1; u <= n; ++u) {
			base[u] = u; dual[u] = maximum;
			start[u] = adjacent.size();
			for (int v = 1; v <= n; ++v) {
				T weight = T(weights[std::size_t(u - 1) * n + v - 1]);
				edge(u, v) = Edge{u, v, weight};
				if (weight > 0) adjacent.push_back(v);
			}
		}
		start[n + 1] = adjacent.size();
		queue.reserve(n);
		if (n >= 32 && adjacent.size() >= std::size_t(n) * n / 8) {
			twice.resize(std::size_t(n + 1) * (n + 1));
			for (int u = 1; u <= n; ++u)
				for (int v = 1; v <= n; ++v) twice[std::size_t(u) * (n + 1) + v] = 2 * edge(u, v).weight;
		}
	}
	void solve(std::vector<int> &mate) {
		while (step()) {}
		for (int u = 1; u <= n; ++u) mate[u - 1] = match[u] ? match[u] - 1 : -1;
	}
};
}


#line 11 "graph/general_weighted_matching.hpp"
#include <deque>
#line 16 "graph/general_weighted_matching.hpp"

class GeneralWeightedMatching {
public:
	using weight_type = std::int64_t;
	using total_type = __int128_t;
private:
	struct Edge { int u, v; weight_type w; };
	struct Record {
		Edge edge;
		std::size_t child[2]{};
	};
	struct Index {
		std::vector<std::size_t> root;
		std::deque<Record> records;
		explicit Index(int n) : root(n) {}
	};
	static constexpr int matrix_limit = 512;
	int n;
	std::vector<weight_type> weights;
	std::unique_ptr<Index> index;
	std::size_t count = 0, at_maximum = 0;
	weight_type maximum = 0;
	total_type total = 0;
	int cardinality = 0;
	bool built = true;
	static int checked_size(int n) { assert(0 <= n && n <= (std::numeric_limits<int>::max() - 1) / 2); return n; }
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < n); }

	void add_sparse(int u, int v, weight_type w) {
		if (u > v) std::swap(u, v);
		auto *slot = &index->root[u];
		auto &records = index->records;
		for (unsigned key = unsigned(v); *slot; key >>= 1) {
			Record &record = records[*slot - 1];
			if (record.edge.v == v) {
				if (w > record.edge.w) record.edge.w = w, built = false;
				return;
			}
			slot = &record.child[key & 1];
		}
		if (count == records.size()) records.emplace_back();
		records[count] = Record{Edge{u, v, w}};
		*slot = ++count;
		built = false;
	}

	static void dense(int n, const std::vector<weight_type> &weights, weight_type maximum, std::vector<int> &mate) {
		std::int64_t bound = 4 * (std::int64_t(n) + 1);
		if (maximum <= std::numeric_limits<int>::max() / bound)
			weighted_matching_detail::Blossom<int>(n, weights, int(maximum)).solve(mate);
		else if (maximum <= std::numeric_limits<std::int64_t>::max() / bound)
			weighted_matching_detail::Blossom<std::int64_t>(n, weights, maximum).solve(mate);
		else weighted_matching_detail::Blossom<__int128_t>(n, weights, maximum).solve(mate);
	}

	static void pseudoforest(int n, const std::vector<Edge> &edges, std::vector<int> &mate) {
		std::vector<weight_type> gain(n);
		int omit = -1;
		if (int(edges.size()) == n) {
			for (int i = 0; i < n; ++i) if (gain[edges[i].v]++) { omit = i; break; }
			std::fill(gain.begin(), gain.end(), 0);
		}
		auto run = [&](std::vector<int> &partner, int x, int y) {
			total_type sum = 0;
			for (int i = int(edges.size()); i-- > 0;) {
				auto [u, v, w] = edges[i];
				if (i == omit || u == x || v == x || u == y || v == y) continue;
				if (gain[u] < w - gain[v]) gain[u] = w - gain[v], partner[u] = v;
			}
			for (int u = 0; u < n; ++u) {
				sum += gain[u];
				if (partner[u] > u) partner[partner[u]] = u;
			}
			return sum;
		};
		const total_type without = run(mate, -1, -1);
		if (omit == -1) return;
		auto [u, v, w] = edges[omit];
		std::fill(gain.begin(), gain.end(), 0);
		std::vector<int> other(n, -1);
		if (w + run(other, u, v) > without) {
			other[u] = v; other[v] = u;
			mate.swap(other);
		}
	}

	static constexpr int sparse_limit = 96;

	static void solve(int n, std::vector<Edge> &edges, std::vector<int> &mate) {
		if (edges.size() <= std::size_t(n)) return pseudoforest(n, edges, mate);
		weight_type lo = edges.front().w, hi = lo;
		for (const auto &e : edges) lo = std::min(lo, e.w), hi = std::max(hi, e.w);
		if (lo == hi && edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2)) {
			GeneralMatching graph(n);
			graph.reserve(edges.size());
			for (const auto &e : edges) graph.add_edge(e.u, e.v);
			graph.build();
			mate.swap(graph.mate);
			return;
		}
		if (n >= sparse_limit) return weighted_matching_detail::sparse_solve(n, edges, mate);
		std::vector<weight_type> matrix(std::size_t(n) * n);
		for (auto [u, v, w] : edges) matrix[std::size_t(u) * n + v] = matrix[std::size_t(v) * n + u] = w;
		dense(n, matrix, hi, mate);
	}

	void components() {
		std::vector<std::size_t> start;
		std::vector<std::pair<int, weight_type>> adj;
		if (index) {
			start.resize(n + 1);
			adj.resize(count * 2);
			for (std::size_t i = 0; i < count; ++i) {
				const auto &edge = index->records[i].edge;
				++start[edge.u]; ++start[edge.v];
			}
			for (int i = 1; i <= n; ++i) start[i] += start[i - 1];
			for (std::size_t i = 0; i < count; ++i) {
				auto [u, v, w] = index->records[i].edge;
				adj[--start[u]] = {v, w};
				adj[--start[v]] = {u, w};
			}
		}
		auto each = [&](int u, const auto &visit) {
			if (index) {
				for (std::size_t j = start[u]; j < start[u + 1]; ++j) visit(adj[j].first, adj[j].second);
			} else {
				const weight_type *row = weights.data() + std::size_t(u) * n;
				for (int v = 0; v < n; ++v) if (row[v]) visit(v, row[v]);
			}
		};
		std::fill(mate.begin(), mate.end(), -1);
		std::vector<int> id(n, -1), vertices, local;
		std::vector<Edge> edges;
		for (int root = 0; root < n; ++root) if (id[root] == -1) {
			vertices.clear();
			id[root] = 0;
			vertices.push_back(root);
			for (std::size_t i = 0; i < vertices.size() && vertices.size() < std::size_t(n); ++i)
				each(vertices[i], [&](int v, weight_type) {
					if (id[v] == -1) {
						id[v] = int(vertices.size());
						vertices.push_back(v);
					}
				});
			const int k = int(vertices.size());
			if (k <= 1) continue;
			if (k == n && n < sparse_limit && at_maximum != count && count > std::size_t(n)) {
				dense(n, weights, maximum, mate);
				for (int u = 0; u < n; ++u) if (u < mate[u]) {
					total += weights[std::size_t(u) * n + mate[u]];
					++cardinality;
				}
				return;
			}
			edges.clear();
			if (k == n) edges.reserve(count);
			for (int i = 0; i < k; ++i) each(vertices[i], [&](int v, weight_type w) {
				if (i < id[v]) edges.push_back({i, id[v], w});
			});
			if (k == n) decltype(adj){}.swap(adj);
			local.assign(k, -1);
			solve(k, edges, local);
			for (int i = 0; i < k; ++i) if (local[i] >= 0) mate[vertices[i]] = vertices[local[i]];
			for (auto [u, v, w] : edges) if (local[u] == v) total += w, ++cardinality;
		}
	}
public:
	std::vector<int> mate;
	explicit GeneralWeightedMatching(int n = 0)
		: n(checked_size(n)), weights(n <= matrix_limit ? std::size_t(n) * n : 0),
		  index(n > matrix_limit ? std::make_unique<Index>(n) : nullptr), mate(n, -1) {}
	GeneralWeightedMatching(const GeneralWeightedMatching &other)
		: n(other.n), weights(other.weights), index(other.index ? std::make_unique<Index>(*other.index) : nullptr),
		  count(other.count), at_maximum(other.at_maximum), maximum(other.maximum), total(other.total),
		  cardinality(other.cardinality), built(other.built), mate(other.mate) {}
	GeneralWeightedMatching &operator=(const GeneralWeightedMatching &other) {
		if (this != &other) GeneralWeightedMatching(other).swap(*this);
		return *this;
	}
	GeneralWeightedMatching(GeneralWeightedMatching &&other) noexcept : GeneralWeightedMatching() { swap(other); }
	GeneralWeightedMatching &operator=(GeneralWeightedMatching &&other) noexcept {
		if (this != &other) { GeneralWeightedMatching moved(std::move(other)); swap(moved); }
		return *this;
	}
	int size() const { return n; }
	void add_edge(int u, int v, weight_type weight) {
		vertex(u); vertex(v);
		if (u == v || weight <= 0) return;
		if (n > matrix_limit) return add_sparse(u, v, weight);
		auto &current = weights[std::size_t(u) * n + v];
		if (weight <= current) return;
		count += current == 0;
		if (weight > maximum) maximum = weight, at_maximum = 1;
		else at_maximum += weight == maximum;
		current = weights[std::size_t(v) * n + u] = weight;
		built = false;
	}
	total_type build() {
		if (built) return total;
		total = 0; cardinality = 0;
		components();
		built = true; return total;
	}
	total_type weight() const { assert(built); return total; }
	int matching_size() const { assert(built); return cardinality; }
	std::vector<std::pair<int, int>> edges() const {
		assert(built);
		std::vector<std::pair<int, int>> result; result.reserve(cardinality);
		for (int u = 0; u < n; ++u) if (u < mate[u]) result.emplace_back(u, mate[u]);
		return result;
	}
	void clear() {
		std::fill(weights.begin(), weights.end(), 0);
		if (index) std::fill(index->root.begin(), index->root.end(), 0);
		std::fill(mate.begin(), mate.end(), -1);
		count = at_maximum = 0;
		maximum = 0; total = 0; cardinality = 0; built = true;
	}
	void swap(GeneralWeightedMatching &other) noexcept {
		using std::swap;
		swap(n, other.n); weights.swap(other.weights); swap(maximum, other.maximum);
		index.swap(other.index); swap(count, other.count); swap(at_maximum, other.at_maximum);
		swap(total, other.total); swap(cardinality, other.cardinality); swap(built, other.built); mate.swap(other.mate);
	}
};


#line 4 "test/general_weighted_matching.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n), in.read(m);
	GeneralWeightedMatching graph(n);
	while (m--) {
		int u = 0, v = 0;
		std::int64_t weight = 0;
		in.read(u), in.read(v), in.read(weight);
		graph.add_edge(u, v, weight);
	}
	auto weight = graph.build();
	out.write(graph.matching_size()); out.write(' '); out.println(weight);
	for (auto [u, v] : graph.edges()) { out.write(u); out.write(' '); out.println(v); }
}
