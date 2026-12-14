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
	static void solve_block(const Block &block, Result &out) {
		const int n = block.size();
		flow_detail::Graph<Wide> graph(n);
		graph.reserve(block.edges.size());
		for (const auto &e : block.edges) graph.add_edge(e.from, e.to, e.cap);
		graph.build();
		std::vector<int> parent(n), queue(n);
		std::vector<Cap> value(n);
		std::vector<char> side(n);
		for (int s = 1; s < n; ++s) {
			int t = parent[s];
			for (std::size_t i = 0; i < block.edges.size(); ++i)
				graph.arcs[2 * i].cap = graph.arcs[2 * i + 1].cap = block.edges[i].cap;
			value[s] = Base::narrow(flow_detail::push_relabel_run<Wide, Wide>(graph, s, t));
			std::fill(side.begin(), side.end(), 0);
			queue[0] = s, side[s] = 1;
			int count = 1;
			for (int i = 0; i < count; ++i) {
				int v = queue[i];
				for (int j = graph.start[v]; j < graph.start[v + 1]; ++j) {
					const auto &e = graph.arcs[graph.order[j]];
					if (e.cap && !side[e.to]) side[e.to] = 1, queue[count++] = e.to;
				}
			}
			for (int i = 1; i < count; ++i) {
				int v = queue[i];
				if (v && parent[v] == t) parent[v] = s;
			}
			if (t && side[parent[t]]) {
				parent[s] = parent[t], parent[t] = s;
				std::swap(value[s], value[t]);
			}
		}
		for (int v = 1; v < n; ++v) {
			int x = block.vertices[v];
			out.parent[x] = block.vertices[parent[v]], out.value[x] = value[v];
		}
	}

  public:
	Result solve() const {
		Result out;
		out.parent.assign(this->size(), -1);
		out.value.resize(this->size());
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
