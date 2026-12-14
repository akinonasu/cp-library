#line 1 "test/offline_point_set_range_frequency.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/point_set_range_frequency"
#line 1 "data_structure/offline_range_frequency.hpp"



#line 1 "data_structure/flat_hash_map.hpp"



#include <algorithm>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace flat_hash_map_detail {
template<class K, class V, class Hash, class Equal>
inline constexpr bool packed = std::is_integral_v<K> && !std::is_same_v<K, bool> && sizeof(K) <= 8 &&
	std::is_same_v<Hash, std::hash<K>> && std::is_same_v<Equal, std::equal_to<K>> &&
	std::is_trivially_copyable_v<V> && std::is_nothrow_default_constructible_v<V> &&
	std::is_nothrow_copy_constructible_v<V> && std::is_nothrow_copy_assignable_v<V>;

template<class K, class V, class Hash, class Equal, bool = packed<K, V, Hash, Equal>>
class Table {
	std::unordered_map<K, V, Hash, Equal> values;
public:
	using iterator = typename std::unordered_map<K, V, Hash, Equal>::iterator;
	using const_iterator = typename std::unordered_map<K, V, Hash, Equal>::const_iterator;
	Table() = default;
	Table(const Table &) = default;
	Table(Table &&other) : Table() { swap(other); }
	Table &operator=(Table other) { swap(other); return *this; }
	void swap(Table &other) noexcept(noexcept(values.swap(other.values))) { values.swap(other.values); }
	std::size_t size() const { return values.size(); }
	bool empty() const { return values.empty(); }
	iterator find(const K &key) { return values.find(key); }
	const_iterator find(const K &key) const { return values.find(key); }
	iterator begin() { return values.begin(); }
	const_iterator begin() const { return values.begin(); }
	iterator end() { return values.end(); }
	const_iterator end() const { return values.end(); }
	V *find_value(const K &key) { auto it = values.find(key); return it == values.end() ? nullptr : &it->second; }
	const V *find_value(const K &key) const { auto it = values.find(key); return it == values.end() ? nullptr : &it->second; }
	V &operator[](const K &key) { return values[key]; }
	void set(const K &key, const V &value) { values.insert_or_assign(key, value); }
	template<class Key, class... Args>
	std::pair<iterator, bool> try_emplace(Key &&key, Args &&...args) {
		return values.try_emplace(std::forward<Key>(key), std::forward<Args>(args)...);
	}
	template<class... Args>
	std::pair<iterator, bool> emplace(Args &&...args) { return values.emplace(std::forward<Args>(args)...); }
	template<class Key, class Value>
	std::pair<iterator, bool> insert_or_assign(Key &&key, Value &&value) {
		return values.insert_or_assign(std::forward<Key>(key), std::forward<Value>(value));
	}
	bool erase(const K &key) { return values.erase(key); }
	iterator erase(const_iterator position) { return values.erase(position); }
	void prefetch(const K &) const noexcept {}
	void reserve(std::size_t n) { values.reserve(n); }
	void clear() { values.clear(); }
};

