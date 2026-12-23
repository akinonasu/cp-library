#ifndef AHO_CORASICK_HPP
#define AHO_CORASICK_HPP

#include <algorithm>
#include <array>
#include <string>
#include <bit>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <map>
#include <span>
#include <type_traits>
#include <string_view>
#include <utility>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
namespace aho_corasick_detail {
template<int Alphabet>
__attribute__((target("avx2"))) inline std::uint32_t complete(int *edges, const int *fallback) {
	std::uint32_t mask = 0;
	int i = 0;
	for (; i + 8 <= Alphabet; i += 8) {
		auto children = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(edges + i));
		auto inherited = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(fallback + i));
		auto missing = _mm256_cmpeq_epi32(children, _mm256_setzero_si256());
		mask |= (std::uint32_t(~_mm256_movemask_ps(_mm256_castsi256_ps(missing))) & 255) << i;
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(edges + i), _mm256_blendv_epi8(children, inherited, missing));
	}
	for (; i < Alphabet; ++i) {
		if (edges[i]) mask |= std::uint32_t(1) << i;
		else edges[i] = fallback[i];
	}
	return mask;
}
}
#endif

struct AhoCorasickLinks {
	std::vector<int> parent, suffix_link, terminal;
};

template<int Alphabet = 26, int First = 'a', class String>
AhoCorasickLinks aho_corasick_links(const std::vector<String> &patterns) {
	static_assert(0 < Alphabet && Alphabet <= 256 && 0 <= First && First <= 256 - Alphabet);
	static_assert(std::is_same_v<String, std::string> || std::is_same_v<String, std::string_view>);
	struct Edges {
		int child = 0;
		unsigned char label = 0;
	};
	AhoCorasickLinks result;
	std::size_t capacity = 1;
	for (const auto &s : patterns) {
		assert(s.size() < std::size_t(std::numeric_limits<int>::max()));
		capacity = std::min<std::size_t>(std::numeric_limits<int>::max(), capacity + s.size());
	}
	std::vector<Edges> edges;
	std::vector<std::array<int, Alphabet>> branches;
	result.parent.reserve(capacity);
	result.terminal.reserve(patterns.size());
	edges.reserve(capacity);
	edges.emplace_back();
	result.parent.push_back(0);
	auto symbol = [](unsigned char c) {
		assert(unsigned(c - First) < Alphabet);
		return static_cast<unsigned char>(c - First);
	};
	auto child = [&](int v, int c) {
		const auto &e = edges[v];
		return e.child < 0 ? branches[~e.child][c] : (e.label == c ? e.child : 0);
	};
	for (std::string_view s : patterns) {
		int v = 0;
		for (std::size_t i = 0; i < s.size(); ++i) {
			auto c = symbol(s[i]);
			if (int u = child(v, c)) {
				v = u;
				continue;
			}
			assert(edges.size() + (s.size() - i) <= std::size_t(std::numeric_limits<int>::max()));
			int next = int(edges.size());
			auto &e = edges[v];
			if (!e.child) e = {next, c};
			else {
				if (e.child > 0) {
					branches.emplace_back();
					branches.back()[e.label] = e.child;
					e.child = ~int(branches.size() - 1);
				}
				branches[~e.child][c] = next;
			}
			result.parent.push_back(v);
			while (++i < s.size()) {
				result.parent.push_back(next);
				edges.push_back({++next, symbol(s[i])});
			}
			edges.emplace_back();
			v = next;
			break;
		}
		result.terminal.push_back(v);
	}
	result.suffix_link.resize(edges.size());
	std::vector<int> queue;
	queue.reserve(edges.size());
	queue.push_back(0);
	for (std::size_t i = 0; i < queue.size(); ++i) {
#if defined(__GNUC__) || defined(__clang__)
		if (i + 12 < queue.size()) {
			int u = queue[i + 12];
			__builtin_prefetch(&edges[u]);
			__builtin_prefetch(&edges[result.suffix_link[u]]);
		}
#endif
		int v = queue[i], f = result.suffix_link[v];
		auto visit = [&](int u, int c) {
			if (v) {
				int w = f, link;
				while (!(link = child(w, c)) && w) w = result.suffix_link[w];
				result.suffix_link[u] = link;
			}
			if (edges[u].child) queue.push_back(u);
		};
		const auto &e = edges[v];
		if (e.child > 0) visit(e.child, e.label);
		else if (e.child < 0) {
			auto &row = branches[~e.child];
			int from = edges[f].child;
			for (int c = 0; c < Alphabet; ++c) {
				if (row[c]) visit(row[c], c);
				else if (from < 0) row[c] = branches[~from][c];
			}
		}
	}
	return result;
}

