#ifndef GENERAL_MATCHING_HPP
#define GENERAL_MATCHING_HPP

#include "../components/incremental_tree_union.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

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

#endif
