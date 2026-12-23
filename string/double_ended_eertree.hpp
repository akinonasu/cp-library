#ifndef DOUBLE_ENDED_EERTREE_HPP
#define DOUBLE_ENDED_EERTREE_HPP

#include <array>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <limits>
#include <vector>

class DoubleEndedEertree {
	struct Node {
		int length, link, quick, depth, hits, parent, head, next;
		unsigned char symbol, before;
	};
	struct Cell {
		int surface[2];
		unsigned char symbol;
	};
	std::vector<Node> nodes_{{-1, 0, 0, 0, 0, 0, 0, 0, 0, 0}, {}};
	std::array<std::array<int, 256>, 2> roots_{};
	std::vector<Cell> data_;
	unsigned first_ = 0;
	int size_ = 0, distinct_ = 0, free_ = 0;
	std::uint64_t total_ = 0;

	template<bool back>
	Cell &at_(int i) {
		unsigned index = first_ + unsigned(back ? size_ - 1 - i : i);
		return data_[index & (data_.size() - 1)];
	}
	template<bool back>
	int end_() const {
		if (!size_) return 1;
		unsigned index = first_ + unsigned(back ? size_ - 1 : 0);
		return data_[index & (data_.size() - 1)].surface[back];
	}
	int &edge_(int v, unsigned char c) {
		if (v < 2) return roots_[v][c];
		int *edge = &nodes_[v].head;
		while (*edge && nodes_[*edge].symbol != c) edge = &nodes_[*edge].next;
		return *edge;
	}
	int shorter_(int v, unsigned char c) const {
		while (v > 1 && nodes_[v].before != c) v = nodes_[v].quick;
		return nodes_[v].link;
	}
	template<bool back>
	int extend_(unsigned char c) {
		int p = end_<back>();
		if (nodes_[p].length == size_ || at_<back>(nodes_[p].length).symbol != c) p = shorter_(p, c);
		if (int v = edge_(p, c)) return v;
		int w = p ? edge_(shorter_(p, c), c) : 1;
		unsigned char before = w == 1 ? c : at_<back>(nodes_[w].length - 1).symbol;
		int quick = before == nodes_[w].before ? nodes_[w].quick : w;
		int v = free_;
		if (v) free_ = nodes_[v].next;
		else {
			v = int(nodes_.size());
			nodes_.emplace_back();
		}
		nodes_[v] = {nodes_[p].length + 2, w, quick, nodes_[w].depth + 1, 0, p, 0, nodes_[p].head, c, before};
		if (p < 2) roots_[p][c] = v;
		else nodes_[p].head = v;
		++distinct_;
		return v;
	}
	template<bool back>
	void push_(unsigned char c) {
		assert(size_ < std::numeric_limits<int>::max() - 2);
		if (data_.size() == unsigned(size_)) reserve(size_ + 1);
		int v = extend_<back>(c), length = nodes_[v].length;
		++nodes_[v].hits;
		total_ += nodes_[v].depth;
		if constexpr (!back) --first_;
		++size_;
		at_<back>(0) = { {0, 0}, c};
		at_<back>(0).surface[back] = v;
		int &opposite = at_<back>(length - 1).surface[!back];
		if (opposite) at_<back>(length - nodes_[opposite].length).surface[back] = 0;
		opposite = v;
	}
	template<bool back>
	void pop_() {
		assert(!empty());
		int v = end_<back>();
		Node &node = nodes_[v];
		int w = node.link, length = nodes_[w].length;
		int &opposite = at_<back>(node.length - 1).surface[!back];
		opposite = 0;
		if (length) {
			int &other = at_<back>(node.length - length).surface[back];
			if (!other) opposite = other = w;
		}
		total_ -= node.depth;
		if (!--node.hits) {
			edge_(node.parent, node.symbol) = node.next;
			node.next = free_;
			free_ = v;
			--distinct_;
		}
		if constexpr (!back) ++first_;
		--size_;
	}

public:
	void reserve(int n) {
		assert(0 <= n && n <= std::numeric_limits<int>::max() - 2);
		if (unsigned(n) <= data_.size()) return;
		std::vector<Cell> next(std::bit_ceil(unsigned(n)));
		for (int i = 0; i < size_; ++i) next[i] = at_<false>(i);
		data_.swap(next);
		first_ = 0;
		nodes_.reserve(data_.size() + 2);
	}
	void push_front(char c) { push_<false>(static_cast<unsigned char>(c)); }
	void push_back(char c) { push_<true>(static_cast<unsigned char>(c)); }
	void pop_front() { pop_<false>(); }
	void pop_back() { pop_<true>(); }
	int size() const { return size_; }
	bool empty() const { return size_ == 0; }
	int distinct_count() const { return distinct_; }
	int longest_prefix() const { return nodes_[end_<false>()].length; }
	int longest_suffix() const { return nodes_[end_<true>()].length; }
	std::uint64_t palindrome_count() const { return total_; }
};

#endif
