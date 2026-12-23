#ifndef CP_DYNAMIC_LIS_HPP
#define CP_DYNAMIC_LIS_HPP

#include "../components/range_lis.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cmath>
#include <deque>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

template<class T, class Compare = std::less<>>
class DynamicLIS {
	struct Top;
	using Root = Top *;
	struct Top {
		Root left, right;
		int size, height;
		T value;
		bool fresh;
	};
	static int count(Root p) { return p ? p->size : 0; }
	static int height(Root p) { return p ? p->height : 0; }
	static const T &select(Root p, int i) {
		for (;;) {
			int k = count(p->left);
			if (i == k) return p->value;
			if (i < k) p = p->left;
			else i -= k + 1, p = p->right;
		}
	}
	struct Arena {
		std::deque<Top> nodes;
		bool writing = false;
		Root make(Root a, const T &x, Root b) {
			return &nodes.emplace_back(Top{a, b, count(a) + 1 + count(b), 1 + std::max(height(a), height(b)), x, writing});
		}
		Root balance(Root a, const T &x, Root b) {
			if (height(a) > height(b) + 1) {
				Root c = a->right;
				if (height(a->left) >= height(c)) return make(a->left, a->value, make(c, x, b));
				return make(make(a->left, a->value, c->left), c->value, make(c->right, x, b));
			}
			if (height(b) > height(a) + 1) {
				Root c = b->left;
				if (height(b->right) >= height(c)) return make(make(a, x, c), b->value, b->right);
				return make(make(a, x, c->left), c->value, make(c->right, b->value, b->right));
			}
			return make(a, x, b);
		}
		Root insert(Root p, int i, const T &x, bool replace = false) {
			if (!p) return make(nullptr, x, nullptr);
			int k = count(p->left);
			if (replace && i == k) {
				if (!p->fresh) return make(p->left, x, p->right);
				p->value = x;
				return p;
			}
			Root a = p->left, b = p->right;
			if (i <= k) a = insert(a, i, x, replace);
			else b = insert(b, i - k - 1, x, replace);
			if (!p->fresh || std::abs(height(a) - height(b)) > 1) return balance(a, p->value, b);
			p->left = a;
			p->right = b;
			p->size = count(a) + count(b) + 1;
			p->height = std::max(height(a), height(b)) + 1;
			return p;
		}
		Root erase(Root p, int i) {
			int k = count(p->left);
			if (i < k) return balance(erase(p->left, i), p->value, p->right);
			if (i > k) return balance(p->left, p->value, erase(p->right, i - k - 1));
			if (!p->left || !p->right) return p->left ? p->left : p->right;
			return balance(p->left, select(p->right, 0), erase(p->right, 0));
		}
	};
	struct Jump {
		int left, right, sum;
	};
	struct Block {
		std::vector<T> word, keys;
		Root out = nullptr;
		std::vector<Jump> jumps;
		std::vector<int> rows, profiles, offsets;
		int cursor = 0, stride = 0, base = 0;
		int size() const { return int(word.size()); }
		int put(int a, int b, int sum) {
			jumps[cursor] = {a, b, sum};
			return cursor++;
		}
		int add(int v, int l, int r, int i, int delta) {
			if (!delta) return v;
			auto [a, b, sum] = jumps[v];
			if (r - l > 1) {
				int m = (l + r) / 2;
				if (i < m) a = add(a, l, m, i, delta);
				else b = add(b, m, r, i, delta);
			}
			return put(a, b, sum + delta);
		}
		int merge(int a, int b, int l, int r, int lead) {
			if (jumps[b].sum <= lead + jumps[a].sum) return a;
			if (!jumps[a].sum && !lead) return b;
			if (r - l == 1) return put(0, 0, jumps[b].sum - lead);
			int m = (l + r) / 2, x = jumps[a].left, y = jumps[b].right;
			int gap = lead + jumps[x].sum - jumps[jumps[b].left].sum;
			if (gap < 0) x = merge(x, jumps[b].left, l, m, lead);
			else y = merge(jumps[a].right, y, m, r, gap);
			return put(x, y, jumps[b].sum - lead);
		}
		int profile(int l, int r) const {
			return r - l == 1 ? rows[l] : profiles[(l + r) / 2];
		}
		void combine(int l, int m, int r) {
			cursor = base + (m - 1) * stride;
			int b = add(profile(m, r), 0, size(), m, offsets[m]);
			profiles[m] = merge(profile(l, m), b, 0, size(), 0);
		}
		void build(int l, int r, const std::vector<int> &ranks) {
			if (r - l == 1) return;
			int m = (l + r) / 2;
			build(l, m, ranks);
			build(m, r, ranks);
			offsets[m] = ranks[m] - ranks[l];
			combine(l, m, r);
		}
		void compile(const std::vector<int> &order, const std::vector<int> &ranks) {
			int n = size();
			if (!n) return;
			auto end = range_lis_detail::seaweed(order);
			stride = 2 * (1 + std::bit_width(unsigned(n - 1)));
			base = 1 + n * stride;
			jumps.resize(base + (n - 1) * stride);
			rows.resize(n);
			profiles.resize(n);
			offsets.resize(n);
			cursor = 1;
			int v = 0;
			for (int i = n - 1; i >= 0; --i) {
				v = add(v, 0, n, i, 1);
				if (end[i] >= 0) v = add(v, 0, n, end[i], -1);
				rows[i] = v;
			}
			build(0, n, ranks);
		}
		void repair(int l, int r, int cut, int delta) {
			if (cut <= l || r <= cut) return;
			int m = (l + r) / 2;
			if (cut <= m) {
				offsets[m] += delta;
				repair(l, m, cut, delta);
			} else repair(m, r, cut, delta);
			combine(l, m, r);
		}
		int prefix(int k) const {
			int v = profile(0, size()), l = 0, r = size(), sum = 0;
			while (l < k && k < r) {
				int m = (l + r) / 2;
				if (k <= m) v = jumps[v].left, r = m;
				else sum += jumps[jumps[v].left].sum, v = jumps[v].right, l = m;
			}
			return sum + (r == k ? jumps[v].sum : 0);
		}
	};
	struct Chain {
		std::vector<Block> blocks;
		std::vector<Arena> storage;
		int used = 0, length = 0;
		Root input(int i) const { return i ? blocks[i - 1].out : nullptr; }
		int locate(int &pos, bool gap) const {
			int i = 0;
			while (pos >= blocks[i].size() + int(gap)) pos -= blocks[i++].size();
			return i;
		}
		std::vector<T> slice(int pos, int len) const {
			std::vector<T> result;
			result.reserve(len);
			for (int i = 0; i < used && len; ++i) {
				const auto &b = blocks[i];
				if (pos >= b.size()) pos -= b.size();
				else {
					int k = std::min(len, b.size() - pos);
					result.insert(result.end(), b.word.begin() + pos, b.word.begin() + pos + k);
					len -= k;
					pos = 0;
				}
			}
			return result;
		}
	};
	Compare less_;
	Chain live_, next_;
	int capacity_ = 0, width_ = 0;