template <int Alphabet = 26, int First = 'a'>
class AhoCorasick {
	static_assert(0 < Alphabet && 0 <= First && First + Alphabet <= 256);
	struct alignas(Alphabet >= 16 ? 64 : alignof(int)) Node {
		std::array<int, Alphabet> next{};
		int matches = 0;
		int parent = 0, depth = 0, link = 0, output = -1, head = -1;
	};
	std::vector<Node> nodes_;
	std::vector<int> terminal_, next_pattern_, order_;
	bool built_ = false;
	static unsigned symbol_(char c) { return static_cast<unsigned>(static_cast<unsigned char>(c) - First); }
	void check_([[maybe_unused]] int v) const { assert(0 <= v && v < node_count()); }
	void link_(int u, int f) {
		nodes_[u].link = f;
		nodes_[u].output = nodes_[f].head != -1 ? f : nodes_[f].output;
		nodes_[u].matches += nodes_[f].matches;
		order_.push_back(u);
	}

  public:
	static constexpr int root = 0;
	AhoCorasick() { nodes_.emplace_back(); }
	void clear() {
		nodes_.clear(), nodes_.emplace_back();
		terminal_.clear(), next_pattern_.clear(), order_.clear();
		built_ = false;
	}
	void reserve(int total_length, int patterns = 0) {
		assert(0 <= total_length && total_length < std::numeric_limits<int>::max() && 0 <= patterns);
		nodes_.reserve(std::size_t(total_length) + 1);
		terminal_.reserve(patterns), next_pattern_.reserve(patterns);
	}
	int add(std::string_view pattern) {
		assert(!built_ && size() < std::numeric_limits<int>::max());
		int v = root;
		for (char c : pattern) {
			unsigned x = symbol_(c);
			assert(x < Alphabet);
			int u = nodes_[v].next[x];
			if (!u) {
				assert(node_count() < std::numeric_limits<int>::max());
				u = node_count();
				nodes_[v].next[x] = u;
				nodes_.emplace_back();
				nodes_[u].parent = v, nodes_[u].depth = nodes_[v].depth + 1;
			}
			v = u;
		}
		int id = size();
		terminal_.push_back(v), next_pattern_.push_back(nodes_[v].head);
		nodes_[v].head = id, ++nodes_[v].matches;
		return id;
	}
	void build() {
		if (built_) return;
		order_.reserve(nodes_.size()), order_.push_back(root);
		for (std::size_t i = 0; i < order_.size(); ++i) {
			int v = order_[i];
			auto &node = nodes_[v];
			const auto &fallback = nodes_[node.link].next;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
			if constexpr (8 <= Alphabet && Alphabet <= 32) {
				if (__builtin_cpu_supports("avx2")) {
					auto mask = aho_corasick_detail::complete<Alphabet>(node.next.data(), fallback.data());
					while (mask) {
						int c = std::countr_zero(mask), u = node.next[c], f = v == root ? root : fallback[c];
						mask &= mask - 1;
						link_(u, f);
					}
					continue;
				}
			}
#endif
			for (int c = 0; c < Alphabet; ++c) {
				if (int u = node.next[c]) {
					link_(u, v == root ? root : fallback[c]);
				} else {
					node.next[c] = fallback[c];
				}
			}
		}
		built_ = true;
	}
	int size() const { return static_cast<int>(terminal_.size()); }
	bool empty() const { return terminal_.empty(); }
	int node_count() const { return static_cast<int>(nodes_.size()); }
	bool built() const { return built_; }
	int terminal(int id) const {
		assert(0 <= id && id < size());
		return terminal_[id];
	}
	int length(int id) const { return nodes_[terminal(id)].depth; }
	int parent(int v) const { check_(v); return nodes_[v].parent; }
	int depth(int v) const { check_(v); return nodes_[v].depth; }
	int child(int v, char c) const {
		check_(v);
		unsigned x = symbol_(c);
		if (x >= Alphabet) return -1;
		int u = nodes_[v].next[x];
		return u && nodes_[u].parent == v ? u : -1;
	}
	int suffix_link(int v) const { check_(v); assert(built_); return nodes_[v].link; }
	int output_link(int v) const { check_(v); assert(built_); return nodes_[v].output; }
	int terminal_count(int v) const {
		check_(v);
		return built_ && v ? nodes_[v].matches - nodes_[nodes_[v].link].matches : nodes_[v].matches;
	}
	int match_count(int v) const { check_(v); assert(built_); return nodes_[v].matches; }
	int transition(int v, char c) const {
		check_(v), assert(built_);
		unsigned x = symbol_(c);
		return x < Alphabet ? nodes_[v].next[x] : root;
	}
	int walk(int v, std::string_view text) const {
		check_(v), assert(built_);
		for (char c : text) v = transition(v, c);
		return v;
	}
	const std::vector<int> &bfs_order() const { assert(built_); return order_; }
	template <class F>
	void for_each_match(int v, F &&visit) const {
		check_(v), assert(built_);
		if (nodes_[v].head == -1) v = nodes_[v].output;
		for (; v != -1; v = nodes_[v].output)
			for (int id = nodes_[v].head; id != -1; id = next_pattern_[id]) visit(id);
	}
	template <class F>
	void find_all(std::string_view text, F &&visit) const {
		assert(built_);
		int v = root;
		for_each_match(v, [&](int id) { visit(std::size_t(0), id); });
		for (std::size_t i = 0; i < text.size(); ++i) {
			v = transition(v, text[i]);
			for_each_match(v, [&](int id) { visit(i + 1, id); });
		}
	}
	std::uint64_t count_matches(std::string_view text) const {
		assert(built_);
		int v = root;
		std::uint64_t count = nodes_[root].matches;
		for (char c : text) {
			v = transition(v, c);
			count += nodes_[v].matches;
		}
		return count;
	}
	template <class T>
	void propagate(std::vector<T> &values) const {
		assert(built_ && values.size() == nodes_.size());
		for (std::size_t i = order_.size(); i-- > 1;) {
			int v = order_[i];
			values[nodes_[v].link] += values[v];
		}
	}
	std::vector<std::uint64_t> occurrences(std::string_view text) const {
		assert(built_);
		std::vector<std::uint64_t> hits(nodes_.size());
		int v = root;
		++hits[root];
		for (char c : text) v = transition(v, c), ++hits[v];
		propagate(hits);
		std::vector<std::uint64_t> count(size());
		for (int id = 0; id < size(); ++id) count[id] = hits[terminal_[id]];
		return count;
	}
};

