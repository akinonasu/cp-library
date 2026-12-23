#ifndef CP_DYNAMIC_INTERVAL_SCHEDULING_HPP
#define CP_DYNAMIC_INTERVAL_SCHEDULING_HPP

#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

class DynamicIntervalScheduling {
	using Time = std::uint64_t;
	static constexpr Time sign = Time(1) << 63;
	struct Result {
		int count;
		Time finish;
		bool operator==(const Result &) const = default;
	};
	struct Run;
	using Map = std::shared_ptr<const Run>;
	struct Run {
		Map left, right;
		const Run *first, *last, *sample;
		Time start;
		Result value;
		int stamp;
		Run(Time x, Result v, int t) : first(this), last(this), sample(this), start(x), value(v), stamp(t) {}
		Run(Map l, Map r) : left(l), right(r), first(l->first), last(r->last),
			sample(l->sample->stamp > r->sample->stamp ? l->sample : r->sample),
			start(r->first->start), value{}, stamp(0) {}
		int height() const { return std::bit_width(first->start ^ last->start); }
	};
	static Map leaf(Time x, Result v, int stamp = 0) {
		return std::make_shared<Run>(x, v, stamp);
	}
	static Map join(const Map &a, const Map &b) {
		if (!a) return b;
		if (!b) return a;
		int h = std::bit_width(a->first->start ^ b->last->start);
		if (a->height() == h) return std::make_shared<Run>(a->left, join(a->right, b));
		if (b->height() == h) return std::make_shared<Run>(join(a, b->left), b->right);
		return std::make_shared<Run>(a, b);
	}
	static Map prefix(const Map &m, Time x) {
		if (m->first->start >= x) return {};
		if (m->last->start < x) return m;
		if (x <= m->start) return prefix(m->left, x);
		return join(m->left, prefix(m->right, x));
	}
	static Map suffix(const Map &m, Time x) {
		if (m->last->start <= x) return {};
		if (m->first->start > x) return m;
		if (x >= m->start) return suffix(m->right, x);
		return join(suffix(m->left, x), m->right);
	}
	static Map append(const Map &a, const Map &b) {
		if (!a || a->last->value != b->first->value) return join(a, b);
		auto tail = suffix(b, b->first->start);
		if (a->last->stamp >= b->first->stamp) return join(a, tail);
		auto last = leaf(a->last->start, a->last->value, b->first->stamp);
		return join(join(prefix(a, a->last->start), last), tail);
	}
	static const Run *at(const Map &m, Time x) {
		auto p = m.get();
		while (p->left) p = (x < p->start ? p->left : p->right).get();
		return p;
	}
	static Result scan(const Map &m, Time x) {
		auto v = at(m, x)->value;
		return v.count ? v : Result{0, x};
	}
	static Map slice(const Map &m, Time l, Time r) {
		if (!m) return leaf(l, {});
		auto a = r < UINT64_MAX ? prefix(m, r + 1) : m;
		if (!l) return a;
		auto p = at(a, l);
		return join(leaf(l, p->value, p->stamp), suffix(a, l));
	}
	static Time lower(const Map &m, int count, Time finish) {
		auto p = m.get();
		while (p->left) {
			auto v = p->left->last->value;
			p = (v.count < count || (v.count == count && v.finish >= finish) ? p->left : p->right).get();
		}
		return p->start;
	}
	static const Run *marked(const Run *p, Time l, Time r, int base) {
		if (p->sample->stamp <= base || p->first->start > r || p->last->start < l) return nullptr;
		if (l <= p->first->start && p->last->start <= r) return p->sample;
		if (auto q = marked(p->left.get(), l, r, base)) return q;
		return marked(p->right.get(), l, r, base);
	}
	static const Run *witness(const Map &m, Time l, Time r, int base) {
		auto p = at(m, l);
		return p->stamp > base ? p : marked(m.get(), l, r, base);
	}

	struct Repair {
		const Map &left, &right;
		Map base, old;
		int previous, stamp;
		Time dirty;
		Map result;
		std::vector<Time> pending;
		Time step(Time l, Time r) {
			auto emit = [&](Map m) {
				result = append(result, m);
				return r;
			};
			if (old) {
				auto a = scan(old, l), b = scan(old, r);
				if (!a.count) return emit(leaf(l, {}));
				if (a.count != b.count) return lower(old, b.count, 0) - 1;
				if (dirty < a.finish || dirty > b.finish) return emit(slice(old, l, r));
				if (a.finish != b.finish) return lower(old, a.count, dirty + (dirty == a.finish)) - 1;
			}
			auto a = scan(left, l), b = scan(left, r);
			if (a.count != b.count) return lower(left, b.count, 0) - 1;
			auto c = scan(right, a.finish), d = scan(right, b.finish);
			auto lift = [&](Time x) { return a.count ? lower(left, a.count, x) : x; };
			if (c.count != d.count) return lift(lower(right, d.count, 0)) - 1;
			if (!a.count && !c.count) return emit(leaf(l, {}));
			Time z;
			if (auto p = witness(left, l, r, previous)) z = scan(right, p->value.finish).finish;
			else if (auto q = witness(right, a.finish, b.finish, previous)) z = q->value.finish;
			else return emit(slice(base, l, r));
			if (c.finish == d.finish) return emit(leaf(l, {a.count + c.count, c.finish}, stamp));
			z += z == c.finish;
			return lift(c.count ? lower(right, c.count, z) : z) - 1;
		}
		Map build(Time bound) {
			if (!old && left->sample->stamp <= previous && right->sample->stamp <= previous)
				return slice(base, 0, bound);
			Time l = 0, r = bound;
			for (;;) {
				Time end = step(l, r);
				assert(l <= end && end <= r);
				if (end < r) {
					if (r != bound) pending.push_back(r);
					r = end;
				} else {
					if (r == bound) return result;
					l = r + 1;
					if (pending.empty()) r = bound;
					else {
						r = pending.back();
						pending.pop_back();
					}
				}
			}
		}
	};

