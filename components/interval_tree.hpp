#ifndef INTERVAL_TREE_HPP
#define INTERVAL_TREE_HPP

#include <algorithm>
#include <array>
#include "assert.hpp"
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <tuple>
#include <utility>

namespace interval_detail {
template<class T, class Mapped, class Size, bool TrackContinuity>
class Tree {
public:
	using value_type = std::pair<const T, Mapped>;
	static Size length(const T &l, const T &r) { return static_cast<Size>(r) - static_cast<Size>(l); }

private:
	struct Link { Link *prev, *next; };
	struct Node : Link {
		value_type entry;
		Node *left = nullptr, *right = nullptr;
		Node *first = this, *last = this;
		Size sum;
		int height = 1;
		bool solid = true;
		Node(const T &key, Mapped mapped)
			: Link{nullptr, nullptr}, entry(key, std::move(mapped)), sum(length(key, endpoint(this))) {}
	};
	mutable Link anchor{&anchor, &anchor};
	Node *root = nullptr;
	std::size_t count_ = 0;
	static Node *node(Link *p) { return static_cast<Node *>(p); }
	static const T &endpoint(const Node *p) {
		if constexpr (TrackContinuity) return p->entry.second.right;
		else return p->entry.second;
	}
	static T &endpoint(Node *p) {
		if constexpr (TrackContinuity) return p->entry.second.right;
		else return p->entry.second;
	}
	static int height(const Node *p) { return p ? p->height : 0; }
	static void pull(Node *p) {
		auto *l = p->left, *r = p->right;
		p->height = 1 + (std::max)(height(l), height(r));
		p->first = l ? l->first : p;
		p->last = r ? r->last : p;
		p->sum = length(p->entry.first, endpoint(p));
		if (l) p->sum += l->sum;
		if (r) p->sum += r->sum;
		if constexpr (TrackContinuity)
			p->solid = (!l || (l->solid && endpoint(l->last) == p->entry.first)) &&
				(!r || (r->solid && endpoint(p) == r->first->entry.first));
	}
	static Node *rotate_left(Node *p) {
		Node *q = p->right;
		p->right = q->left;
		q->left = p;
		pull(p);
		pull(q);
		return q;
	}
	static Node *rotate_right(Node *p) {
		Node *q = p->left;
		p->left = q->right;
		q->right = p;
		pull(p);
		pull(q);
		return q;
	}
	static Node *balance(Node *p) {
		if (height(p->left) > height(p->right) + 1) {
			if (height(p->left->right) > height(p->left->left)) p->left = rotate_left(p->left);
			return rotate_right(p);
		}
		if (height(p->right) > height(p->left) + 1) {
			if (height(p->right->left) > height(p->right->right)) p->right = rotate_right(p->right);
			return rotate_left(p);
		}
		pull(p);
		return p;
	}
	static Node *join(Node *l, Node *p, Node *r) {
		if (height(l) > height(r) + 1) {
			l->right = join(l->right, p, r);
			return balance(l);
		}
		if (height(r) > height(l) + 1) {
			r->left = join(l, p, r->left);
			return balance(r);
		}
		p->left = l;
		p->right = r;
		pull(p);
		return p;
	}
	static std::pair<Node *, Node *> split(Node *p, const T &x) {
		if (!p) return {};
		if (p->entry.first < x) {
			auto [l, r] = split(p->right, x);
			return {join(p->left, p, l), r};
		}
		auto [l, r] = split(p->left, x);
		return {l, join(r, p, p->right)};
	}
	static Node *drop_last(Node *p) {
		if (!p->right) return p->left;
		p->right = drop_last(p->right);
		return balance(p);
	}
	static Node *concat(Node *l, Node *r) {
		if (!l || !r) return l ? l : r;
		auto *p = l->last;
		return join(drop_last(l), p, r);
	}
	static Node *insert(Node *p, Node *q) {
		if (!p) return q;
		if (q->entry.first < p->entry.first) p->left = insert(p->left, q);
		else p->right = insert(p->right, q);
		return balance(p);
	}
	static Node *remove(Node *p, Node *q) {
		if (p == q) return concat(p->left, p->right);
		if (q->entry.first < p->entry.first) p->left = remove(p->left, q);
		else p->right = remove(p->right, q);
		return balance(p);
	}
	static Node *replace_node(Node *p, const Node *old, Node *next) {
		if (p == old) {
			next->left = p->left;
			next->right = p->right;
			p = next;
		} else if (old->entry.first < p->entry.first) p->left = replace_node(p->left, old, next);
		else p->right = replace_node(p->right, old, next);
		pull(p);
		return p;
	}
	static void refresh(Node *p, const Node *q) {
		if (p != q) refresh(q->entry.first < p->entry.first ? p->left : p->right, q);
		pull(p);
	}
	void link_before(Link *hint, Node *p) {
		p->prev = hint->prev;
		p->next = hint;
		hint->prev->next = p;
		hint->prev = p;
		++count_;
	}
	static Node *build_sorted(Link *&p, std::size_t n) {
		if (!n) return nullptr;
		Node *l = build_sorted(p, n / 2);
		Node *q = node(p);
		p = p->next;
		q->left = l;
		q->right = build_sorted(p, n - n / 2 - 1);
		pull(q);
		return q;
	}
	void fix_anchor() noexcept {
		if (count_) anchor.next->prev = anchor.prev->next = &anchor;
		else anchor = {&anchor, &anchor};
	}
	template<bool Prefix>
	static Size partial(const Node *p, const T &x) {
		if (p && (Prefix ? endpoint(p->last) <= x : x <= p->first->entry.first)) return p->sum;
		Size result = 0;
		while (p) {
			const auto &l = p->entry.first;
			const auto &r = endpoint(p);
			const Node *take = Prefix ? p->left : p->right;
			const Node *next = Prefix ? p->right : p->left;
			if (Prefix ? x <= l : r <= x) {
				p = take;
				continue;
			}
			if (take) result += take->sum;
			if (Prefix ? x < r : l < x) {
				result += Prefix ? length(l, x) : length(x, r);
				break;
			}
			result += length(l, r);
			p = next;
		}
		return result;
	}
	const Node *overlap(const T &l, const T &r) const {
		for (const Node *p = root; p;) {
			if (r <= p->entry.first) p = p->left;
			else if (endpoint(p) <= l) p = p->right;
			else return p;
		}
		return nullptr;
	}
	template<bool Reverse>
	static bool reaches(const Node *p, const T *edge, const T &limit) {
		auto before = [](const T &a, const T &b) { return Reverse ? b < a : a < b; };
		auto start = [](const Node *q) -> const T & { return Reverse ? endpoint(q->last) : q->first->entry.first; };
		auto end = [](const Node *q) -> const T & { return Reverse ? q->first->entry.first : endpoint(q->last); };
		while (p) {
			if (start(p) != *edge || before(end(p), limit)) return false;
			if (p->solid) return true;
			const auto &a = Reverse ? endpoint(p) : p->entry.first;
			const auto &b = Reverse ? p->entry.first : endpoint(p);
			const Node *near = Reverse ? p->right : p->left;
			if (!before(a, limit)) { p = near; continue; }
			if (near && (!near->solid || end(near) != a)) return false;
			if (!before(b, limit)) return true;
			edge = &b;
			p = Reverse ? p->left : p->right;
		}
		return false;
	}

public:
	class const_iterator {
		Link *p = nullptr;
		explicit const_iterator(Link *p) : p(p) {}
		friend class Tree;
	public:
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = Tree::value_type;
		using difference_type = std::ptrdiff_t;
		using pointer = const value_type *;
		using reference = const value_type &;
		const_iterator() = default;
		reference operator*() const { return node(p)->entry; }
		pointer operator->() const { return std::addressof(**this); }
		const_iterator &operator++() { p = p->next; return *this; }
		const_iterator &operator--() { p = p->prev; return *this; }
		const_iterator operator++(int) { auto old = *this; ++*this; return old; }
		const_iterator operator--(int) { auto old = *this; --*this; return old; }
		bool operator==(const const_iterator &) const = default;
	};
	using const_reverse_iterator = std::reverse_iterator<const_iterator>;
	using Replacement = std::array<std::optional<std::pair<T, Mapped>>, 3>;
	Tree() = default;
	Tree(const Tree &other) { assign_sorted(other.begin(), other.end()); }
	Tree &operator=(Tree other) { swap(other); return *this; }
	~Tree() { clear(); }
	bool empty() const { return !count_; }
	std::size_t size() const { return count_; }
	Size covered_size() const { return root ? root->sum : Size(0); }
	const_iterator begin() const { return const_iterator(anchor.next); }
	const_iterator end() const { return const_iterator(&anchor); }
	const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
	const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }
	void clear() {
		for (Link *p = anchor.next; p != &anchor;) {
			auto *q = p->next;
			delete node(p);
			p = q;
		}
		root = nullptr;
		count_ = 0;
		fix_anchor();
	}
	void swap(Tree &other) noexcept {
		using std::swap;
		swap(root, other.root);
		swap(count_, other.count_);
		swap(anchor, other.anchor);
		fix_anchor();
		other.fix_anchor();
	}
	template<class It>
	void assign_sorted(It first, It last) {
		Tree next;
		for (; first != last; ++first) next.link_before(&next.anchor, new Node(first->first, first->second));
		auto *p = next.anchor.next;
		next.root = build_sorted(p, next.count_);
		swap(next);
	}
	template<bool Upper>
	const_iterator bound(const T &key) const {
		Link *result = &anchor;
		for (auto *p = root; p;) {
			if (Upper ? key < p->entry.first : !(p->entry.first < key)) { result = p; p = p->left; }
			else p = p->right;
		}
		return const_iterator(result);
	}
	const_iterator lower_bound(const T &key) const { return bound<false>(key); }
	const_iterator upper_bound(const T &key) const { return bound<true>(key); }
	const_iterator emplace_hint(const_iterator hint, const T &key, Mapped mapped) {
		auto p = std::make_unique<Node>(key, std::move(mapped));
		return emplace_node(hint, std::move(p));
	}
private:
	const_iterator emplace_node(const_iterator hint, std::unique_ptr<Node> p) {
		root = insert(root, p.get());
		link_before(hint.p, p.get());
		return const_iterator(p.release());
	}
	std::pair<Node *, Node *> outside(const_iterator first, const_iterator last) {
		Node *l = nullptr, *r = nullptr, *middle = root;
		if (first != begin()) std::tie(l, middle) = split(middle, first->first);
		if (last != end()) r = split(middle, last->first).second;
		return {l, r};
	}
	void unlink(const_iterator first, const_iterator last) {
		last.p->prev = first.p->prev;
		first.p->prev->next = last.p;
		while (first != last) { delete node((first++).p); --count_; }
	}
public:
	void resize_right(const_iterator it, const T &right) {
		auto *p = node(it.p);
		endpoint(p) = right;
		refresh(root, p);
	}
	const_iterator cut(const_iterator it, const T &l, const T &r) {
		auto p = std::make_unique<Node>(r, it->second);
		resize_right(it, l);
		return emplace_node(std::next(it), std::move(p));
	}
	const_iterator replace(const_iterator first, const_iterator last, const T &key, Mapped mapped) {
		auto p = std::make_unique<Node>(key, std::move(mapped));
		return replace_node_range(first, last, std::move(p));
	}
	void replace(const_iterator first, const_iterator last, Replacement &&entries) {
		std::array<std::unique_ptr<Node>, 3> nodes;
		std::size_t n = 0;
		for (auto &entry : entries) if (entry)
			nodes[n++] = std::make_unique<Node>(entry->first, std::move(entry->second));
		if (!n) { erase(first, last); return; }
		if (n == 1) { replace_node_range(first, last, std::move(nodes[0])); return; }
		auto [l, r] = outside(first, last);
		for (std::size_t i = 0; i + 1 < n; ++i) l = join(l, nodes[i].get(), nullptr);
		root = join(l, nodes[n - 1].get(), r);
		if (first != last) unlink(first, last);
		for (std::size_t i = 0; i < n; ++i) link_before(last.p, nodes[i].release());
	}
private:
	const_iterator replace_node_range(const_iterator first, const_iterator last, std::unique_ptr<Node> p) {
		if (first == last) return emplace_node(last, std::move(p));
		if (first.p->next == last.p) root = replace_node(root, node(first.p), p.get());
		else {
			auto [l, r] = outside(first, last);
			root = join(l, p.get(), r);
		}
		unlink(first, last);
		link_before(last.p, p.get());
		return const_iterator(p.release());
	}
public:
	void erase(const_iterator first, const_iterator last) {
		if (first == last) return;
		if (first == begin() && last == end()) { clear(); return; }
		if (first.p->next == last.p) root = remove(root, node(first.p));
		else {
			auto [l, r] = outside(first, last);
			root = concat(l, r);
		}
		unlink(first, last);
	}
	void erase(const_iterator it) { erase(it, std::next(it)); }
	Size covered_count(const T &l, const T &r) const {
		if (l == r || !root) return 0;
		const auto &start = root->first->entry.first;
		const auto &end = endpoint(root->last);
		if (r <= start || end <= l) return 0;
		if (l <= start && end <= r) return root->sum;
		if constexpr (TrackContinuity)
			if (root->solid) return length((std::max)(l, start), (std::min)(r, end));
		const Node *p = overlap(l, r);
		if (!p) return 0;
		const auto &a = p->entry.first;
		const auto &b = endpoint(p);
		Size result = length((std::max)(l, a), (std::min)(r, b));
		if (l < a) result += partial<false>(p->left, l);
		if (b < r) result += partial<true>(p->right, r);
		return result;
	}
	bool covers(const T &l, const T &r) const requires TrackContinuity {
		if (l == r) return true;
		if (!root || l < root->first->entry.first || endpoint(root->last) < r) return false;
		if (root->solid) return true;
		const Node *p = overlap(l, r);
		return p && (p->entry.first <= l || reaches<true>(p->left, &p->entry.first, l)) &&
			(r <= endpoint(p) || reaches<false>(p->right, &endpoint(p), r));
	}
};
}

#endif