template<class K, class V, class Hash, class Equal>
class Table<K, V, Hash, Equal, true> {
	enum : unsigned char { vacant = 0, occupied = 1, tombstone = 2 };
	struct Entry { K key{}; V value{}; };
	struct ValueSlot { V value{}; };
	static constexpr bool combined = sizeof(Entry) == sizeof(K) + sizeof(V) && sizeof(V) <= 16;
	using Storage = std::conditional_t<combined, std::vector<Entry>, std::pair<std::vector<K>, std::vector<ValueSlot>>>;
	Storage storage;
	using Slot = std::conditional_t<combined, Entry, ValueSlot>;
	Slot *stored_slot(std::size_t p) {
		if constexpr (combined) return std::addressof(storage[p]);
		else return std::addressof(storage.second[p]);
	}
	const Slot *stored_slot(std::size_t p) const {
		if constexpr (combined) return std::addressof(storage[p]);
		else return std::addressof(storage.second[p]);
	}
	K &stored_key(std::size_t p) {
		if constexpr (combined) return storage[p].key;
		else return storage.first[p];
	}
	const K &stored_key(std::size_t p) const {
		if constexpr (combined) return storage[p].key;
		else return storage.first[p];
	}
	V &stored_value(std::size_t p) {
		if constexpr (combined) return storage[p].value;
		else return storage.second[p].value;
	}
	const V &stored_value(std::size_t p) const {
		if constexpr (combined) return storage[p].value;
		else return storage.second[p].value;
	}
	void resize(std::size_t capacity) {
		if constexpr (combined) storage.resize(capacity);
		else storage.first.resize(capacity), storage.second.resize(capacity);
	}
	std::size_t storage_limit() const {
		if constexpr (combined) return storage.max_size();
		else return std::min(storage.first.max_size(), storage.second.max_size());
	}
	std::vector<unsigned char> states;
	std::size_t count = 0, deleted = 0;
	unsigned shift = 64;
	std::uint64_t salt = std::chrono::steady_clock::now().time_since_epoch().count();
	std::size_t index(K key) const {
		return ((static_cast<std::uint64_t>(key) ^ salt) * UINT64_C(11400714819323198485)) >> shift;
	}
	std::size_t locate(K key) const {
		std::size_t p = index(key), mask = states.size() - 1;
		while (states[p] != vacant && (states[p] != occupied || stored_key(p) != key)) p = (p + 1) & mask;
		return p;
	}
	void rehash(std::size_t capacity) {
		Table next;
		next.salt = salt;
		next.resize(capacity), next.states.resize(capacity);
		next.shift = 64 - std::countr_zero(capacity);
		for (std::size_t i = 0; i < states.size(); ++i) if (states[i] == occupied) {
			std::size_t p = next.locate(stored_key(i));
			next.stored_key(p) = stored_key(i), next.stored_value(p) = stored_value(i), next.states[p] = occupied;
		}
		next.count = count;
		swap(next);
	}
	void prepare() {
		if (states.empty()) rehash(16);
		else if (count + deleted == states.size() / 2) {
			if (deleted > count / 2) rehash(states.size());
			else {
				if (states.size() > states.max_size() / 2 || states.size() > storage_limit() / 2)
					throw std::length_error("FlatHashMap capacity");
				rehash(states.size() * 2);
			}
		}
	}
	std::size_t insert(K key) {
		prepare();
		std::size_t p = index(key), first = states.size(), mask = states.size() - 1;
		while (states[p] != vacant) {
			if (states[p] == occupied && stored_key(p) == key) return p;
			if (states[p] == tombstone && first == states.size()) first = p;
			p = (p + 1) & mask;
		}
		if (first != states.size()) p = first, --deleted;
		stored_key(p) = key, stored_value(p) = V{}, states[p] = occupied;
		++count;
		return p;
	}
public:
	template<bool Const> class Iterator {
		using Owner = std::conditional_t<Const, const Table, Table>;
		using Item = std::conditional_t<Const, const Slot, Slot>;
		Item *item = nullptr;
		Owner *owner = nullptr;
		friend class Table;
		template<bool> friend class Iterator;
		Iterator(Item *item, Owner *owner) : item(item), owner(owner) {}
	public:
		using value_type = std::pair<const K, V>;
		using difference_type = std::ptrdiff_t;
		using reference = std::pair<const K &, std::conditional_t<Const, const V &, V &>>;
		struct pointer {
			reference value;
			const reference *operator->() const { return std::addressof(value); }
		};
		using iterator_category = std::input_iterator_tag;
		using iterator_concept = std::input_iterator_tag;
		Iterator() = default;
		template<bool Other> requires (Const && !Other)
		Iterator(const Iterator<Other> &other) : item(other.item), owner(other.owner) {}
		reference operator*() const {
			if constexpr (combined) return {item->key, item->value};
			else return {owner->storage.first[item - owner->storage.second.data()], item->value};
		}
		pointer operator->() const { return {operator*()}; }
		Iterator &operator++() {
			std::size_t position;
			if constexpr (combined) position = item - owner->storage.data();
			else position = item - owner->storage.second.data();
			do { ++position; } while (position < owner->states.size() && owner->states[position] != occupied);
			item = position < owner->states.size() ? owner->stored_slot(position) : nullptr;
			return *this;
		}
		Iterator operator++(int) { Iterator result(*this); ++*this; return result; }
		template<bool Other> bool operator==(const Iterator<Other> &other) const { return item == other.item; }
	};
	using iterator = Iterator<false>;
	using const_iterator = Iterator<true>;
	Table() = default;
	Table(const Table &) = default;
	Table(Table &&other) noexcept { swap(other); }
	Table &operator=(Table other) noexcept { swap(other); return *this; }
	void swap(Table &other) noexcept {
		storage.swap(other.storage), states.swap(other.states);
		std::swap(count, other.count), std::swap(deleted, other.deleted), std::swap(shift, other.shift), std::swap(salt, other.salt);
	}
	std::size_t size() const { return count; }
	bool empty() const { return !count; }
	iterator find(K key) {
		if (states.empty()) return end();
		std::size_t p = locate(key);
		return states[p] != vacant ? iterator(stored_slot(p), this) : end();
	}
	const_iterator find(K key) const {
		if (states.empty()) return end();
		std::size_t p = locate(key);
		return states[p] != vacant ? const_iterator(stored_slot(p), this) : end();
	}
	iterator begin() {
		if (!count) return end();
		std::size_t p = 0;
		while (states[p] != occupied) ++p;
		return iterator(stored_slot(p), this);
	}
	const_iterator begin() const {
		if (!count) return end();
		std::size_t p = 0;
		while (states[p] != occupied) ++p;
		return const_iterator(stored_slot(p), this);
	}
	iterator end() { return iterator(); }
	const_iterator end() const { return const_iterator(); }
	V *find_value(K key) { if (states.empty()) return nullptr; std::size_t p = locate(key); return states[p] != vacant ? &stored_value(p) : nullptr; }
	const V *find_value(K key) const { if (states.empty()) return nullptr; std::size_t p = locate(key); return states[p] != vacant ? &stored_value(p) : nullptr; }
	V &operator[](K key) { return stored_value(insert(key)); }
	void set(K key, const V &value) { V copy = value; stored_value(insert(key)) = copy; }
	template<class... Args>
	std::pair<iterator, bool> try_emplace(K key, Args &&...args) {
		if (auto it = find(key); it != end()) return {it, false};
		V value(std::forward<Args>(args)...);
		std::size_t p = insert(key);
		stored_value(p) = value;
		return {iterator(stored_slot(p), this), true};
	}
	template<class... Args>
	std::pair<iterator, bool> emplace(Args &&...args) {
		std::pair<K, V> value(std::forward<Args>(args)...);
		return try_emplace(value.first, std::move(value.second));
	}
	template<class Value>
	std::pair<iterator, bool> insert_or_assign(K key, Value &&value) {
		if (auto it = find(key); it != end()) {
			it->second = std::forward<Value>(value);
			return {it, false};
		}
		V copy(std::forward<Value>(value));
		std::size_t p = insert(key);
		stored_value(p) = copy;
		return {iterator(stored_slot(p), this), true};
	}
	bool erase(K key) {
		if (states.empty()) return false;
		std::size_t p = locate(key);
		if (states[p] == vacant) return false;
		states[p] = tombstone, --count, ++deleted;
		return true;
	}
	iterator erase(const_iterator position) {
		assert(position.owner == this && position.item);
		std::size_t p;
		if constexpr (combined) p = position.item - storage.data();
		else p = position.item - storage.second.data();
		assert(states[p] == occupied);
		iterator next(stored_slot(p), this);
		++next;
		states[p] = tombstone, --count, ++deleted;
		return next;
	}
	void prefetch(K key) const noexcept {
#if defined(__GNUC__) || defined(__clang__)
		if (!states.empty()) {
			std::size_t p = index(key);
			__builtin_prefetch(states.data() + p, 0, 3);
			__builtin_prefetch(std::addressof(stored_key(p)), 0, 3);
			if constexpr (!combined) __builtin_prefetch(std::addressof(stored_value(p)), 0, 3);
		}
#else
		(void)key;
#endif
	}
	void reserve(std::size_t n) {
		if (n <= states.size() / 2) return;
		std::size_t limit = std::min(states.max_size(), storage_limit());
		if (n > limit / 2) throw std::length_error("FlatHashMap capacity");
		std::size_t capacity = std::bit_ceil(std::max(std::size_t(16), 2 * n));
		if (capacity > limit) throw std::length_error("FlatHashMap capacity");
		rehash(capacity);
	}
	void clear() { std::fill(states.begin(), states.end(), vacant); count = deleted = 0; }
};
}