template<class T>
class BasicAhoCorasick {
	static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8);
	using Symbol = std::remove_cv_t<T>;
	using Edge = std::pair<Symbol, int>;
	struct Node {
		Symbol symbol{};
		int next = 0;
		int matches = 0;
		int parent = 0, depth = 0, link = 0, output = -1, head = -1;
	};
	std::vector<Node> nodes_;
	std::deque<std::map<Symbol, int>> branches_;
	std::vector<int> offsets_;
	std::vector<Edge> edges_;
	std::vector<int> root_children_;
	Symbol root_min_{};
	std::vector<int> terminal_, next_pattern_, order_;
	bool built_ = false;
	void check_([[maybe_unused]] int v) const { assert(0 <= v && v < node_count()); }
	void link_(int u, int f) {
		nodes_[u].link = f;
		nodes_[u].output = nodes_[f].head != -1 ? f : nodes_[f].output;
		nodes_[u].matches += nodes_[f].matches;
		order_.push_back(u);
	}

	std::span<const Edge> children_(int next) const {
		int b = ~next;
		return {edges_.data() + offsets_[b], edges_.data() + offsets_[b + 1]};
	}
	int child_(int v, T c) const {
		const auto &node = nodes_[v];
		if (node.next >= 0) return node.next && node.symbol == c ? node.next : -1;
		if (v == root && !root_children_.empty()) {
			std::uint64_t pos = std::uint64_t(c) - std::uint64_t(root_min_);
			return pos < root_children_.size() ? root_children_[pos] : -1;
		}
		auto edges = children_(node.next);
		auto it = std::lower_bound(edges.begin(), edges.end(), c, [](const Edge &e, T x) { return e.first < x; });
		return it != edges.end() && it->first == c ? it->second : -1;
	}
	int advance_(int v, T c) const {
		for (;;) {
			int u = child_(v, c);
			if (u >= 0) return u;
			if (v == root) return root;
			v = nodes_[v].link;
		}
	}

  public:
	static constexpr int root = 0;
	BasicAhoCorasick() { nodes_.emplace_back(); }
	void clear() {
		nodes_.clear(), nodes_.emplace_back();
		branches_.clear(), offsets_.clear(), edges_.clear(), root_children_.clear();
		terminal_.clear(), next_pattern_.clear(), order_.clear();
		built_ = false;
	}
	void reserve(int total_length, int patterns = 0) {
		assert(0 <= total_length && total_length < std::numeric_limits<int>::max() && 0 <= patterns);
		nodes_.reserve(std::size_t(total_length) + 1);
		terminal_.reserve(patterns), next_pattern_.reserve(patterns);
	}
	int add(std::span<const T> pattern) {
		assert(!built_ && size() < std::numeric_limits<int>::max());
		int v = root;
		for (T c : pattern) {
			auto &node = nodes_[v];
			int u = node_count();
			if (!node.next) {
				node.symbol = c;
				node.next = u;
			} else if (node.next > 0 && node.symbol == c) {
				u = node.next;
			} else {
				if (node.next > 0) {
					branches_.emplace_back().emplace(node.symbol, node.next);
					node.next = ~int(branches_.size() - 1);
				}
				u = branches_[~node.next].try_emplace(c, u).first->second;
			}
			if (u == node_count()) {
				assert(node_count() < std::numeric_limits<int>::max());
				nodes_.emplace_back();
				nodes_[u].parent = v, nodes_[u].depth = nodes_[v].depth + 1;
			}
			v = u;
		}
		int id = size();
		terminal_.push_back(v), next_pattern_.push_back(nodes_[v].head);
		nodes_[v].head = id, ++nodes_[v].matches;
		return id;
	}
	void build() {
		if (built_) return;
		if (nodes_[root].next < 0) {
			const auto &branch = branches_[~nodes_[root].next];
			root_min_ = branch.begin()->first;
			auto span = std::uint64_t(branch.rbegin()->first) - std::uint64_t(root_min_);
			if (span < 2 * branch.size()) {
				root_children_.assign(span + 1, -1);
				for (auto [c, u] : branch) root_children_[std::uint64_t(c) - std::uint64_t(root_min_)] = u;
			}
		}
		offsets_.reserve(branches_.size() + 1);
		offsets_.push_back(0);
		for (const auto &branch : branches_) offsets_.push_back(offsets_.back() + int(branch.size()));
		edges_.reserve(offsets_.back());
		for (const auto &branch : branches_) edges_.insert(edges_.end(), branch.begin(), branch.end());
		branches_.clear();
		order_.reserve(nodes_.size()), order_.push_back(root);
		for (std::size_t i = 0; i < order_.size(); ++i) {
			int v = order_[i];
			auto visit = [&](T c, int u) { link_(u, v == root ? root : advance_(nodes_[v].link, c)); };
			int next = nodes_[v].next;
			if (next > 0) visit(nodes_[v].symbol, next);
			else if (next < 0) for (auto [c, u] : children_(next)) visit(c, u);
		}
		built_ = true;
	}
	int size() const { return static_cast<int>(terminal_.size()); }
	bool empty() const { return terminal_.empty(); }
	int node_count() const { return static_cast<int>(nodes_.size()); }
	bool built() const { return built_; }
	int terminal(int id) const {
		assert(0 <= id && id < size());
		return terminal_[id];
	}
	int length(int id) const { return nodes_[terminal(id)].depth; }
	int parent(int v) const { check_(v); return nodes_[v].parent; }
	int depth(int v) const { check_(v); return nodes_[v].depth; }
	int child(int v, T c) const {
		check_(v);
		if (built_ || nodes_[v].next >= 0) return child_(v, c);
		const auto &branch = branches_[~nodes_[v].next];
		auto it = branch.find(c);
		return it == branch.end() ? -1 : it->second;
	}
	int suffix_link(int v) const { check_(v); assert(built_); return nodes_[v].link; }
	int output_link(int v) const { check_(v); assert(built_); return nodes_[v].output; }
	int terminal_count(int v) const {
		check_(v);
		return built_ && v ? nodes_[v].matches - nodes_[nodes_[v].link].matches : nodes_[v].matches;
	}
	int match_count(int v) const { check_(v); assert(built_); return nodes_[v].matches; }
	int transition(int v, T c) const {
		check_(v), assert(built_);
		return advance_(v, c);
	}
	int walk(int v, std::span<const T> text) const {
		check_(v), assert(built_);
		for (T c : text) v = transition(v, c);
		return v;
	}
	const std::vector<int> &bfs_order() const { assert(built_); return order_; }
	template <class F>
	void for_each_match(int v, F &&visit) const {
		check_(v), assert(built_);
		if (nodes_[v].head == -1) v = nodes_[v].output;
		for (; v != -1; v = nodes_[v].output)
			for (int id = nodes_[v].head; id != -1; id = next_pattern_[id]) visit(id);
	}
	template <class F>
	void find_all(std::span<const T> text, F &&visit) const {
		assert(built_);
		int v = root;
		for_each_match(v, [&](int id) { visit(std::size_t(0), id); });
		for (std::size_t i = 0; i < text.size(); ++i) {
			v = transition(v, text[i]);
			for_each_match(v, [&](int id) { visit(i + 1, id); });
		}
	}
	std::uint64_t count_matches(std::span<const T> text) const {
		assert(built_);
		int v = root;
		std::uint64_t count = nodes_[root].matches;
		for (T c : text) {
			v = transition(v, c);
			count += nodes_[v].matches;
		}
		return count;
	}
	template <class Value>
	void propagate(std::vector<Value> &values) const {
		assert(built_ && values.size() == nodes_.size());
		for (std::size_t i = order_.size(); i-- > 1;) {
			int v = order_[i];
			values[nodes_[v].link] += values[v];
		}
	}
	std::vector<std::uint64_t> occurrences(std::span<const T> text) const {
		assert(built_);
		std::vector<std::uint64_t> hits(nodes_.size());
		int v = root;
		++hits[root];
		for (T c : text) v = transition(v, c), ++hits[v];
		propagate(hits);
		std::vector<std::uint64_t> count(size());
		for (int id = 0; id < size(); ++id) count[id] = hits[terminal_[id]];
		return count;
	}
};

#endif
