#ifndef CHROMATIC_NUMBER_HPP
#define CHROMATIC_NUMBER_HPP

#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace chromatic_number_detail {
template<bool Restore>
struct Solver {
	using Mask = std::uint64_t;
	Mask adjacent[64]{}, forbidden[64], blocked[64];
	int color[64], *result;
	int best, lower;

	static Mask bit(int i) { return Mask(1) << i; }
	static Mask first(int n) { return n == 64 ? ~Mask(0) : bit(n) - 1; }

	int select(Mask vertices, bool saturation) const {
		int v = -1, score = -1;
		for (Mask s = vertices; s; s &= s - 1) {
			int u = std::countr_zero(s);
			int value = std::popcount(adjacent[u] & vertices);
			if (saturation) value += 64 * std::popcount(forbidden[u]);
			if (value > score) score = value, v = u;
		}
		return v;
	}
	void search(Mask remaining, int used, Mask component) {
		if (!remaining) {
			best = used;
			if constexpr (Restore)
				for (Mask s = component; s; s &= s - 1) {
					int v = std::countr_zero(s);
					result[v] = color[v];
				}
			return;
		}
		int v = select(remaining, true);
		remaining ^= bit(v);
		Mask choices = first(std::min(used + 1, best - 1)) & ~forbidden[v];
		for (Mask s = choices; s; s &= s - 1) {
			int c = std::countr_zero(s);
			int next = std::max(used, c + 1);
			if (next >= best) break;
			bool duplicate = false;
			for (Mask prev = choices & (bit(c) - 1); prev; prev &= prev - 1)
				if (!((blocked[c] ^ blocked[std::countr_zero(prev)]) & remaining)) {
					duplicate = true;
					break;
				}
			if (duplicate) continue;
			Mask change = remaining & adjacent[v] & ~blocked[c];
			blocked[c] |= change;
			for (Mask t = change; t; t &= t - 1) forbidden[std::countr_zero(t)] |= bit(c);
			if constexpr (Restore) color[v] = c;
			search(remaining, next, component);
			if (best == lower) return;
			for (Mask t = change; t; t &= t - 1) forbidden[std::countr_zero(t)] ^= bit(c);
			blocked[c] ^= change;
		}
	}
	int solve(Mask vertices, bool connected = false) {
		if (!vertices) return 0;
		if (std::has_single_bit(vertices)) {
			if constexpr (Restore) result[std::countr_zero(vertices)] = 0;
			return 1;
		}
		for (int complement = connected; complement < 2; ++complement) {
			Mask part = vertices & -vertices;
			for (Mask todo = part; todo;) {
				Mask neighbors = adjacent[std::countr_zero(todo)];
				if (complement) neighbors = ~neighbors;
				Mask add = vertices & neighbors & ~part;
				todo = (todo & (todo - 1)) | add;
				part |= add;
			}
			Mask rest = vertices ^ part;
			if (rest) {
				int a = solve(part), b = solve(rest);
				if (!complement) return std::max(a, b);
				if constexpr (Restore)
					for (Mask s = rest; s; s &= s - 1) result[std::countr_zero(s)] += a;
				return a + b;
			}
		}
		best = std::popcount(vertices) + 1;
		lower = 0;
		for (Mask s = vertices; s; s &= s - 1) forbidden[std::countr_zero(s)] = 0;
		std::fill_n(blocked, best - 1, Mask(0));
		Mask remaining = vertices;
		for (Mask clique = vertices; clique;) {
			int v = select(clique, false);
			clique &= adjacent[v];
			remaining ^= bit(v);
			blocked[lower] = adjacent[v] & remaining;
			for (Mask s = blocked[lower]; s; s &= s - 1) forbidden[std::countr_zero(s)] |= bit(lower);
			if constexpr (Restore) color[v] = lower;
			++lower;
		}
		Mask peeled = 0;
		for (Mask s = remaining; s; s &= s - 1) {
			int v = std::countr_zero(s);
			if (std::popcount(adjacent[v] & vertices) < lower) {
				if constexpr (Restore) peeled |= bit(v);
				remaining ^= bit(v);
				vertices ^= bit(v);
			}
		}
		search(remaining, lower, vertices);
		if constexpr (Restore) while (peeled) {
			int v = 63 - std::countl_zero(peeled);
			peeled ^= bit(v);
			Mask used = 0;
			for (Mask t = adjacent[v] & vertices; t; t &= t - 1) used |= bit(result[std::countr_zero(t)]);
			result[v] = std::countr_zero(~used);
			vertices |= bit(v);
		}
		return best;
	}
	int solve_blocks(Mask unseen) {
		struct Block {
			Mask others;
			int anchor;
		} blocks[64];
		int count = 0;
		auto visit = [&](auto &&self, int v, Mask ancestors, Mask &group) -> Mask {
			unseen ^= bit(v);
			group = bit(v);
			Mask back = adjacent[v] & ancestors;
			while (Mask children = adjacent[v] & unseen) {
				Mask child;
				Mask reached = self(self, std::countr_zero(children), ancestors | bit(v), child) & ~bit(v);
				if (!reached) blocks[count++] = {child, v};
				else group |= child, back |= reached;
			}
			return back;
		};
		while (unseen) {
			Mask group;
			visit(visit, std::countr_zero(unseen), 0, group);
		}
		int answer = 1;
		while (count) {
			auto [others, anchor] = blocks[--count];
			if (std::has_single_bit(others)) {
				answer = std::max(answer, 2);
				if constexpr (Restore) result[std::countr_zero(others)] = !result[anchor];
				continue;
			}
			Mask block = others | bit(anchor);
			int wanted = Restore ? result[anchor] : 0;
			answer = std::max(answer, solve(block, true));
			if constexpr (Restore) {
				int local = result[anchor];
				if (local == wanted) continue;
				for (Mask s = block; s; s &= s - 1) {
					int &c = result[std::countr_zero(s)];
					if (c == local) c = wanted;
					else if (c == wanted) c = local;
				}
			}
		}
		return answer;
	}
	int run(int n, std::span<const std::pair<int, int>> edges, int *out) {
		assert(0 <= n && n <= 64);
		for (auto [u, v] : edges) {
			assert(0 <= u && u < n && 0 <= v && v < n && u != v);
			adjacent[u] |= bit(v);
			adjacent[v] |= bit(u);
		}
		result = out;
		return n ? solve_blocks(first(n)) : 0;
	}
};
}

[[nodiscard]] inline int chromatic_number(int n, std::span<const std::pair<int, int>> edges) {
	chromatic_number_detail::Solver<false> solver;
	return solver.run(n, edges, nullptr);
}

[[nodiscard]] inline std::vector<int> minimum_vertex_coloring(int n, std::span<const std::pair<int, int>> edges) {
	assert(0 <= n && n <= 64);
	std::vector<int> result(n);
	chromatic_number_detail::Solver<true> solver;
	solver.run(n, edges, result.data());
	return result;
}

#endif
