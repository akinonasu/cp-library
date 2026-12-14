#line 1 "test/general_matching.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/general_matching"
#line 1 "graph/general_matching.hpp"



#line 1 "components/incremental_tree_union.hpp"



#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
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


#line 7 "graph/general_matching.hpp"
#include <cstddef>
#include <cstdint>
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
			std::vector<int> fixed(n + 1);
			int pairs = 0;
			for (std::size_t i = 0; i < queue.size(); ++i) {
				int u = queue[i];
				if (degree[u] != 1) continue;
				int e = start[u];
				while (fixed[to[e]]) ++e;
				int v = to[e];
				fixed[u] = v;
				fixed[v] = u;
				degree[u] = degree[v] = 0;
				for (int j = start[v]; j < start[v + 1]; ++j) {
					int w = to[j];
					if (!fixed[w] && --degree[w] == 1) queue.push_back(w);
				}
				++pairs;
			}
			int end = 0;
			for (int v = 1; v <= n; ++v) {
				int begin = start[v];
				start[v] = end;
				if (fixed[v]) mate[v] = fixed[v];
				else {
					if (fixed[mate[v]]) mate[v] = 0;
					for (int e = begin; e < start[v + 1]; ++e) if (!fixed[to[e]]) to[end++] = to[e];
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
				if (size == active) return -1;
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
		int solve(int count) {
			int forced = peel();
			if (forced) {
				count = forced;
				active = 0;
				for (int v = 1; v <= n; ++v) if (start[v] != start[v + 1]) {
					++active;
					if (!mate[v]) {
						for (int e = start[v]; e < start[v + 1]; ++e) if (!mate[to[e]]) {
							mate[v] = to[e];
							mate[to[e]] = v;
							break;
						}
					}
				}
				for (int v = 1; v <= n; ++v) if (start[v] != start[v + 1] && v < mate[v]) ++count;
			}
			int bound = forced + active / 2;
			if (count == bound) return count;
			count = augment_length_three(count, bound);
			if (count == bound) return count;
			return solve_phases(count, bound, true);
		}
	};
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


#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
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


#line 4 "test/general_matching.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n);
	in.read(m);
	GeneralMatching g(n);
	g.reserve(m);
	for (int i = 0, u = 0, v = 0; i < m; ++i) {
		in.read(u);
		in.read(v);
		g.add_edge(u, v);
	}
	out.write(g.build());
	out.write('\n');
	for (auto [u, v] : g.edges()) {
		out.write(u);
		out.write(' ');
		out.write(v);
		out.write('\n');
	}
}
