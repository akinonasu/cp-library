#ifndef CP_STOER_WAGNER_HPP
#define CP_STOER_WAGNER_HPP

#include "../components/undirected_cut_graph.hpp"
#include "../components/compiler_features.hpp"
#include <bit>
#include <numeric>

template<class Cap = std::int64_t>
class StoerWagner : public undirected_cut_detail::Graph<Cap> {
	using Base = undirected_cut_detail::Graph<Cap>;
	using Block = typename Base::Block;
	struct Cut {
		__uint128_t value = ~__uint128_t(0);
		std::vector<int> side;
		void cycle(const Block &block) {
			std::vector<int> path;
			int last = -1, split = 0;
			path.reserve(block.size());
			block.cycle_path([&](int u, int v, __uint128_t c) {
				path.push_back(u);
				last = v;
				if (c < value) value = c, split = int(path.size());
			});
			if (!split) return;
			path.push_back(last);
			bool prefix = std::find(path.begin(), path.begin() + split, 0) == path.begin() + split;
			side.clear();
			for (int i = 0; i < block.size(); ++i)
				if ((i < split) == prefix) side.push_back(block.vertices[path[i]]);
		}
	};

	struct Groups {
		std::vector<int> first, last, next;
		explicit Groups(int n) : first(n), last(n), next(n, -1) {
			std::iota(first.begin(), first.end(), 0);
			last = first;
		}
		void merge(int s, int t, __uint128_t value, const Block &block, Cut &cut) {
			if (value < cut.value) {
				cut.value = value;
				cut.side.clear();
				for (int v = first[t]; v >= 0; v = next[v]) cut.side.push_back(block.vertices[v]);
			}
			next[last[s]] = first[t];
			last[s] = last[t];
		}
	};

	template<class Wide>
#if CP_GCC_X86
	[[gnu::target("prefer-vector-width=512")]]
#endif
	static void dense(const Block &block, Cut &cut) {
		const int n = block.size();
		Groups groups(n);
		constexpr int lanes = sizeof(Wide) <= 8 ? 64 / sizeof(Wide) : 1;
		const std::size_t stride = (std::size_t(n) + lanes - 1) / lanes * lanes;
		std::vector<Wide> matrix(std::size_t(n) * stride), key(stride);
		auto row = [&](int i) { return matrix.data() + std::size_t(i) * stride; };
		for (auto [u, v, c] : block.edges) row(u)[v] += c, row(v)[u] += c;
		std::vector<Wide> live;
		std::vector<int> order;
		if constexpr (sizeof(Wide) <= 8) live.resize(key.size());
		else order.resize(n);
		for (int k = n; k > 1; --k) {
			int s, t;
			if constexpr (sizeof(Wide) <= 8) {
				const int width = (k + lanes - 1) / lanes * lanes;
				std::fill_n(key.begin(), width, 0);
				std::fill_n(live.begin(), k, ~Wide(0));
				std::fill(live.begin() + k, live.begin() + width, 0);
				t = 0;
				for (int end = k - 1; end > 0; --end) {
					s = t;
					live[s] = 0;
					const Wide *p = row(s);
					Wide best = 0;
					for (int v = 0; v < width; ++v) {
						key[v] = (key[v] + p[v]) & live[v];
						best = std::max(best, key[v]);
					}
					t = int(std::find(key.begin(), key.begin() + k, best) - key.begin());
				}
			} else {
				std::copy_n(row(0), k, key.begin());
				std::iota(order.begin(), order.begin() + k, 0);
				s = 0;
				for (int end = k - 1; end > 1; --end) {
					int best = 1;
					Wide weight = key[order[1]];
					for (int i = 2; i <= end; ++i) {
						Wide w = key[order[i]];
						if (w > weight) weight = w, best = i;
					}
					s = order[best], order[best] = order[end];
					const Wide *p = row(s);
					for (int v = 1; v < k; ++v) key[v] += p[v];
				}
				t = order[1];
			}
			groups.merge(s, t, key[t], block, cut);
			for (int v = 0; v < k; ++v)
				if (v != s && v != t) row(v)[s] = row(s)[v] += row(t)[v];
			if (t != k - 1) {
				groups.first[t] = groups.first[k - 1], groups.last[t] = groups.last[k - 1];
				for (int v = 0; v < k - 1; ++v) if (v != t) row(v)[t] = row(t)[v] = row(k - 1)[v];
			}
		}
	}

