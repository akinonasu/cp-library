#ifndef OFFLINE_DYNAMIC_CONNECTIVITY_HPP
#define OFFLINE_DYNAMIC_CONNECTIVITY_HPP

#include "../components/offline_time_segments.hpp"
#include "../components/radix_sort.hpp"
#include "../data_structure/rollback_union_find.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

class OfflineDynamicConnectivity {
	struct Event { std::uint64_t key; int time; bool remove; };
	struct Query { int type, u, v; };
	int n_;
	std::vector<Event> events_;
	std::vector<Query> queries_;
	void check_([[maybe_unused]] int v) const { assert(0 <= v && v < n_); }
	void update_(int u, int v, bool remove) {
		check_(u), check_(v);
		if (u == v) return;
		assert(events_.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()));
		if (u > v) std::swap(u, v);
		std::uint64_t key = (std::uint64_t(static_cast<unsigned>(u)) << 32) | static_cast<unsigned>(v);
		events_.push_back({key, query_count(), remove});
	}
	int query_(int type, int u, int v) {
		assert(queries_.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()));
		int id = query_count();
		queries_.push_back({type, u, v});
		return id;
	}
	template <class Append>
	bool pair_edges_(Append append) const {
		if (events_.empty()) return true;
		struct Slot { int first = -1, count = 0; };
		const auto bits = std::bit_width(events_.size());
		std::vector<Slot> slots(std::size_t(1) << bits);
		std::size_t budget = events_.size();
		for (int i = 0; i < int(events_.size()); ++i) {
			const auto &e = events_[i];
			std::size_t id = e.key * 0x9e3779b97f4a7c15ULL >> (64 - bits);
			while (slots[id].first >= 0 && events_[slots[id].first].key != e.key) {
				if (!budget) return false;
				--budget;
				id = (id + 1) & (slots.size() - 1);
			}
			auto &slot = slots[id];
			if (!e.remove) {
				if (slot.count++ == 0) slot.first = i;
			} else if (slot.count && --slot.count == 0) append(events_[slot.first], e.time);
		}
		for (const auto &slot : slots) if (slot.count) append(events_[slot.first], query_count());
		return true;
	}
	template <class State, class Visit>
	void sweep_(State &state, Visit &visit, const std::vector<OfflineTimeSegments::Interval> &intervals,
				const std::vector<std::pair<int, int>> &edges, int first_end) const {
		auto process = [&](int id) { visit(id, std::as_const(state.uf)); };
		std::vector<int> head(queries_.size() + 1, -1), next(intervals.size());
		auto add = [&](int id, int time) {
			next[id] = head[time];
			head[time] = id;
		};
		auto merge = [&](int time) {
			for (int i = head[time]; i != -1; i = next[i]) state.merge(edges[i].first, edges[i].second);
		};
		for (auto [l, r, id] : intervals) add(id, l);
		for (int i = 0; i < first_end; ++i) {
			merge(i);
			process(i);
		}
		state.rollback(0);
		if (first_end < query_count()) {
			std::fill(head.begin(), head.end(), -1);
			for (auto [l, r, id] : intervals) add(id, r);
			for (int i = query_count(); i > first_end; --i) {
				merge(i);
				head[i] = int(state.snapshot());
			}
			for (int i = first_end; i < query_count(); ++i) {
				state.rollback(head[i + 1]);
				process(i);
			}
			state.rollback(0);
		}
	}
	template <bool Hooks, class Link, class Cut, class Visit>
	void run_(Link &link, Cut &cut, Visit &visit) const {
		if (queries_.empty()) return;
		std::vector<OfflineTimeSegments::Interval> intervals;
		std::vector<std::pair<int, int>> edges;
		int first_end = query_count(), last_start = 0;
		intervals.reserve(events_.size() / 2), edges.reserve(events_.size() / 2);
		auto append = [&](const Event &event, int end) {
			if (event.time == end) return;
			first_end = std::min(first_end, end);
			last_start = std::max(last_start, event.time);
			intervals.push_back({event.time, end, static_cast<int>(edges.size())});
			edges.emplace_back(static_cast<int>(event.key >> 32), static_cast<int>(event.key & 0xffffffffU));
		};
		if (!pair_edges_(append)) {
			intervals.clear(), edges.clear();
			first_end = query_count(), last_start = 0;
			auto events = events_;
			stable_radix_sort<10>(events, [](const Event &event) { return event.key; });
			for (std::size_t i = 0; i < events.size();) {
				int count = 0;
				std::size_t start = i;
				do {
					if (!events[i].remove) {
						if (count++ == 0) start = i;
					} else if (count && --count == 0) append(events[start], events[i].time);
					++i;
				} while (i < events.size() && events[i].key == events[start].key);
				if (count) append(events[start], query_count());
			}
		}
		struct State {
			RollbackUnionFind uf;
			Link &link;
			Cut &cut;
			std::size_t snapshot() const { return uf.snapshot(); }
			void merge(int u, int v) {
				if (uf.component_count() == 1) return;
				int a = uf.leader(u), b = uf.leader(v);
				if (a == b) return;
				uf.join_(a, b);
				if constexpr (Hooks) link(a, b);
			}
			void rollback(std::size_t saved) {
				if constexpr (Hooks) {
					while (uf.snapshot() > saved) {
						int b = uf.history_.back().child, a = uf.parent_[b];
						cut(a, b);
						uf.undo();
					}
				} else uf.rollback(saved);
			}
		};
		State state{RollbackUnionFind(n_), link, cut};
		std::size_t capacity = std::min<std::size_t>(n_ ? n_ - 1 : 0, edges.size());
		state.uf.reserve(capacity);
		if (!intervals.empty() && last_start <= first_end) return sweep_(state, visit, intervals, edges, first_end);
		OfflineTimeSegments timeline(query_count(), intervals);
		timeline.run(state, [&](State &s, int id) { s.merge(edges[id].first, edges[id].second); },
			[&](int id, const State &s) { visit(id, s.uf); });
	}

  public:
	explicit OfflineDynamicConnectivity(int n = 0) : n_(n) { assert(n >= 0); }
	void reset(int n) { assert(n >= 0); n_ = n; events_.clear(), queries_.clear(); }
	void reserve(int updates, int queries = 0) {
		assert(updates >= 0 && queries >= 0);
		events_.reserve(updates), queries_.reserve(queries);
	}
	int vertex_count() const { return n_; }
	int query_count() const { return static_cast<int>(queries_.size()); }
	void link(int u, int v) { update_(u, v, false); }
	void cut(int u, int v) { update_(u, v, true); }
	int query_same(int u, int v) { check_(u), check_(v); return query_(0, u, v); }
	int query_size(int v) { check_(v); return query_(1, v, 0); }
	int query_component_count() { return query_(2, 0, 0); }
	int query() { return query_(3, 0, 0); }
	template <class Visit>
	void run(Visit &&visit) const {
		auto noop = [](int, int) {};
		run_<false>(noop, noop, visit);
	}
	template <class Link, class Cut, class Visit>
	void run(Link &&link, Cut &&cut, Visit &&visit) const { run_<true>(link, cut, visit); }
	std::vector<int> solve() const {
		std::vector<int> answers(queries_.size());
		run([&](int id, const RollbackUnionFind &uf) {
			const auto &q = queries_[id];
			if (q.type == 0) answers[id] = uf.same(q.u, q.v);
			else if (q.type == 1) answers[id] = uf.size(q.u);
			else { assert(q.type == 2); answers[id] = uf.component_count(); }
		});
		return answers;
	}
};

#endif
