#ifndef ROOTED_TREE_HASH_HPP
#define ROOTED_TREE_HASH_HPP

#include "../components/tree_hash_core.hpp"
#include <bit>
#include <stdexcept>
#include <utility>

class RootedTreeHash {
	std::uint64_t seed_ = default_seed();

  public:
	using Hash = TreeHashValue;
	int root = -1;
	std::vector<Hash> hash;
	std::vector<int> parent, height, subtree_size;
	static std::uint64_t default_seed() { return tree_hash_detail::default_seed(); }
	RootedTreeHash() = default;
	explicit RootedTreeHash(const std::vector<std::vector<int>> &graph, int root = 0, std::uint64_t seed = default_seed()) {
		build(graph, root, seed);
	}
	void build(const std::vector<std::vector<int>> &graph, int root = 0, std::uint64_t seed = default_seed()) {
		auto tree = tree_hash_detail::root_tree(graph, root);
		hash = tree_hash_detail::hashes(graph, tree, seed);
		parent = std::move(tree.parent);
		height = std::move(tree.height);
		subtree_size = std::move(tree.size);
		this->root = graph.empty() ? -1 : root;
		seed_ = seed;
	}
	void build_parents(const std::vector<int> &parents, std::uint64_t seed = default_seed()) {
		auto tree = tree_hash_detail::root_parent_array<true>(parents);
		hash = tree_hash_detail::hashes(tree, seed);
		root = tree.order.empty() ? (parents.empty() ? -1 : 0) : tree.order.front();
		parent = std::move(tree.parent);
		height = std::move(tree.height);
		subtree_size = std::move(tree.size);
		seed_ = seed;
	}
	template<tree_hash_detail::LabelSequence Labels>
	explicit RootedTreeHash(const std::vector<std::vector<int>> &graph, const Labels &labels, int root = 0, std::uint64_t seed = default_seed()) {
		build(graph, labels, root, seed);
	}
	template<tree_hash_detail::LabelSequence Labels>
	void build(const std::vector<std::vector<int>> &graph, const Labels &labels, int root = 0, std::uint64_t seed = default_seed()) {
		auto tree = tree_hash_detail::root_tree(graph, root);
		hash = tree_hash_detail::hashes(tree, labels, seed);
		parent = std::move(tree.parent);
		height = std::move(tree.height);
		subtree_size = std::move(tree.size);
		this->root = graph.empty() ? -1 : root;
		seed_ = seed;
	}
	template<tree_hash_detail::LabelSequence Labels>
	void build_parents(const std::vector<int> &parents, const Labels &labels, std::uint64_t seed = default_seed()) {
		auto tree = tree_hash_detail::root_parent_array<true>(parents);
		hash = tree_hash_detail::hashes(tree, labels, seed);
		root = tree.order.empty() ? (parents.empty() ? -1 : 0) : tree.order.front();
		parent = std::move(tree.parent);
		height = std::move(tree.height);
		subtree_size = std::move(tree.size);
		seed_ = seed;
	}
	std::vector<int> classify() const {
		std::vector<int> result(size());
		if (size() <= 1) return result;
		if (std::size_t(size()) > std::numeric_limits<std::size_t>::max() / 4) throw std::length_error("RootedTreeHash classify");
		const std::size_t full = std::bit_ceil(std::size_t(size()) * 2);
		std::size_t capacity = size() >= 1024 && height[root] < size() / 16 ? full / 8 : full;
		std::array<int, 64> small;
		std::vector<int> large;
		int *table;
		if (capacity <= small.size()) {
			table = small.data();
			std::fill_n(table, capacity, 0);
		} else {
			large.resize(capacity);
			table = large.data();
		}
		auto slot_of = [&](int v) {
			const auto &key = hash[v].value;
			std::size_t slot = (key[0] ^ std::rotl(key[1], 32)) & (capacity - 1);
			while (table[slot] && hash[table[slot] - 1] != hash[v]) slot = (slot + 1) & (capacity - 1);
			return slot;
		};
		int count = 0;
		for (int v = 0; v < size(); ++v) {
			std::size_t slot = slot_of(v);
			if (table[slot]) result[v] = result[table[slot] - 1];
			else {
				table[slot] = v + 1;
				result[v] = count++;
				if (std::size_t(count) * 2 == capacity && capacity < full) {
					capacity = full;
					std::vector<int> bigger(capacity);
					table = bigger.data();
					for (int u : large) if (u) table[slot_of(u - 1)] = u;
					large.swap(bigger);
				}
			}
		}
		return result;
	}
	int size() const { return static_cast<int>(hash.size()); }
	bool empty() const { return hash.empty(); }
	std::uint64_t seed() const { return seed_; }
	Hash get() const { return empty() ? Hash{} : hash[root]; }
	Hash get(int v) const {
		assert(0 <= v && v < size());
		return hash[v];
	}
	Hash operator[](int v) const { return get(v); }
};

#endif
