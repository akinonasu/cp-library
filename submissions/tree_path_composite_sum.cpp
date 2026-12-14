#line 1 "test/rerooting.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/tree_path_composite_sum"
#line 1 "tree/rerooting.hpp"



#line 1 "components/undirected_csr.hpp"



#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace undirected_csr_detail {
template <bool Oriented = false, class Buffer>
int build(int n, std::span<const std::pair<int, int>> edges, std::vector<int>& start, Buffer& adj) {
	using Arc = std::remove_reference_t<decltype(adj[0])>;
	assert(0 <= n && n < std::numeric_limits<int>::max());
	assert(edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
	start.assign(std::size_t(n) + 1, 0);
	for (auto [u, v] : edges) {
		assert(0 <= u && u < n && 0 <= v && v < n);
		++start[u], ++start[v];
	}
	int maximum = 0, end = 0;
	for (int v = 0; v < n; ++v) {
		if constexpr (Oriented) maximum = std::max(maximum, start[v]);
		end += start[v];
		start[v] = end;
	}
	start[n] = end;
	if constexpr (std::is_same_v<Buffer, std::vector<Arc>>) adj.resize(end);
	else adj.reset(new Arc[end]);
	for (int i = static_cast<int>(edges.size()); i-- > 0;) {
		auto [u, v] = edges[i];
		if constexpr (std::is_same_v<Arc, int>) {
			adj[--start[v]] = u;
			adj[--start[u]] = v;
		} else {
			adj[--start[v]] = {u, Oriented ? 2 * i + 1 : i};
			adj[--start[u]] = {v, Oriented ? 2 * i : i};
		}
	}
	return maximum;
}
}

struct UndirectedCSR {
	struct Arc { int to, id; };
	int n;
	std::vector<int> start;
	std::unique_ptr<Arc[]> adj;
	UndirectedCSR(int n, std::span<const std::pair<int, int>> edges) : n(n) {
		undirected_csr_detail::build(n, edges, start, adj);
	}
	std::span<const Arc> operator[](int v) const {
		assert(0 <= v && v < n);
		return {adj.get() + start[v], std::size_t(start[v + 1] - start[v])};
	}
};

struct UndirectedVertexCSR {
	int n;
	std::vector<int> start;
	std::unique_ptr<int[]> adj;
	UndirectedVertexCSR(int n, std::span<const std::pair<int, int>> edges) : n(n) {
		undirected_csr_detail::build(n, edges, start, adj);
	}
	std::span<const int> operator[](int v) const {
		assert(0 <= v && v < n);
		return {adj.get() + start[v], std::size_t(start[v + 1] - start[v])};
	}
};


#line 11 "tree/rerooting.hpp"

template<class T, class E = T>
class Rerooting {
	int n_;
	bool built_ = false;
	std::vector<std::pair<int, int>> edges_;
	std::vector<T> values_;
	std::vector<E> messages_;