template<class Key, class T, class Hash = std::hash<Key>, class KeyEqual = std::equal_to<Key>>
class FlatHashMap {
	flat_hash_map_detail::Table<Key, T, Hash, KeyEqual> table;
public:
	using key_type = Key;
	using mapped_type = T;
	using size_type = std::size_t;
	using value_type = std::pair<const Key, T>;
	using iterator = typename decltype(table)::iterator;
	using const_iterator = typename decltype(table)::const_iterator;
	FlatHashMap() = default;
	explicit FlatHashMap(size_type n) { reserve(n); }
	bool empty() const { return table.empty(); }
	size_type size() const { return table.size(); }
	iterator find(const Key &key) { return table.find(key); }
	const_iterator find(const Key &key) const { return table.find(key); }
	iterator begin() { return table.begin(); }
	const_iterator begin() const { return table.begin(); }
	const_iterator cbegin() const { return table.begin(); }
	iterator end() { return table.end(); }
	const_iterator end() const { return table.end(); }
	const_iterator cend() const { return table.end(); }
	bool contains(const Key &key) const { return table.find_value(key) != nullptr; }
	size_type count(const Key &key) const { return contains(key); }
	std::optional<T> get(const Key &key) const { const T *p = table.find_value(key); return p ? std::optional<T>(*p) : std::nullopt; }
	T &at(const Key &key) { T *p = table.find_value(key); if (!p) throw std::out_of_range("FlatHashMap key"); return *p; }
	const T &at(const Key &key) const { const T *p = table.find_value(key); if (!p) throw std::out_of_range("FlatHashMap key"); return *p; }
	T &operator[](const Key &key) { return table[key]; }
	void set(const Key &key, const T &value) { table.set(key, value); }
	std::pair<iterator, bool> insert(const value_type &value) { return try_emplace(value.first, value.second); }
	std::pair<iterator, bool> insert(value_type &&value) { return try_emplace(value.first, std::move(value.second)); }
	template<class... Args>
	std::pair<iterator, bool> emplace(Args &&...args) { return table.emplace(std::forward<Args>(args)...); }
	template<class... Args>
	std::pair<iterator, bool> try_emplace(const Key &key, Args &&...args) {
		return table.try_emplace(key, std::forward<Args>(args)...);
	}
	template<class... Args>
	std::pair<iterator, bool> try_emplace(Key &&key, Args &&...args) {
		return table.try_emplace(std::move(key), std::forward<Args>(args)...);
	}
	template<class Value>
	std::pair<iterator, bool> insert_or_assign(const Key &key, Value &&value) {
		return table.insert_or_assign(key, std::forward<Value>(value));
	}
	template<class Value>
	std::pair<iterator, bool> insert_or_assign(Key &&key, Value &&value) {
		return table.insert_or_assign(std::move(key), std::forward<Value>(value));
	}
	bool erase(const Key &key) { return table.erase(key); }
	iterator erase(const_iterator position) { return table.erase(position); }
	void prefetch(const Key &key) const noexcept { table.prefetch(key); }
	void reserve(size_type n) { table.reserve(n); }
	void clear() { table.clear(); }
	void swap(FlatHashMap &other) noexcept(noexcept(table.swap(other.table))) { table.swap(other.table); }
	friend void swap(FlatHashMap &a, FlatHashMap &b) noexcept(noexcept(a.swap(b))) { a.swap(b); }
};