	template<class Wide>
	static void sparse(const Block &block, Cut &cut) {
		const int n = block.size();
		Groups groups(n);
		std::vector<std::vector<std::pair<int, Cap>>> adj(n);
		for (auto [u, v, c] : block.edges) adj[u].emplace_back(v, c), adj[v].emplace_back(u, c);
		std::vector<int> representative(n), heap(n), pos(n);
		std::iota(representative.begin(), representative.end(), 0);
		std::vector<Wide> key(n);
		auto set = [&](int i, int v) { heap[i] = v, pos[v] = i; };
		for (int k = n; k > 1; --k) {
			int len = 0;
			for (int v = 1; v < n; ++v) if (representative[v] == v) set(++len, v), key[v] = 0;
			int s = 0;
			while (true) {
				for (int u = groups.first[s]; u >= 0; u = groups.next[u])
					for (auto [other, c] : adj[u]) {
						int v = representative[other], i = pos[v];
						if (!i) continue;
						key[v] += c;
						for (; i > 1 && key[heap[i / 2]] < key[v]; i /= 2) set(i, heap[i / 2]);
						set(i, v);
					}
				if (len == 1) break;
				s = heap[1], pos[s] = 0;
				int i = 1, v = heap[len--];
				while (i <= len / 2) {
					int j = 2 * i;
					if (j < len && key[heap[j]] < key[heap[j + 1]]) ++j;
					if (key[heap[j]] <= key[v]) break;
					set(i, heap[j]), i = j;
				}
				set(i, v);
			}
			int t = heap[1];
			for (int v = groups.first[t]; v >= 0; v = groups.next[v]) representative[v] = s;
			groups.merge(s, t, key[t], block, cut);
		}
	}

  public:
	struct Result {
		Cap value;
		std::vector<bool> side;
	};
	explicit StoerWagner(int n = 0) : Base(n) {}
	Result solve() const {
		const int n = this->size();
		Result out{0, std::vector<bool>(n)};
		if (n < 2) return out;
		std::vector<int> parent(n, -1), order;
		Cut cut;
		int components = 0;
		this->blocks([&](const Block &block, bool first) {
			if (!block.connected) {
				if (first) ++components;
				if (components == 1) for (int v : block.vertices) out.side[v] = true;
				return;
			}
			for (int v : block.vertices.subspan(1)) {
				parent[v] = block.vertices[0];
				order.push_back(v);
			}
			if (block.size() == 2) {
				if (block.total < cut.value) {
					cut.value = block.total;
					cut.side.assign(1, block.vertices[1]);
				}
			} else if (block.cycle()) cut.cycle(block);
			else if (block.size() > 256 && 4ULL * std::bit_width(unsigned(block.size())) * block.edges.size()
					< std::uint64_t(block.size()) * block.size()) {
				if (block.total <= UINT64_MAX) sparse<std::uint64_t>(block, cut);
				else sparse<__uint128_t>(block, cut);
			} else if (block.total <= UINT32_MAX) dense<std::uint32_t>(block, cut);
			else if (block.total <= UINT64_MAX) dense<std::uint64_t>(block, cut);
			else dense<__uint128_t>(block, cut);
		});
		if (components) return out;
		out.value = Base::narrow(cut.value);
		for (int v : cut.side) out.side[v] = true;
		for (int v : order) if (out.side[parent[v]]) out.side[v] = true;
		return out;
	}
};

#endif