  public:
	using Vertex = T;
	using Edge = E;
	explicit Rerooting(int n = 0) : n_(n) {
		assert(0 <= n && n < std::numeric_limits<int>::max());
		edges_.reserve(std::max(0, n - 1));
	}
	int size() const { return n_; }
	bool empty() const { return n_ == 0; }
	int edge_count() const { return static_cast<int>(edges_.size()); }
	int add_edge(int u, int v) {
		assert(0 <= u && u < n_ && 0 <= v && v < n_ && u != v);
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		built_ = false;
		edges_.emplace_back(u, v);
		return edge_count() - 1;
	}
	const std::pair<int, int>& edge(int id) const {
		assert(0 <= id && id < edge_count());
		return edges_[id];
	}
	const T& operator[](int v) const {
		assert(built_ && 0 <= v && v < n_);
		return values_[v];
	}
	const std::vector<T>& values() const {
		assert(built_);
		return values_;
	}
	const E& edge_dp(int id, bool reverse = false) const {
		assert(built_ && 0 <= id && id < edge_count());
		return messages_[2 * id + reverse];
	}
	template<class Merge, class AddVertex, class AddEdge>
	const std::vector<T>& build(E unit, Merge&& merge, AddVertex&& add_vertex, AddEdge&& add_edge, int root = 0) {
		assert(n_ == 0 || (0 <= root && root < n_));
		built_ = false;
		if constexpr (std::is_default_constructible_v<E>) messages_.resize(2 * edges_.size());
		else messages_.assign(2 * edges_.size(), unit);
		if (n_ == 0) {
			values_.clear();
			built_ = true;
			return values_;
		}
		std::vector<int> start;
		std::unique_ptr<UndirectedCSR::Arc[]> adj;
		int maximum = undirected_csr_detail::build<true>(n_, edges_, start, adj);
		auto adjacent = [&](int v) {
			return std::span<const UndirectedCSR::Arc>(adj.get() + start[v], start[v + 1] - start[v]);
		};
		std::vector<int> parent_edge(n_, -2), order;
		order.reserve(n_);
		auto visit = [&](int s) {
			if (parent_edge[s] != -2) return;
			parent_edge[s] = -1;
			order.push_back(s);
			for (std::size_t i = order.size() - 1; i < order.size(); ++i) {
				int v = order[i];
				for (auto [to, id] : adjacent(v)) {
					if (id == parent_edge[v]) continue;
					assert(parent_edge[to] == -2);
					if (parent_edge[to] != -2) continue;
					parent_edge[to] = id ^ 1;
					order.push_back(to);
				}
			}
		};
		visit(root);
		if (order.size() != std::size_t(n_)) for (int v = 0; v < n_; ++v) visit(v);
		for (auto it = order.rbegin(); it != order.rend(); ++it) {
			int v = *it, id = parent_edge[v];
			if (id == -1) continue;
			E value = unit;
			int parent = -1;
			for (auto arc : adjacent(v)) {
				if (arc.id == id) parent = arc.to;
				else value = merge(value, messages_[arc.id ^ 1]);
			}
			messages_[id] = add_edge(add_vertex(value, v), v, parent, id >> 1);
		}
		if constexpr (std::is_default_constructible_v<T>) values_.resize(n_);
		else values_.assign(n_, unit);
		std::vector<E> prefix(maximum, unit);
		for (int v : order) {
			auto arcs = adjacent(v);
			int degree = static_cast<int>(arcs.size());
			if (degree == 0) {
				values_[v] = add_vertex(unit, v);
				continue;
			}
			auto incoming = [&](int i) -> const E& { return messages_[arcs[i].id ^ 1]; };
			if (degree == 1 && parent_edge[v] >= 0) {
				values_[v] = add_vertex(incoming(0), v);
				continue;
			}
			if (degree > 1) prefix[1] = incoming(0);
			for (int i = 1; i + 1 < degree; ++i) prefix[i + 1] = merge(prefix[i], incoming(i));
			values_[v] = add_vertex(degree == 1 ? incoming(0) : merge(prefix[degree - 1], incoming(degree - 1)), v);
			E suffix = unit;
			for (int i = degree - 1; i >= 0; --i) {
				auto [to, id] = arcs[i];
				if (id != parent_edge[v]) {
					E value = i == degree - 1 ? prefix[i] : i == 0 ? suffix : merge(prefix[i], suffix);
					messages_[id] = add_edge(add_vertex(value, v), v, to, id >> 1);
				}
				if (i > 0) suffix = i == degree - 1 ? incoming(i) : merge(incoming(i), suffix);
			}
		}
		built_ = true;
		return values_;
	}
};

template<class E, class V, auto merge, auto e, auto put_edge, auto put_vertex>
class RerootingDP {
	int n_;
	std::vector<std::pair<int, int>> edges_, indices_;
	std::vector<UndirectedCSR::Arc> arcs_;
	int maximum_ = 0;
	std::vector<int> start_, order_, parent_arc_, component_, in_, out_, child_start_, children_;
	std::vector<E> messages_;
	std::vector<V> values_, branches_;
	bool built_ = false, rerooted_ = false;

	E lift(const V& value, int id) const {
		int idx = id & 1 ? indices_[id >> 1].first : indices_[id >> 1].second;
		return put_edge(value, idx);
	}