	int rank(Root p, const T &x, bool closed = false) const {
		int k = 0;
		while (p) {
			if (closed ? !less_(x, p->value) : less_(p->value, x)) {
				k += count(p->left) + 1;
				p = p->right;
			} else p = p->left;
		}
		return k;
	}
	void compile(Block &b, Root in) {
		int n = b.size();
		std::vector<int> order(n), ranks;
		std::iota(order.begin(), order.end(), 0);
		std::sort(order.begin(), order.end(), [&](int i, int j) {
			if (less_(b.word[i], b.word[j])) return true;
			if (less_(b.word[j], b.word[i])) return false;
			return i > j;
		});
		b.keys.clear();
		ranks.reserve(n);
		for (int i : order) {
			b.keys.push_back(b.word[i]);
			ranks.push_back(rank(in, b.word[i]));
		}
		b.compile(order, ranks);
	}
	void append(Chain &chain, std::vector<T> word) {
		int i = chain.used++;
		Arena &arena = chain.storage[i];
		Block &b = chain.blocks[i];
		b.word = std::move(word);
		chain.length += b.size();
		b.out = chain.input(i);
		compile(b, b.out);
		auto start = arena.nodes.size();
		arena.writing = true;
		for (const auto &x : b.word) b.out = arena.insert(b.out, rank(b.out, x), x, true);
		arena.writing = false;
		for (auto j = start; j < arena.nodes.size(); ++j) arena.nodes[j].fresh = false;
	}
	std::optional<T> pass(Block &b, Root in, const T &x, int delta, const T *removed = nullptr) {
		if (!b.size() || less_(x, b.keys.front())) return x;
		int cut = int(std::upper_bound(b.keys.begin(), b.keys.end(), x, less_) - b.keys.begin());
		b.repair(0, b.size(), cut, delta);
		int offset = rank(in, b.keys.front());
		if (std::max(count(in), offset + b.jumps[b.profile(0, b.size())].sum) == count(b.out) - int(removed != nullptr)) return {};
		auto differs = [&](const T &y) {
			int k = int(std::upper_bound(b.keys.begin(), b.keys.end(), y, less_) - b.keys.begin());
			int score = k ? offset + b.prefix(k) : 0;
			return std::max(rank(in, y, true), score) != rank(b.out, y, true) - int(removed && !less_(y, *removed));
		};
		if (differs(x)) return x;
		std::optional<T> result;
		Root p = delta < 0 ? b.out : in;
		while (p) {
			if (less_(x, p->value) && differs(p->value)) result = p->value, p = p->left;
			else p = p->right;
		}
		if (delta > 0) {
			int l = cut, r = b.size();
			while (l < r) {
				int m = (l + r) / 2;
				if (differs(b.keys[m])) r = m;
				else l = m + 1;
			}
			if (l < b.size() && (!result || less_(b.keys[l], *result))) result = b.keys[l];
		}
		assert(result);
		return result;
	}
	void adjust(Chain &chain, Arena &arena, int i, int pos, const T &x, bool adding) {
		const auto &word = chain.blocks[i].word;
		Arena temp;
		temp.writing = true;
		Root p = chain.input(i);
		for (int j = 0; j < pos; ++j) p = temp.insert(p, rank(p, word[j]), word[j], true);
		int k = rank(p, x);
		std::optional<T> a, b = x;
		if (k < count(p)) {
			a = select(p, k);
			if (!less_(x, *a)) return;
			p = temp.erase(p, k);
		}
		for (int j = pos + !adding; j < int(word.size()); ++j) {
			const auto &z = word[j];
			k = rank(p, z);
			auto step = [&](std::optional<T> &extra) {
				if (!extra || less_(*extra, z)) return;
				if (k == count(p)) extra.reset();
				else if (less_(*extra, select(p, k))) extra = select(p, k);
			};
			step(a);
			step(b);
			if (!a && !b) return;
			p = temp.insert(p, k, z, true);
		}
		if (!adding) std::swap(a, b);
		while (a || b) {
			if (a && b && !less_(*a, *b) && !less_(*b, *a)) return;
			auto &out = chain.blocks[i].out;
			bool last = i + 1 == chain.used;
			if (a) {
				out = arena.erase(out, rank(out, *a));
				if (!last) a = pass(chain.blocks[i + 1], out, *a, -1);
			}
			if (b) {
				out = arena.insert(out, rank(out, *b), *b);
				if (!last) b = pass(chain.blocks[i + 1], out, *b, 1, a ? &*a : nullptr);
			}
			if (last) return;
			++i;
		}
	}
	void edit(Chain &chain, int pos, bool remove, const T *value) {
		int i = chain.locate(pos, !remove);
		auto &b = chain.blocks[i];
		auto &arena = chain.storage[next_.used];
		if (remove) {
			adjust(chain, arena, i, pos, b.word[pos], false);
			b.word.erase(b.word.begin() + pos);
			--chain.length;
		}
		if (value) {
			adjust(chain, arena, i, pos, *value, true);
			b.word.insert(b.word.begin() + pos, *value);
			++chain.length;
		}
		compile(b, chain.input(i));
	}
	int update(int pos, bool remove, const T *value) {
		next_.storage[next_.used].nodes.clear();
		if (pos < next_.length) edit(next_, pos, remove, value);
		edit(live_, pos, remove, value);
		append(next_, live_.slice(next_.length, std::min(capacity_ / width_ + 2, size() - next_.length)));
		if (next_.used == width_) {
			assert(next_.length == size());
			std::swap(live_, next_);
			next_.used = next_.length = 0;
		}
		return length();
	}
	void init(const std::vector<T> &values, int capacity) {
		assert(capacity >= 0 && values.size() <= std::size_t(std::numeric_limits<int>::max()));
		capacity_ = std::max(capacity, int(values.size()));
		bool ordered = !values.empty() && std::adjacent_find(values.begin(), values.end(),
			[&](const T &a, const T &b) { return !less_(a, b); }) == values.end();
		width_ = std::max(1, int(std::ceil(std::sqrt(double(capacity_)) * (ordered ? 1 : 3))));
		for (Chain *c : {&live_, &next_}) {
			*c = Chain{};
			c->blocks.resize(width_);
			c->storage.resize(width_);
		}
		for (int i = 0; i < width_; ++i) {
			int l = live_.length;
			int r = l + std::min(capacity_ / width_ + 1, int(values.size()) - l);
			append(live_, std::vector<T>(values.begin() + l, values.begin() + r));
		}
	}

