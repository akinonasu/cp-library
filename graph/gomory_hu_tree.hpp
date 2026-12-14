#ifndef CP_GOMORY_HU_TREE_HPP
#define CP_GOMORY_HU_TREE_HPP

#include "../components/undirected_cut_graph.hpp"
#include "../components/push_relabel.hpp"
#include "../components/radix_sort.hpp"
#include "../components/static_range_min.hpp"
#include "../data_structure/dsu.hpp"
#include <numeric>

template<class Cap = std::int64_t>
class GomoryHuTree : public undirected_cut_detail::Graph<Cap> {
	using Base = undirected_cut_detail::Graph<Cap>;
	using Block = typename Base::Block;

  public:
	explicit GomoryHuTree(int n = 0) : Base(n) {}
	struct Result {
		std::vector<int> parent;
		std::vector<Cap> value;

		int min_cut_edge(int u, int v) const {
			assert(0 <= u && u < int(parent.size()) && 0 <= v && v < int(parent.size()) && u != v);
			int l = position_[u], r = position_[v];
			if (r < l) std::swap(l, r);
			return order_[table_.prod(l, r)];
		}
		Cap min_cut(int u, int v) const { return value[min_cut_edge(u, v)]; }
		std::vector<bool> cut_side(int u, int v) const {
			std::vector<signed char> label(parent.size(), -1);
			label[min_cut_edge(u, v)] = 1;
			for (int i = 0; i < int(parent.size()); ++i) if (label[i] < 0) {
				int x = i;
				while (parent[x] >= 0 && label[x] < 0) x = parent[x];
				signed char side = label[x] == 1;
				for (int y = i; y != -1 && label[y] < 0; y = parent[y]) label[y] = side;
			}
			std::vector<bool> result(parent.size());
			for (std::size_t i = 0; i < parent.size(); ++i) result[i] = label[i] == label[u];
			return result;
		}

	  private:
		friend class GomoryHuTree;
		std::vector<int> position_, order_;
		StaticRangeMin<int> table_;
		void build_index() {
			const int n = int(parent.size());
			if (n < 2) return;
			order_.reserve(n - 1);
			for (int i = 0; i < n; ++i) if (parent[i] >= 0) order_.push_back(i);
			stable_radix_sort<11>(order_, [&](int i) { return std::make_unsigned_t<Cap>(value[i]); });
			dsu uf(n);
			std::vector<int> first(n), last(n), next(n, -1), rank(n);
			std::iota(first.begin(), first.end(), 0);
			last = first;
			for (int i = n - 2; i >= 0; --i) {
				int v = order_[i], a = uf.leader(v), b = uf.leader(parent[v]);
				next[last[a]] = first[b], rank[last[a]] = i;
				int r = uf.merge(a, b);
				first[r] = first[a], last[r] = last[b];
			}
			position_.resize(n);
			std::vector<int> boundary(n - 1);
			int p = 0;
			for (int v = first[uf.leader(0)]; v != -1; v = next[v]) {
				if (next[v] >= 0) boundary[p] = rank[v];
				position_[v] = p++;
			}
			table_.build(std::move(boundary));
		}
	};

  private:
	template<class Wide>
	static std::vector<Wide> build_graph(const Block &block, flow_detail::Graph<Wide> &graph) {
		const int n = block.size();
		graph.reserve(block.edges.size());
		std::vector<int> head(n, -1), next(block.edges.size()), id(n, -1);
		for (int i = 0; i < int(block.edges.size()); ++i) {
			const auto &e = block.edges[i];
			int u = std::min(e.from, e.to);
			next[i] = head[u], head[u] = i;
		}
		std::vector<Wide> capacity;
		capacity.reserve(block.edges.size());
		for (int u = 0; u < n; ++u) {
			int first = int(capacity.size());
			for (int i = head[u]; i >= 0; i = next[i]) {
				const auto &e = block.edges[i];
				int v = std::max(e.from, e.to);
				if (id[v] < first) {
					id[v] = graph.add_edge(u, v, 0);
					capacity.push_back(e.cap);
				} else capacity[id[v]] += e.cap;
			}
		}
		graph.build();
		return capacity;
	}