	void build_order(int root) {
		parent_arc_.assign(n_, -2);
		component_.resize(n_);
		in_.resize(n_), out_.assign(n_, 1);
		order_.clear();
		order_.reserve(n_);
		std::vector<int> stack;
		stack.reserve(n_);
		auto visit = [&](int s) {
			if (parent_arc_[s] != -2) return;
			parent_arc_[s] = -1;
			stack.push_back(s);
			while (!stack.empty()) {
				int v = stack.back();
				stack.pop_back();
				in_[v] = static_cast<int>(order_.size());
				component_[v] = s;
				order_.push_back(v);
				for (int i = start_[v + 1]; i-- > start_[v];) {
					auto arc = arcs_[i];
					if (arc.id == parent_arc_[v]) continue;
					assert(parent_arc_[arc.to] == -2);
					if (parent_arc_[arc.to] != -2) continue;
					parent_arc_[arc.to] = arc.id ^ 1;
					stack.push_back(arc.to);
				}
			}
		};
		visit(root);
		for (int v = 0; v < n_; ++v) visit(v);
		for (auto it = order_.rbegin(); it != order_.rend(); ++it) {
			int id = parent_arc_[*it];
			if (id != -1) {
				auto [u, v] = edges_[id >> 1];
				out_[id & 1 ? u : v] += out_[*it];
			}
		}
		child_start_.assign(std::size_t(n_) + 1, 0);
		children_.clear();
		children_.reserve(edge_count());
		for (int v = 0; v < n_; ++v) {
			out_[v] += in_[v];
			for (int i = start_[v]; i < start_[v + 1]; ++i)
				if (arcs_[i].id != parent_arc_[v]) children_.push_back(arcs_[i].to);
			child_start_[v + 1] = static_cast<int>(children_.size());
		}
	}

  public:
	using Edge = E;
	using Vertex = V;

	explicit RerootingDP(int n = 0) : n_(n) {
		assert(0 <= n && n < std::numeric_limits<int>::max());
		edges_.reserve(std::max(0, n - 1));
		indices_.reserve(std::max(0, n - 1));
	}
	int size() const { return n_; }
	bool empty() const { return n_ == 0; }
	int edge_count() const { return static_cast<int>(edges_.size()); }
	int add_edge(int u, int v, int idx, int xdi) {
		assert(0 <= u && u < n_ && 0 <= v && v < n_ && u != v);
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		edges_.emplace_back(u, v);
		indices_.emplace_back(idx, xdi);
		built_ = rerooted_ = false;
		return edge_count() - 1;
	}
	std::vector<V> build(int root = 0) {
		assert(empty() || (0 <= root && root < n_));
		built_ = rerooted_ = false;
		if (empty()) {
			values_.clear();
			built_ = true;
			return {};
		}
		maximum_ = undirected_csr_detail::build<true>(n_, edges_, start_, arcs_);
		build_order(root);
		E unit = e();
		if constexpr (std::is_default_constructible_v<E>) messages_.resize(arcs_.size());
		else messages_.assign(arcs_.size(), unit);
		if constexpr (std::is_default_constructible_v<V>) {
			values_.resize(n_);
			branches_.resize(arcs_.size());
		} else {
			V initial = put_vertex(unit, root);
			values_.assign(n_, initial);
			branches_.assign(arcs_.size(), initial);
		}
		for (auto it = order_.rbegin(); it != order_.rend(); ++it) {
			int v = *it, id = parent_arc_[v];
			int l = child_start_[v], r = child_start_[v + 1];
			E value = l == r ? unit : messages_[parent_arc_[children_[l++]]];
			for (; l < r; ++l) value = merge(value, messages_[parent_arc_[children_[l]]]);
			values_[v] = put_vertex(value, v);
			if (id != -1) {
				branches_[id] = values_[v];
				messages_[id] = lift(values_[v], id);
			}
		}
		built_ = true;
		return values_;
	}
	std::vector<V> reroot() {
		assert(built_);
		if (rerooted_) return values_;
		E unit = e();
		std::vector<E> prefix(maximum_, unit);
		for (int v : order_) {
			int start = start_[v], degree = start_[v + 1] - start;
			if (degree == 0) continue;
			auto incoming = [&](int i) -> const E& { return messages_[arcs_[start + i].id ^ 1]; };
			if (degree > 1) prefix[1] = incoming(0);
			for (int i = 1; i + 1 < degree; ++i) prefix[i + 1] = merge(prefix[i], incoming(i));
			values_[v] = put_vertex(degree == 1 ? incoming(0) : merge(prefix[degree - 1], incoming(degree - 1)), v);
			E suffix = unit;
			for (int i = degree - 1; i >= 0; --i) {
				int id = arcs_[start + i].id;
				if (id != parent_arc_[v]) {
					E value = i == degree - 1 ? prefix[i] : i == 0 ? suffix : merge(prefix[i], suffix);
					branches_[id] = put_vertex(value, v);
					messages_[id] = lift(branches_[id], id);
				}
				if (i > 0) suffix = i == degree - 1 ? incoming(i) : merge(incoming(i), suffix);
			}
		}
		rerooted_ = true;
		return values_;
	}
	const V& subtree(int u, int v) const {
		assert(rerooted_ && 0 <= u && u < n_ && 0 <= v && v < n_);
		assert(component_[u] == component_[v]);
		if (u == v) return values_[v];
		if (!(in_[v] <= in_[u] && in_[u] < out_[v])) return branches_[parent_arc_[v]];
		int l = child_start_[v], r = child_start_[v + 1];
		while (l < r) {
			int m = l + (r - l) / 2;
			if (in_[children_[m]] <= in_[u]) l = m + 1;
			else r = m;
		}
		return branches_[parent_arc_[children_[l - 1]] ^ 1];
	}
};