  public:
	explicit DynamicLIS(int capacity = 0, Compare compare = {}) : less_(std::move(compare)) {
		init({}, capacity);
	}
	explicit DynamicLIS(const std::vector<T> &values, int capacity = 0, Compare compare = {}) : less_(std::move(compare)) {
		init(values, capacity);
	}
	DynamicLIS(const DynamicLIS &other) : DynamicLIS(other.live_.slice(0, other.size()), other.capacity_, other.less_) {}
	DynamicLIS &operator=(const DynamicLIS &other) {
		if (this != &other) *this = DynamicLIS(other);
		return *this;
	}
	DynamicLIS(DynamicLIS &&other) : less_(std::move(other.less_)), live_(std::move(other.live_)),
		next_(std::move(other.next_)), capacity_(other.capacity_), width_(other.width_) {
		other.live_ = other.next_ = Chain{};
		other.capacity_ = other.width_ = 0;
	}
	DynamicLIS &operator=(DynamicLIS &&other) {
		if (this != &other) {
			less_ = std::move(other.less_);
			live_ = std::move(other.live_);
			next_ = std::move(other.next_);
			capacity_ = other.capacity_;
			width_ = other.width_;
			other.live_ = other.next_ = Chain{};
			other.capacity_ = other.width_ = 0;
		}
		return *this;
	}
	int size() const { return live_.length; }
	bool empty() const { return !size(); }
	int length() const { return count(live_.input(live_.used)); }
	T get(int pos) const {
		assert(0 <= pos && pos < size());
		int i = live_.locate(pos, false);
		return live_.blocks[i].word[pos];
	}
	int insert(int pos, T value) {
		assert(0 <= pos && pos <= size() && size() < std::numeric_limits<int>::max());
		if (size() == capacity_) {
			int growth = std::min(std::max(1, capacity_), std::numeric_limits<int>::max() - capacity_);
			init(live_.slice(0, size()), capacity_ + growth);
		}
		return update(pos, false, &value);
	}
	int erase(int pos) {
		assert(0 <= pos && pos < size());
		return update(pos, true, nullptr);
	}
	int set(int pos, T value) {
		assert(0 <= pos && pos < size());
		return update(pos, true, &value);
	}
	void clear() { init({}, 0); }
};

#endif
