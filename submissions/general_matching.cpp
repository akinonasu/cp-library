#line 1 "test/general_matching.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/general_matching"
#line 1 "graph/general_matching.hpp"



#line 1 "components/incremental_tree_union.hpp"



#include <algorithm>
#include <array>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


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
		for (const auto &block : blocks)
			for (int i = 0; i < block.size; ++i) nodes[block.vertices[i]].block = -1;
		nodes[0] = {.group = 0, .last = 0, .top = 0};
		blocks.clear();
		blocks.emplace_back(-1);
		append(0, 0, true);
	}
	void grow(int p, int v) {
		assert(nodes[v].block < 0);
		nodes[v] = {.parent = p, .group = v, .last = v, .top = v};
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
			const int initial_count = count;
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
						if (count == initial_count && vertices.size() >= std::size_t(n) / 4) return -1;
						vertices.push_back(v);
						index[v] = static_cast<int>(vertices.size());
					}
				}
				int size = static_cast<int>(vertices.size());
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
	bool augment_short() {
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
		if (first != input.begin()) {
			for (auto it = first; it != input.end(); ++it) {
				auto [u, v] = *it;
				int a = mate[u], b = mate[v];
				if (a < 0 || b < 0) continue;
				int x = neighbor[a], y = neighbor[b];
				if (x < 0 || y < 0 || x == y || mate[x] >= 0 || mate[y] >= 0 || a == v) continue;
				mate[a] = x, mate[x] = a;
				mate[b] = y, mate[y] = b;
				mate[u] = v, mate[v] = u;
				if (++cardinality == n / 2) return true;
			}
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
		const bool dense = input.size() / 8 >= std::size_t(n) && cardinality >= n / 2 - n / 8;
		const bool sparse = input.size() <= std::size_t(n) && cardinality >= n / 4 && cardinality <= n / 3;
		if ((dense || sparse) && augment_short()) return cardinality;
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


#line 1 "components/fast_io_bulk.hpp"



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


#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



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
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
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
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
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
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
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
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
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


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 8 "components/fast_io_bulk.hpp"
#include <span>
#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 5 "test/general_matching.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n);
	in.read(m);
	GeneralMatching g(n);
	g.reserve(m);
	read_unsigned_records<2>(in, m, [&](int u, int v) { g.add_edge(u, v); });
	out.println(g.build());
	const auto matching = g.edges();
	write_unsigned_records<2>(out, matching.size(), [&](std::size_t i) {
		return std::array{matching[i].first, matching[i].second};
	});
}