#line 1 "components/fenwick_bitset.hpp"



#line 1 "components/fenwick_sum.hpp"



#line 8 "components/fenwick_sum.hpp"

template <class T>
class FenwickSum {
	std::vector<T> data;

  public:
	FenwickSum() = default;
	explicit FenwickSum(int n) { assert(n >= 0); data.resize(n); }
	explicit FenwickSum(const std::vector<T> &a) { build(a); }
	void build(const std::vector<T> &a) {
		assert(a.size() <= static_cast<unsigned>(std::numeric_limits<int>::max()));
		data = a;
		constexpr unsigned step = sizeof(T) <= 8 ? 2 : 1;
		for (unsigned i = step; i <= data.size(); i += step) {
			if constexpr (step == 2) data[i - 1] += data[i - 2];
			unsigned p = i + (i & -i);
			if (p <= data.size()) data[p - 1] += data[i - 1];
		}
	}
	int size() const { return static_cast<int>(data.size()); }
	void add(int p, const T &x) {
		assert(0 <= p && p < size());
		for (unsigned i = unsigned(p) + 1; i <= data.size(); i += i & -i) data[i - 1] += x;
	}
	void add_pair(int p, const T &x, int q, const T &y) {
		assert(0 <= p && p < size() && 0 <= q && q < size());
		unsigned a = unsigned(p) + 1, b = unsigned(q) + 1;
		while (a != b && (a <= data.size() || b <= data.size())) {
			if (a < b) data[a - 1] += x, a += a & -a;
			else data[b - 1] += y, b += b & -b;
		}
		T both = x;
		both += y;
		for (; a <= data.size(); a += a & -a) data[a - 1] += both;
	}
	T prefix(int r) const {
		assert(0 <= r && r <= size());
		T result{};
		for (; r; r &= r - 1) result += data[r - 1];
		return result;
	}
	template <class Accum>
	Accum prod_as(int l, int r) const {
		assert(0 <= l && l <= r && r <= size());
		Accum result{};
		if (l == r) return result;
		unsigned shared = unsigned(l) & (std::numeric_limits<unsigned>::max() << std::bit_width(unsigned(l ^ r)));
		for (; unsigned(l) != shared; l &= l - 1) result -= data[l - 1];
		for (; unsigned(r) != shared; r &= r - 1) result += data[r - 1];
		return result;
	}
	T prod(int l, int r) const { return prod_as<T>(l, r); }
	int lower_bound(T target) const
		requires requires(const T &a, const T &b) { bool(a < b); bool(a <= b); }
	{
		if (target <= T{}) return 0;
		unsigned p = 0;
		for (unsigned step = std::bit_floor(unsigned(data.size())); step; step >>= 1) {
			unsigned next = p + step;
			if (next <= data.size() && data[next - 1] < target) {
				target -= data[next - 1];
				p = next;
			}
		}
		return int(p);
	}
};