#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#include <bit>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 10 "components/fast_io.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#line 14 "components/fast_io.hpp"
#include <stdexcept>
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
			if ((x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL) break;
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


#line 1 "math/mint.hpp"


#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 5 "math/mint.hpp"
#include <istream>
#include <ostream>
#line 8 "math/mint.hpp"

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace mint_detail {
template <class I>
constexpr bool mint_integral = std::is_integral_v<I>
#if defined(__SIZEOF_INT128__)
							   || std::is_same_v<I, __int128> || std::is_same_v<I, unsigned __int128>
#endif
	;
struct [[gnu::warn_unused]] Mint {
	using mint = Mint;
	unsigned v = 0;
	[[nodiscard]] static constexpr unsigned mod() { return 998244353; }
	[[nodiscard, gnu::always_inline]] static unsigned reduce(unsigned long long x) {
		return (x + (unsigned long long)(unsigned(x) * 998244351u) * mod()) >> 32;
	}
	[[gnu::always_inline]] Mint() = default;
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	Mint(I x) {
		long long r = x % (long long)mod();
		if (r < 0) r += mod();
		v = reduce((unsigned long long)r * 932051910);
	}
	[[nodiscard, gnu::always_inline]] static Mint raw(unsigned x) {
		return word(reduce((unsigned long long)x * 932051910));
	}
	[[nodiscard, gnu::always_inline]] static Mint word(unsigned x) {
		Mint a;
		a.v = x;
		return a;
	}
	[[nodiscard, gnu::always_inline]] unsigned val() const {
		unsigned r = reduce(v);
		return r < mod() ? r : r - mod();
	}
	friend std::istream &operator>>(std::istream &is, Mint &x) {
		long long value;
		if (is >> value) x = Mint(value);
		return is;
	}
	friend std::ostream &operator<<(std::ostream &os, const Mint &x) {
		return os << x.val();
	}
	[[gnu::always_inline]] Mint &operator+=(Mint b) {
		v += b.v;
		if (v >= 2 * mod()) v -= 2 * mod();
		return *this;
	}
	[[gnu::always_inline]] Mint &operator-=(Mint b) {
		v -= b.v;
		if (v >> 31) v += 2 * mod();
		return *this;
	}
	[[gnu::always_inline]] Mint &operator*=(Mint b) {
		v = reduce((unsigned long long)v * b.v);
		return *this;
	}
	Mint &operator/=(Mint b) { return *this *= b.inv(); }
	Mint &operator++() { return *this += 1; }
	Mint &operator--() { return *this -= 1; }
	Mint operator++(int) {
		Mint a = *this;
		++*this;
		return a;
	}
	Mint operator--(int) {
		Mint a = *this;
		--*this;
		return a;
	}
	[[nodiscard, gnu::always_inline]] Mint operator+() const { return *this; }
	[[nodiscard, gnu::always_inline]] Mint operator-() const { return word(v ? 2 * mod() - v : 0); }
	[[nodiscard, gnu::always_inline]] Mint operator+(Mint b) const { return Mint(*this) += b; }
	[[nodiscard, gnu::always_inline]] Mint operator-(Mint b) const { return Mint(*this) -= b; }
	[[nodiscard, gnu::always_inline]] Mint operator*(Mint b) const { return Mint(*this) *= b; }
	[[nodiscard]] Mint operator/(Mint b) const { return Mint(*this) /= b; }
	[[nodiscard, gnu::always_inline]] bool operator==(Mint b) const { return (v < mod() ? v : v - mod()) == (b.v < mod() ? b.v : b.v - mod()); }
	[[nodiscard, gnu::always_inline]] bool operator!=(Mint b) const { return !(*this == b); }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator+(I a, Mint b) { return Mint(a) + b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator-(I a, Mint b) { return Mint(a) - b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator*(I a, Mint b) { return Mint(a) * b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator/(I a, Mint b) { return Mint(a) / b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator==(I a, Mint b) { return Mint(a) == b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator!=(I a, Mint b) { return Mint(a) != b; }
	[[nodiscard]] Mint pow(long long n) const {
		if (!n) return 1;
		unsigned long long k = n;
		Mint r(1), a = *this;
		if (n < 0) a = inv(), k = -k;
		for (; k > 1; k >>= 1, a *= a)
			if (k & 1) r *= a;
		return r * a;
	}
	[[nodiscard, gnu::noinline]] Mint inv() const {
		assert(*this != Mint(0));
		Mint a2 = *this * *this, a3 = a2 * *this;
		Mint a7 = a3 * a3 * *this;
		Mint a31 = a7;
		for (int i = 0; i < 2; ++i) a31 *= a31;
		a31 *= a3;
		Mint r = a7;
		for (int i = 0; i < 3; ++i) r *= r;
		r *= a3;
		r *= r;
		for (int j = 0; j < 4; ++j) {
			for (int i = 0; i < 5; ++i) r *= r;
			r *= a31;
		}
		for (int i = 0; i < 3; ++i) r *= r;
		return r * a7;
	}
};
} // namespace mint_detail

using mint = mint_detail::Mint;
using fps_mint = mint;

#if CP_GCC_X86
#pragma GCC pop_options
#endif


#line 5 "test/rerooting.test.cpp"

using Data = std::pair<mint, mint>;
std::vector<mint> a, b, c;
Data merge(Data x, Data y) { return {x.first + y.first, x.second + y.second}; }
Data e() { return {0, 0}; }
Data put_edge(Data x, int id) { return {x.first * b[id] + x.second * c[id], x.second}; }
Data put_vertex(Data x, int v) { return {x.first + a[v], x.second + 1}; }

int main() {
	FastInput input;
	FastOutput output;
	int n = 0;
	input.read(n);
	RerootingDP<Data, Data, merge, e, put_edge, put_vertex> tree(n);
	a.resize(n), b.resize(n - 1), c.resize(n - 1);
	for (auto &x : a) { unsigned value = 0; input.read(value); x = value; }
	for (int id = 0; id < n - 1; ++id) {
		int u = 0, v = 0;
		unsigned x = 0, y = 0;
		input.read(u), input.read(v), input.read(x), input.read(y);
		b[id] = x, c[id] = y;
		tree.add_edge(u, v, id, id);
	}
	tree.build();
	for (auto x : tree.reroot()) output.write(x.first.val()), output.write(' ');
	output.write('\n');
}
