#line 1 "test/palindromes_in_deque.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/palindromes_in_deque"
#line 1 "components/fast_io.hpp"



#include <algorithm>
#include <array>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 8 "components/fast_io.hpp"
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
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
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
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
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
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
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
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


#line 1 "string/double_ended_eertree.hpp"



#line 8 "string/double_ended_eertree.hpp"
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


#line 4 "test/palindromes_in_deque.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int q = 0;
	input.read(q);
	DoubleEndedEertree tree;
	tree.reserve(q);
	while (q--) {
		int type = input.token()[0] - '0';
		if (type == 0) tree.push_front(input.token()[0]);
		else if (type == 1) tree.push_back(input.token()[0]);
		else if (type == 2) tree.pop_front();
		else tree.pop_back();
		output.write(unsigned(tree.distinct_count()));
		output.write(' ');
		output.write(unsigned(tree.longest_prefix()));
		output.write(' ');
		output.println(unsigned(tree.longest_suffix()));
	}
}
