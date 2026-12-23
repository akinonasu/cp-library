#ifndef SMALL_VECTOR_HPP
#define SMALL_VECTOR_HPP

#include <algorithm>
#include "assert.hpp"
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

template <class T, std::size_t N = 2>
class SmallVector {
	static_assert(N && std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>);
	static constexpr std::size_t flag = std::size_t(1) << (std::numeric_limits<std::size_t>::digits - 1);
	static constexpr std::size_t limit = (flag - 1) / sizeof(T);
	static_assert(N <= limit);
	struct Heap { T *data; std::size_t capacity; };
	union Storage {
		alignas(T) std::byte local[sizeof(T) * N];
		Heap heap;
		Storage() noexcept : local{} {}
	} storage;
	std::size_t length = 0;
	bool large() const { return length & flag; }
	void set_size(std::size_t n) { length = (length & flag) | n; }

	void release() noexcept {
		if (large()) std::allocator<T>().deallocate(storage.heap.data, storage.heap.capacity);
	}
	void take(SmallVector &b) noexcept {
		if (b.large()) {
			std::construct_at(&storage.heap, b.storage.heap);
			std::construct_at(&b.storage);
		} else {
			if (large()) std::construct_at(&storage);
			std::memcpy(storage.local, b.storage.local, b.size() * sizeof(T));
		}
		length = b.length;
		b.length = 0;
	}

public:
	SmallVector() = default;
	explicit SmallVector(std::size_t n) : SmallVector() { resize(n); }
	SmallVector(std::initializer_list<T> values) { assign(values.begin(), values.end()); }
	template <std::input_iterator It>
	SmallVector(It first, It last) : SmallVector() { assign(first, last); }
	SmallVector(const SmallVector &b) { assign(b.begin(), b.end()); }
	SmallVector(SmallVector &&b) noexcept { take(b); }
	SmallVector &operator=(const SmallVector &b) {
		if (this != &b) assign(b.begin(), b.end());
		return *this;
	}
	SmallVector &operator=(SmallVector &&b) noexcept {
		if (this == &b) return *this;
		release();
		take(b);
		return *this;
	}
	~SmallVector() { release(); }
	std::size_t size() const { return length & ~flag; }
	std::size_t capacity() const { return large() ? storage.heap.capacity : N; }
	bool empty() const { return size() == 0; }
	T *data() { return large() ? storage.heap.data : std::launder(reinterpret_cast<T *>(storage.local)); }
	const T *data() const { return large() ? storage.heap.data : std::launder(reinterpret_cast<const T *>(storage.local)); }
	T *begin() { return data(); }
	const T *begin() const { return data(); }
	T *end() { return data() + size(); }
	const T *end() const { return data() + size(); }
	T &operator[](std::size_t i) { return data()[i]; }
	const T &operator[](std::size_t i) const { return data()[i]; }
	T &back() { return data()[size() - 1]; }
	const T &back() const { return data()[size() - 1]; }
	void reserve(std::size_t n) {
		if (n <= capacity()) return;
		if (n > limit) throw std::bad_array_new_length();
		std::size_t capacity = std::max(n, std::min(limit, this->capacity() * 2));
		T *memory = std::allocator<T>().allocate(capacity);
		std::memcpy(static_cast<void *>(memory), data(), size() * sizeof(T));
		release();
		std::construct_at(&storage.heap, memory, capacity);
		length |= flag;
	}
	void resize(std::size_t n) {
		std::size_t old = size();
		reserve(n);
		if (n > old) std::uninitialized_fill_n(data() + old, n - old, T{});
		set_size(n);
	}
	void resize_for_overwrite(std::size_t n) { reserve(n); set_size(n); }
	void clear() { set_size(0); }
	void push_back(T value) {
		std::size_t n = size();
		if (n == capacity()) reserve(n + 1);
		std::memcpy(static_cast<void *>(data() + n), std::addressof(value), sizeof(T));
		set_size(n + 1);
	}
	void pop_back() { assert(!empty()); set_size(size() - 1); }
	void assign(std::size_t n, T value) {
		reserve(n);
		std::uninitialized_fill_n(data(), n, value);
		set_size(n);
	}
	template <std::input_iterator It>
	void assign(It first, It last) {
		if constexpr (std::forward_iterator<It>) {
			std::size_t n = std::distance(first, last);
			reserve(n);
			std::uninitialized_copy(first, last, data());
			set_size(n);
		} else {
			clear();
			for (; first != last; ++first) push_back(*first);
		}
	}
	T *insert(const T *position, std::size_t count, T value) {
		std::size_t offset = position - data(), old = size();
		if (count > limit - old) throw std::bad_array_new_length();
		reserve(old + count);
		T *p = data();
		std::memmove(static_cast<void *>(p + offset + count), p + offset, (old - offset) * sizeof(T));
		std::uninitialized_fill_n(p + offset, count, value);
		set_size(old + count);
		return p + offset;
	}
	template <std::forward_iterator It>
	T *insert(const T *position, It first, It last) {
		std::size_t offset = position - data(), old = size(), count = std::distance(first, last);
		if (count > limit - old) throw std::bad_array_new_length();
		reserve(old + count);
		T *p = data();
		std::memmove(static_cast<void *>(p + offset + count), p + offset, (old - offset) * sizeof(T));
		std::uninitialized_copy(first, last, p + offset);
		set_size(old + count);
		return p + offset;
	}
	T *erase(const T *first, const T *last) {
		std::size_t offset = first - data(), count = last - first;
		std::memmove(static_cast<void *>(data() + offset), last, (end() - last) * sizeof(T));
		set_size(size() - count);
		return data() + offset;
	}
	friend bool operator==(const SmallVector &a, const SmallVector &b) {
		return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin());
	}
};

#endif