#line 9 "components/fenwick_bitset.hpp"

class FenwickBitset {
	std::vector<std::uint64_t> words;
	FenwickSum<int> counts;
	int n = 0;
  public:
	explicit FenwickBitset(int size = 0) : counts(size > 0 ? (std::size_t(size) + 63) / 64 : 0), n(size) {
		assert(size >= 0);
		words.resize((std::size_t(size) + 63) / 64 + 1);
	}
	int size() const { return n; }
	bool contains(int p) const {
		assert(0 <= p && p < n);
		return (words[p >> 6] >> (p & 63)) & 1;
	}
	void set(int p, bool value) {
		assert(0 <= p && p < n);
		std::uint64_t mask = std::uint64_t(1) << (p & 63);
		if (bool(words[p >> 6] & mask) == value) return;
		words[p >> 6] ^= mask;
		counts.add(p >> 6, value ? 1 : -1);
	}
	int count(int l, int r) const {
		assert(0 <= l && l <= r && r <= n);
		return counts.prod(l >> 6, r >> 6)
			+ std::popcount(words[r >> 6] & ((std::uint64_t(1) << (r & 63)) - 1))
			- std::popcount(words[l >> 6] & ((std::uint64_t(1) << (l & 63)) - 1));
	}
};


#line 7 "data_structure/offline_range_frequency.hpp"
#include <array>
#line 12 "data_structure/offline_range_frequency.hpp"