	struct Key {
		static constexpr int bits = 96;
		Time finish;
		int id;
		int height(Key other) const {
			return finish == other.finish ? int(std::bit_width(unsigned(id ^ other.id)))
				: 32 + int(std::bit_width(finish ^ other.finish));
		}
		bool side(int h) const { return h > 32 ? (finish >> (h - 33)) & 1 : (unsigned(id) >> (h - 1)) & 1; }
		Time bound(int h) const {
			if (h <= 32) return finish;
			return h == bits ? 0 : (finish >> (h - 32)) << (h - 32);
		}
	};
	struct Node;
	using Tree = std::shared_ptr<const Node>;
	struct Node {
		Key key;
		int height, latest;
		Map map;
		Tree left, right;
		Node(Key k, Time start) : key(k), height(0), latest(k.id + 1),
			map(join(leaf(0, {1, k.finish}, latest), leaf(start + 1, {}))) {}
		Node(Tree a, Tree b, Map m) : key(a->key), height(key.height(b->key)),
			latest(std::max(a->latest, b->latest)), map(m), left(a), right(b) {}
	};
	static std::pair<Tree, Tree> split(const Tree &p, int h) {
		if (!p) return {};
		if (p->height == h) return {p->left, p->right};
		return p->key.side(h) ? std::pair{Tree{}, p} : std::pair{p, Tree{}};
	}
	static Tree attach(const Tree &p, const Tree &job) {
		if (!p) return job;
		int h = std::max(p->height, p->key.height(job->key));
		auto [a, b] = split(p, h);
		if (job->key.side(h)) b = attach(b, job);
		else a = attach(a, job);
		return std::make_shared<Node>(a, b, Map{});
	}
	struct Frame {
		int previous, stamp;
		Tree root;
		Tree combine(const Tree &a, const Tree &b, const Tree &base, Map old = {}, Time dirty = 0) const {
			if (!a || !b) return a ? a : b;
			if (std::max(a->latest, b->latest) <= previous) return base;
			if (old && old->first->value.finish != dirty && old->last->value.finish != dirty &&
				(!old->left || (!old->left->left && !old->right->left)))
				return std::make_shared<Node>(a, b, old);
			Repair repair{a->map, b->map, base ? base->map : Map{}, old, previous, stamp, dirty, {}, {}};
			Time bound = a->key.bound(a->key.height(b->key));
			return std::make_shared<Node>(a, b, repair.build(bound));
		}
		Tree build(const Tree &p, const Tree &base) const {
			if (p->latest <= previous) return base;
			if (!base && p->map) return p;
			auto [a, b] = split(base, p->height);
			return combine(build(p->left, a), build(p->right, b), base);
		}
		Tree erase(const Tree &p, const Tree &base, Key k, Time *dirty_by_height) const {
			if (p->latest <= previous) return base;
			if (!p->height) return {};
			auto [a, b] = split(base, p->height);
			auto x = p->left, y = p->right;
			Time dirty;
			if (k.side(p->height)) {
				y = erase(y, b, k, dirty_by_height);
				dirty = dirty_by_height[p->right->height];
			}
			else {
				x = erase(x, a, k, dirty_by_height);
				dirty = scan(y->map, dirty_by_height[p->left->height]).finish;
			}
			dirty_by_height[p->height] = dirty;
			return combine(x, y, base, p->map, dirty);
		}
	};
	std::vector<Frame> frames_;
	std::vector<Time> ends_;
	int size_ = 0;

  public:
	int size() const { return size_; }
	bool empty() const { return !size_; }
	int maximum_size() const {
		if (!size_) return 0;
		const auto &p = frames_.back().root;
		return p ? p->map->first->value.count : 0;
	}
	int insert(std::int64_t l, std::int64_t r) {
		assert(l < r && ends_.size() < std::size_t(std::numeric_limits<int>::max()));
		int id = int(ends_.size()), stamp = id + 1;
		Time finish = Time(r) ^ sign;
		auto job = std::make_shared<Node>(Key{finish, id}, Time(l) ^ sign);
		auto p = attach(frames_.empty() ? Tree{} : frames_.back().root, job);
		frames_.resize(frames_.size() - std::countr_zero(unsigned(stamp)));
		int previous = frames_.empty() ? 0 : frames_.back().stamp;
		Frame frame{previous, stamp, {}};
		frame.root = frame.build(p, frames_.empty() ? Tree{} : frames_.back().root);
		frames_.push_back(std::move(frame));
		ends_.push_back(finish);
		++size_;
		return id;
	}
	bool erase(int id) {
		if (id < 0 || std::size_t(id) >= ends_.size() || !ends_[id]) return false;
		Time dirty_by_height[Key::bits + 1];
		dirty_by_height[0] = ends_[id];
		Tree base;
		for (auto &frame : frames_) {
			if (frame.stamp > id) {
				frame.root = frame.erase(frame.root, base, {dirty_by_height[0], id}, dirty_by_height);
			}
			base = frame.root;
		}
		ends_[id] = 0;
		--size_;
		return true;
	}
	void clear() {
		std::vector<Frame>().swap(frames_);
		std::vector<Time>().swap(ends_);
		size_ = 0;
	}
};

#endif