	template<class Wide>
	static void solve_block(const Block &block, Result &out) {
		const int n = block.size();
		flow_detail::Graph<Wide> graph(n);
		auto capacity = build_graph(block, graph);
		std::vector<int> parent(n), height, distance(n), queue(n);
		std::vector<Cap> value(n);
		int previous_sink = -1;
		for (int s = 1; s < n; ++s) {
			int t = parent[s];
			for (std::size_t i = 0; i < capacity.size(); ++i)
				graph.arcs[2 * i].cap = graph.arcs[2 * i + 1].cap = capacity[i];
			if (previous_sink != t) {
				previous_sink = t;
				std::fill(distance.begin(), distance.end(), -1);
				queue[0] = t, distance[t] = 0;
				int end = 1;
				for (int i = 0; i < end; ++i) {
					int u = queue[i];
					for (int j = graph.start[u]; j < graph.start[u + 1]; ++j) {
						int x = graph.arcs[graph.order[j]].to;
						if (distance[x] < 0) distance[x] = distance[u] + 1, queue[end++] = x;
						else if (x == t) std::swap(graph.order[graph.start[u]], graph.order[j]);
					}
				}
			}
			value[s] = Base::narrow(flow_detail::push_relabel_run<Wide, Wide, true>(graph, s, t, &height, distance.data()));
			for (int v = 1; v < n; ++v)
				if (v != s && parent[v] == t && height[v] == n) parent[v] = s;
			if (t && height[parent[t]] == n) {
				parent[s] = parent[t], parent[t] = s;
				std::swap(value[s], value[t]);
			}
		}
		for (int v = 1; v < n; ++v) {
			int x = block.vertices[v];
			out.parent[x] = block.vertices[parent[v]], out.value[x] = value[v];
		}
	}

	bool solve_forest(Result &out) const {
		const int n = this->size();
		std::vector<int> degree(n), incident(n), queue;
		int remaining = 0;
		for (int i = 0; i < this->edge_count(); ++i) {
			auto [u, v, c] = this->get_edge(i);
			if (!c || u == v) continue;
			++degree[u], ++degree[v], ++remaining;
			incident[u] ^= i, incident[v] ^= i;
		}
		queue.reserve(n);
		for (int v = 0; v < n; ++v) if (degree[v] == 1) queue.push_back(v);
		while (!queue.empty()) {
			int u = queue.back();
			queue.pop_back();
			if (!degree[u]) continue;
			auto [from, to, c] = this->get_edge(incident[u]);
			int v = from ^ to ^ u;
			out.parent[u] = v, out.value[u] = c;
			incident[v] ^= incident[u], --remaining;
			if (--degree[v] == 1) queue.push_back(v);
		}
		if (remaining) return false;
		int root = -1;
		for (int v = 0; v < n; ++v) if (out.parent[v] < 0) {
			out.parent[v] = root;
			if (root < 0) root = v;
		}
		return true;
	}

  public:
	Result solve() const {
		Result out;
		out.parent.assign(this->size(), -1);
		out.value.resize(this->size());
		if (this->edge_count() < this->size()) {
			if (solve_forest(out)) {
				out.build_index();
				return out;
			}
			std::fill(out.parent.begin(), out.parent.end(), -1);
			std::fill(out.value.begin(), out.value.end(), 0);
		}
		int root = -1;
		this->blocks([&](const Block &block, bool first) {
			auto vertices = block.vertices;
			if (first) {
				if (root < 0) root = vertices[0];
				else out.parent[vertices[0]] = root;
			}
			if (block.size() <= 1) return;
			if (block.size() == 2) {
				out.parent[vertices[1]] = vertices[0], out.value[vertices[1]] = Base::narrow(block.total);
			} else if (block.cycle()) {
				bool forward = false;
				block.cycle_path([&](int u, int v, __uint128_t c) {
					if (u == 0) forward = true;
					if (forward) std::swap(u, v);
					out.parent[vertices[u]] = vertices[v], out.value[vertices[u]] = Base::narrow(c);
				});
			} else if (block.total <= UINT32_MAX / 2) solve_block<std::uint32_t>(block, out);
			else if (block.total <= UINT64_MAX / 2) solve_block<std::uint64_t>(block, out);
			else solve_block<__uint128_t>(block, out);
		});
		out.build_index();
		return out;
	}
};

#endif