template <class T, class Hash = std::hash<T>, class Equal = std::equal_to<T>>
class OfflineRangeFrequency {
	struct Event { int value, first, last, answer, delta; };
	FlatHashMap<T, int, Hash, Equal> ids;
	std::vector<int> initial, current;
	std::vector<Event> events;
	int answers = 0;
	int identify(const T &value) {
		if (auto it = ids.find(value); it != ids.end()) return it->second;
		assert(ids.size() < std::size_t(std::numeric_limits<int>::max()));
		int id = int(ids.size());
		ids.set(value, id);
		return id;
	}
  public:
	OfflineRangeFrequency() = default;
	explicit OfflineRangeFrequency(const std::vector<T> &values) { build(values); }
	void build(const std::vector<T> &values) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max()));
		ids.clear(); ids.reserve(values.size());
		initial.clear(); initial.reserve(values.size());
		for (const auto &value : values) initial.push_back(identify(value));
		current = initial;
		events.clear(); answers = 0;
	}
	int size() const { return int(initial.size()); }
	void reserve(int operations) { assert(operations >= 0); events.reserve(std::size_t(operations) * 2); }
	void set(int p, const T &value) {
		assert(0 <= p && p < size());
		int id = identify(value);
		if (current[p] == id) return;
		events.push_back({current[p], p, 0, 0, -1});
		events.push_back({id, p, 0, 0, 1});
		current[p] = id;
	}
	int add_query(int l, int r, const T &value) {
		assert(0 <= l && l <= r && r <= size() && answers < std::numeric_limits<int>::max());
		if (auto it = ids.find(value); it != ids.end()) events.push_back({it->second, l, r, answers, 0});
		return answers++;
	}
	std::vector<int> solve() const {
		std::vector<int> result(answers);
		if (!answers || std::none_of(events.begin(), events.end(), [](auto event) { return event.delta == 0; })) return result;
		if (std::none_of(events.begin(), events.end(), [](auto event) { return event.delta != 0; })) {
			std::vector<std::uint32_t> ends(std::size_t(size()) + 2);
			for (auto event : events) { ++ends[std::size_t(event.first) + 1]; ++ends[std::size_t(event.last) + 1]; }
			for (std::size_t i = 1; i < ends.size(); ++i) ends[i] += ends[i - 1];
			auto cursor = ends;
			std::vector<std::array<int, 2>> grouped(events.size() * 2);
			for (auto event : events) {
				grouped[cursor[event.first]++] = {event.value, -event.answer - 1};
				grouped[cursor[event.last]++] = {event.value, event.answer + 1};
			}
			std::vector<int> counts(ids.size());
			for (std::size_t r = 0; r <= initial.size(); ++r) {
				if (r) ++counts[initial[r - 1]];
				for (auto i = ends[r]; i < ends[r + 1]; ++i) {
					auto [value, signed_id] = grouped[i];
					if (signed_id > 0) result[signed_id - 1] += counts[value];
					else result[-signed_id - 1] -= counts[value];
				}
			}
			return result;
		}
		std::size_t m = ids.size();
		std::vector<std::size_t> starts(m + 1), initial_starts(m + 1), final_starts(m + 1);
		std::vector<unsigned char> queried(m);
		for (auto event : events) {
			++starts[event.value + 1];
			if (!event.delta) queried[event.value] = 1;
		}
		for (int value : initial) ++initial_starts[value + 1];
		for (int value : current) ++final_starts[value + 1];
		for (std::size_t i = 1; i <= m; ++i) {
			starts[i] += starts[i - 1];
			initial_starts[i] += initial_starts[i - 1];
			final_starts[i] += final_starts[i - 1];
		}
		std::vector<Event> grouped(events.size());
		std::vector<int> initial_positions(initial.size()), final_positions(initial.size());
		auto cursor = starts, before = initial_starts, after = final_starts;
		for (auto event : events) grouped[cursor[event.value]++] = event;
		for (int i = 0; i < size(); ++i) {
			initial_positions[before[initial[i]]++] = i;
			final_positions[after[current[i]]++] = i;
		}
		FenwickBitset frequencies(size());
		for (std::size_t value = 0; value < m; ++value) {
			if (!queried[value]) continue;
			for (auto i = initial_starts[value]; i < initial_starts[value + 1]; ++i) frequencies.set(initial_positions[i], true);
			for (auto i = starts[value]; i < starts[value + 1]; ++i) {
				auto event = grouped[i];
				if (event.delta) frequencies.set(event.first, event.delta > 0);
				else result[event.answer] = frequencies.count(event.first, event.last);
			}
			for (auto i = final_starts[value]; i < final_starts[value + 1]; ++i) frequencies.set(final_positions[i], false);
		}
		return result;
	}
};


