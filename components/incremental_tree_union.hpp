#ifndef INCREMENTAL_TREE_UNION_HPP
#define INCREMENTAL_TREE_UNION_HPP

#include <algorithm>
#include <array>
#include <bit>
#include "assert.hpp"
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

#endif
