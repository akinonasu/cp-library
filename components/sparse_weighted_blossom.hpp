#ifndef SPARSE_WEIGHTED_BLOSSOM_HPP
#define SPARSE_WEIGHTED_BLOSSOM_HPP

#include "radix_sort.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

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
	Link endpoint;
	T now = 0, cutoff;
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
	void enqueue(int v) {
		if (dual[v] < cutoff) cutoff = dual[v], endpoint = {v, -1};
		queue.push_back(v);
	}
	void expose(int b) {
		auto &x = nodes[b];
		x.label = outer;
		if (b >= n) x.dual -= now;
		each(b, [&](int v) {
			dual[v] += x.offset + now;
			enqueue(v);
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
					enqueue(v);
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
		if (b >= 0) trace(b, -1);
		path.push_back(edge);
		work.clear();
		for (std::size_t i = 1; i < path.size() - 1; i += 2) {
			auto e = path[i];
			flip(e);
			work.push_back({top(e.u), e.u});
			work.push_back({top(e.v), e.v});
		}
		if (b >= 0) flip(edge);
		else mate[edge.u] = -1;
		work.push_back({a, edge.u});
		if (b >= 0) work.push_back({b, edge.v});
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
	}
	void finish() {
		for (int b = 0; b < 2 * n; ++b) if (nodes[b].parent == -1) {
			Node &x = nodes[b];
			T delta = x.label == outer ? -now : x.label == inner ? x.offset + now : x.offset;
			if (b >= n && x.label != free_node) x.dual += x.label == inner ? -now : now;
			each(b, [&](int v) { dual[v] += delta; });
		}
	}
	void complete(int root, const T *matrix) {
		now = 0;
		cutoff = dual[root];
		endpoint = {root, -1};
		bucket.fill(nil);
		events.clear();
		queue.clear();
		for (int v = 0; v < n; ++v) {
			scanned[v] = 0;
			heap[v] = slack[v].from = -1;
		}
		for (int b = 0; b < 2 * n; ++b)
			if (nodes[b].parent == -1) prepare(b);
		expose(top(root));
		std::size_t head = 0;
		while (now < cutoff) {
			while (head < queue.size()) {
				int u = queue[head++], a = top(u);
				scanned[u] = 1;
				auto scan = [&](int v, T w) {
					const T cost = dual[u] + dual[v] - w;
					if (cost >= 2 * cutoff) return;
					const int b = top(v);
					if (a == b) return;
					if (nodes[b].label == outer) {
						if (scanned[v]) schedule(cost / 2, u, v);
					} else if (cost < cutoff) {
						if (mate[nodes[b].base] < 0) cutoff = cost, endpoint = {u, v};
						else relax(u, v, b, cost);
					}
				};
				if (matrix) {
					const T *w = matrix + n * u;
					for (int v = 0; v < n; ++v) if (w[v]) scan(v, 2 * w[v]);
				} else {
					for (auto j = start[u]; j < start[u + 1]; ++j) scan(adj[j].v, adj[j].w);
				}
			}
			Link e;
			if (!pop(e) || now >= cutoff) break;
			if (e.u < 0) expand(e.v);
			else if (e.v < 0) grow(e.u);
			else {
				int a = top(e.u), b = top(e.v);
				if (a != b) contract(a, b, e, ancestor(a, b));
			}
		}
		now = cutoff;
		finish();
		augment(top(endpoint.u), endpoint.v < 0 ? -1 : top(endpoint.v), endpoint);
	}
	void initialize() {
		for (int v = 0; v < n; ++v) {
			auto &x = nodes[v];
			x.base = x.first = x.last = x.group = v;
			x.size = 1;
			nodes[v + n].parent = -2;
			available.push_back(v + n);
		}
	}
public:
	SparseBlossom(int n, std::vector<int> &mate, std::vector<T> price, const T *matrix)
		: n(n), mate(mate), nodes(2 * n), group(n), owner(n), position(n), next(n), heap(n),
		  scanned(n), dual(std::move(price)), slack(n), seen(2 * n) {
		initialize();
		for (int v = 0; v < n; ++v) if (mate[v] < 0 && dual[v] > 0) complete(v, matrix);
	}
	template <class Edges>
	SparseBlossom(int n, const Edges &edges, std::vector<int> &mate)
		: n(n), mate(mate), nodes(2 * n), start(n + 1), adj(2 * edges.size()), group(n), owner(n),
		  position(n), next(n), heap(n), scanned(n), dual(n), slack(n), seen(2 * n) {
		for (auto &e : edges) ++start[e.u], ++start[e.v];
		for (int v = 1; v <= n; ++v) start[v] += start[v - 1];
		for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
			const auto &e = *it;
			adj[--start[e.u]] = {e.v, T(e.w) * 2};
			adj[--start[e.v]] = {e.u, T(e.w) * 2};
		}
		initialize();
		for (int v = 0; v < n; ++v) if (start[v] != start[v + 1]) dual[v] = adj[start[v]].w / 2;
		auto seed = [&](int u) {
			if (scanned[u] || mate[u] >= 0) return;
			scanned[u] = 1;
			T best = 0;
			int v = -1;
			for (auto j = start[u]; j < start[u + 1]; ++j) {
				auto [to, w] = adj[j];
				if (w < best) break;
				T value = w - dual[to];
				if (value > best || (value == best && mate[to] < 0)) best = value, v = to;
			}
			dual[u] = best;
			if (v >= 0 && mate[v] < 0) flip({u, v});
		};
		for (auto &e : edges) seed(e.u), seed(e.v);
		for (int v = 0; v < n; ++v) if (mate[v] < 0 && dual[v] > 0) complete(v, nullptr);
	}
};

template <class Edge>
void sparse_solve(int n, std::vector<Edge> &edges, std::vector<int> &mate) {
	if (edges.empty()) return;
	stable_radix_sort<10>(edges, [](const Edge &e) { return ~std::uint64_t(e.w); });
	const std::int64_t maximum = edges.front().w;
	if (maximum <= std::numeric_limits<std::int32_t>::max() / 16)
		SparseBlossom<std::int32_t>(n, edges, mate);
	else if (maximum <= std::numeric_limits<std::int64_t>::max() / 16)
		SparseBlossom<std::int64_t>(n, edges, mate);
	else SparseBlossom<__int128_t>(n, edges, mate);
}
}

#endif