#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#line 15 "components/fast_io.hpp"
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t capacity = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buffer;
	const char *current = "", *end = current;
	std::string scratch;
	void *mapping = nullptr;
	std::size_t mapped_size = 0;
	bool refill() {
		if (!file) return false;
		std::size_t n = std::fread(buffer.get(), 1, capacity, file);
		current = buffer.get();
		end = current + n;
		return n;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto spaces = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (spaces) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(spaces) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && static_cast<unsigned char>(*p) > ' ') ++p;
		return p;
	}

public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat status;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &status) && S_ISREG(status.st_mode) && status.st_size > offset) {
			mapped_size = status.st_size;
			mapping = mmap(nullptr, mapped_size, PROT_READ, MAP_PRIVATE, fd, 0);
			if (mapping != MAP_FAILED) {
				current = static_cast<const char *>(mapping) + offset;
				end = static_cast<const char *>(mapping) + mapped_size;
				return;
			}
			mapping = nullptr;
		}
#endif
		file = input;
		buffer = std::make_unique_for_overwrite<char[]>(capacity);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (mapping) munmap(mapping, mapped_size);
#endif
	}
	std::string_view token() {
		while (true) {
			while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
			if (current != end) break;
			if (!refill()) return {};
		}
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buffer.get(), std::size_t(current - buffer.get()));
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			while (true) {
				while (current != end && static_cast<unsigned char>(*current) <= ' ') ++current;
				if (current != end) break;
				if (!refill()) return false;
			}
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && static_cast<unsigned char>(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (static_cast<unsigned char>(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T parsed{};
			auto result = std::from_chars(current, end, parsed);
			if (result.ec == std::errc{} && (result.ptr != end ? static_cast<unsigned char>(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = parsed;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	std::unique_ptr<char[]> buffer = std::make_unique_for_overwrite<char[]>(1 << 16);
	std::size_t capacity = 1 << 16, length = 0;
	char *reserve(std::size_t n) {
		if (n > capacity - length) {
			if (!flush()) throw std::runtime_error("output failed");
			if (n > capacity) {
				std::size_t next = std::max(n, 2 * capacity);
				buffer = std::make_unique_for_overwrite<char[]>(next);
				capacity = next;
			}
		}
		return buffer.get() + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(buffer.get() + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(buffer.get(), buffer.get() + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t magnitude = __uint128_t(value);
		if (value < 0) write('-'), magnitude = 0 - magnitude;
		write(magnitude);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 4 "test/offline_point_set_range_frequency.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	std::vector<int> a(n);
	for (auto &value : a) input.read(value);
	OfflineRangeFrequency queries(a);
	queries.reserve(q);
	while (q--) {
		int type = 0, l = 0, r = 0, x = 0;
		input.read(type), input.read(l);
		if (!type) {
			input.read(x);
			queries.set(l, x);
		} else {
			input.read(r), input.read(x);
			queries.add_query(l, r, x);
		}
	}
	for (int answer : queries.solve()) output.println(answer);
}
