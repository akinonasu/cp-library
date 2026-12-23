#ifndef ORDERED_SUM_TREE_HPP
#define ORDERED_SUM_TREE_HPP

#include <algorithm>
#include <array>
#include "assert.hpp"
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace ordered_sum_detail {
template <class T, class Acc, class Compare>
class Tree {
	using Index = std::size_t;
	struct Node {
		T key;
		Acc sum;
		Index child[2]{};
		Index count = 1;
		int height = 1;
	};
	using Path = std::array<Index *, 2 * std::numeric_limits<Index>::digits>;
	std::vector<Node> nodes;
	Index root = 0, first = 0;
	Node &node(Index i) { return nodes[i - 1]; }
	const Node &node(Index i) const { return nodes[i - 1]; }
	Index count(Index i) const { return i ? node(i).count : 0; }
	Acc sum(Index i) const { return i ? node(i).sum : Acc(0); }
	int height(Index i) const { return i ? node(i).height : 0; }
	void pull(Index i) {
		auto &p = node(i);
		auto [left, right] = p.child;
		p.sum = Acc(p.key) + sum(left) + sum(right);
		p.count = 1 + count(left) + count(right);
		p.height = 1 + std::max(height(left), height(right));
	}
	Index rotate(Index i, int side) {
		Index child = node(i).child[side];
		node(i).child[side] = node(child).child[1 - side];
		node(child).child[1 - side] = i;
		pull(i);
		pull(child);
		return child;
	}
	Index balance(Index i) {
		auto &p = node(i);
		int left = height(p.child[0]), right = height(p.child[1]);
		int difference = left - right;
		if (-1 <= difference && difference <= 1) {
			p.height = 1 + std::max(left, right);
			return i;
		}
		int side = difference < 0;
		const auto &child = node(p.child[side]);
		if (height(child.child[side]) < height(child.child[1 - side]))
			p.child[side] = rotate(p.child[side], 1 - side);
		return rotate(i, side);
	}
	void restore(const Path &path, std::size_t depth) {
		while (depth) {
			auto *link = path[--depth];
			int old_height = height(*link);
			*link = balance(*link);
			if (height(*link) == old_height) break;
		}
	}
	void insert(Index i, Path &path) {
		std::size_t depth = 0;
		Index *link = &root;
		const T key = node(i).key;
		while (*link) {
			path[depth++] = link;
			auto &p = node(*link);
			++p.count;
			p.sum += Acc(key);
			link = &p.child[!Compare{}(p.key, key)];
		}
		*link = i;
		restore(path, depth);
		if (!first || Compare{}(node(first).key, key)) first = i;
	}

public:
	Tree() = default;
	Tree(const Tree &) = default;
	Tree &operator=(const Tree &) = default;
	Tree(Tree &&other) noexcept { swap(other); }
	Tree &operator=(Tree &&other) noexcept {
		if (this != &other) {
			clear();
			swap(other);
		}
		return *this;
	}
	bool empty() const { return !root; }
	std::size_t size() const { return nodes.size(); }
	void reserve(std::size_t n) { nodes.reserve(n); }
	void clear() { nodes.clear(); root = first = 0; }
	T top() const { assert(!empty()); return node(first).key; }
	void push(T key) {
		nodes.push_back({key, Acc(key)});
		Path path;
		insert(nodes.size(), path);
	}
	T replace_top(T key) {
		T old = top();
		if (key == old) return old;
		Path path;
		std::size_t depth = 0;
		Index *link = &root;
		while (node(*link).child[0]) {
			path[depth++] = link;
			auto &p = node(*link);
			--p.count;
			p.sum -= Acc(old);
			link = &p.child[0];
		}
		Index i = *link;
		*link = node(i).child[1];
		first = *link;
		if (first) {
			while (node(first).child[0]) first = node(first).child[0];
		} else if (depth) first = *path[depth - 1];
		restore(path, depth);
		node(i) = {key, Acc(key)};
		insert(i, path);
		return old;
	}
	template <class F>
	std::pair<Index, Acc> prefix(F take) const {
		if (empty() || !take(top())) return {};
		Index length = 0;
		Acc total = 0;
		for (Index i = root; i;) {
			const auto &p = node(i);
			auto [left, right] = p.child;
			if (take(p.key)) {
				length += count(left) + 1;
				total += sum(left) + Acc(p.key);
				i = right;
			} else i = left;
		}
		return {length, total};
	}
	template <class F>
	void for_each(F visit) const {
		for (const auto &p : nodes) visit(p.key);
	}
	void swap(Tree &other) noexcept {
		nodes.swap(other.nodes);
		std::swap(root, other.root);
		std::swap(first, other.first);
	}
};
}

#endif
