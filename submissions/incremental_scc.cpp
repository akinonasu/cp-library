#line 1 "test/incremental_scc.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/incremental_scc"
#line 1 "graph/incremental_scc.hpp"



#line 1 "components/scc_core.hpp"



#include <algorithm>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 6 "components/scc_core.hpp"
#include <cstddef>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace scc_detail {
template<bool RejectPairs>
inline std::pair<int, std::vector<int>> functional_ids(int n, std::span<const std::pair<int, int>> edges,
	std::vector<int> &answer, std::vector<int> &next, std::vector<int> &degree) {
	std::fill(next.begin(), next.end(), -1);
	for (auto [from, to] : edges) next[from] = to;
	std::vector<int> work;
	work.reserve(n);
	for (int v = 0; v < n; ++v) if (!degree[v]) work.push_back(v);
	for (std::size_t head = 0; head < work.size(); ++head) {
		int v = work[head], to = next[v];
		answer[v] = static_cast<int>(head);
		if (to != -1 && --degree[to] == 0) work.push_back(to);
	}
	int count = static_cast<int>(work.size());
	for (int v = 0; v < n; ++v) if (degree[v]) {
		int u = v;
		do {
			answer[u] = count;
			if constexpr (RejectPairs) if (answer[u ^ 1] == count) return {-1, {}};
			degree[u] = 0;
			u = next[u];
		} while (u != v);
		++count;
	}
	return {count, std::move(answer)};
}
template<bool RejectPairs = false>
inline std::pair<int, std::vector<int>> ids(int n, std::span<const std::pair<int, int>> edges) {
	assert((!RejectPairs || n % 2 == 0) && n >= 0 && edges.size() <= std::size_t(std::numeric_limits<int>::max()));
	std::vector<int> answer(n, -1);
	unsigned monotone = 3;
	for (auto [from, to] : edges) {
		assert(0 <= from && from < n && 0 <= to && to < n);
		monotone &= (from <= to ? 1U : 0U) | (from >= to ? 2U : 0U);
		if (!monotone) break;
	}
	if (monotone) {
		for (int v = 0; v < n; ++v) answer[v] = monotone & 1 ? v : n - 1 - v;
		return {n, std::move(answer)};
	}
	std::vector<int> offset(std::size_t(n) + 1), degree(n);
	for (auto [from, to] : edges) {
		assert(0 <= from && from < n && 0 <= to && to < n);
		++offset[from + 1];
		++degree[to];
	}
	bool functional = true;
	for (int v = 0; v < n; ++v) {
		functional &= offset[v + 1] <= 1;
		offset[v + 1] += offset[v];
	}
	if (functional) return functional_ids<RejectPairs>(n, edges, answer, offset, degree);
	std::vector<int> adjacency(edges.size()), work(offset.begin(), offset.end() - 1);
	for (auto [from, to] : edges) adjacency[work[from]++] = to;
	int tail = 0;
	for (int v = 0; v < n; ++v) { work[tail] = v; tail += degree[v] == 0; }
	for (int head = 0; head < tail; ++head) {
		int v = work[head];
		answer[v] = static_cast<int>(head);
		for (int j = offset[v]; j < offset[v + 1]; ++j) {
			int to = adjacency[j];
			work[tail] = to;
			tail += --degree[to] == 0;
		}
	}
	work.resize(tail);
	int peeled = tail;
	if (peeled == n) return {n, std::move(answer)};
	for (int v : work) answer[v] = -answer[v] - 1;
	for (int &x : degree) x = x ? -1 : n;
	work.clear();
	struct Frame { int vertex, next, low; };
	std::vector<Frame> stack;
	stack.reserve(n - peeled);
	int clock = 0, count = 0;
	auto enter = [&](int v) {
		degree[v] = clock++;
		work.push_back(v);
		stack.push_back({v, offset[v], degree[v]});
	};
	for (int root = 0; root < n; ++root) if (degree[root] == -1) {
		enter(root);
		while (!stack.empty()) {
			auto &frame = stack.back();
			int v = frame.vertex;
			int next = frame.next, low = frame.low, end = offset[v + 1];
			for (; next < end; ++next) {
				int to = adjacency[next];
				if (degree[to] == -1) break;
				low = std::min(low, degree[to]);
			}
			frame.low = low;
			if (next < end) {
				frame.next = next + 1;
				enter(adjacency[next]);
			} else {
				stack.pop_back();
				if (low == degree[v]) {
					int u;
					do {
						u = work.back();
						work.pop_back();
						degree[u] = n;
						answer[u] = count;
						if constexpr (RejectPairs) if (answer[u ^ 1] == count) return {-1, {}};
					} while (u != v);
					++count;
				}
				if (!stack.empty()) stack.back().low = std::min(stack.back().low, low);
			}
		}
	}
	for (int &x : answer) x = x < 0 ? -x - 1 : peeled + count - 1 - x;
	return {peeled + count, std::move(answer)};
}
}


#line 1 "data_structure/dsu.hpp"



#line 1 "components/union_find_groups.hpp"



#line 5 "components/union_find_groups.hpp"

namespace union_find_detail {
inline std::vector<std::vector<int>> groups(const std::vector<int> &parent, int components, bool root_order) {
	int n = static_cast<int>(parent.size());
	std::vector<int> index(n, -1);
	std::vector<std::vector<int>> result;
	result.reserve(components);
	auto add = [&](int root) {
		index[root] = static_cast<int>(result.size());
		result.emplace_back().reserve(-parent[root]);
	};
	if (root_order)
		for (int v = 0; v < n; ++v) if (parent[v] < 0) add(v);
	auto locate = [&](auto &self, int v) -> int {
		if (index[v] < 0) {
			if (parent[v] < 0) add(v);
			else index[v] = self(self, parent[v]);
		}
		return index[v];
	};
	for (int v = 0; v < n; ++v) result[locate(locate, v)].push_back(v);
	return result;
}
}


#line 8 "data_structure/dsu.hpp"

class dsu {
	std::vector<int> parent_;
	int count_ = 0;

  public:
	dsu() = default;
	explicit dsu(int n) : count_(n) {
		assert(n >= 0);
		parent_.assign(n, -1);
	}
	[[nodiscard]] int leader(int v) {
		assert(0 <= v && v < static_cast<int>(parent_.size()));
		while (parent_[v] >= 0) {
			int p = parent_[v];
			if (parent_[p] < 0) return p;
			v = parent_[v] = parent_[p];
		}
		return v;
	}
	int merge(int a, int b) {
		a = leader(a), b = leader(b);
		if (a == b) return a;
		if (parent_[a] > parent_[b]) std::swap(a, b);
		parent_[a] += parent_[b];
		parent_[b] = a;
		--count_;
		return a;
	}
	[[nodiscard]] bool same(int a, int b) { return leader(a) == leader(b); }
	[[nodiscard]] int size(int v) { return -parent_[leader(v)]; }
	[[nodiscard]] std::vector<std::vector<int>> groups() {
		return union_find_detail::groups(parent_, count_, true);
	}
};


#line 9 "graph/incremental_scc.hpp"
#include <cstdint>
#line 11 "graph/incremental_scc.hpp"
#include <memory>
#line 15 "graph/incremental_scc.hpp"

namespace incremental_scc_detail {
struct Solver {
	struct Edge { int from, to, time; };
	struct Vertex {
		union { int begin, index; };
		union { int end, component; };
		int number;
	};
	struct Frame { int vertex, next, low; };
	std::vector<int> answer, renumber;
	std::vector<Vertex> vertices;
	std::vector<int> adjacency, path;
	std::vector<Frame> stack;

	int components(int n, std::span<const Edge> edges, int &size) {
		std::fill_n(vertices.begin(), n, Vertex{{0}, {0}, -1});
		for (auto e : edges) ++vertices[e.from].begin;
		int total = 0;
		for (int i = 0; i < n; ++i) vertices[i].end = vertices[i].begin = total += vertices[i].begin;
		for (auto e : edges) adjacency[--vertices[e.from].begin] = e.to;
		int tick = 0, count = 0;
		auto enter = [&](int u) {
			vertices[u].number = tick;
			path.push_back(u);
			stack.push_back({u, vertices[u].begin, tick++});
		};
		for (int root = 0; root < n; ++root) {
			if (vertices[root].number != -1) continue;
			if (vertices[root].begin == vertices[root].end) {
				vertices[root].number = n;
				vertices[root].index = 0;
				vertices[root].component = count++;
				continue;
			}
			enter(root);
			while (!stack.empty()) {
				auto &f = stack.back();
				int i = f.next, low = f.low;
				int end = vertices[f.vertex].end;
				for (; i < end; ++i) {
					int order = vertices[adjacency[i]].number;
					if (order < 0) break;
					low = std::min(low, order);
				}
				if (i < end) {
					f.next = i + 1;
					f.low = low;
					enter(adjacency[i]);
					continue;
				}
				int u = f.vertex;
				stack.pop_back();
				if (low == vertices[u].number) {
					const bool many = path.back() != u;
					int v;
					do {
						v = path.back();
						path.pop_back();
						vertices[v].number = n;
						vertices[v].index = size;
						size += many;
						vertices[v].component = count;
					} while (v != u);
					++count;
				}
				if (!stack.empty()) stack.back().low = std::min(stack.back().low, low);
			}
		}
		return count;
	}

	int compress(std::span<Edge> edges) {
		for (auto e : edges) renumber[e.from] = renumber[e.to] = -1;
		int count = 0;
		for (auto &e : edges) {
			if (renumber[e.from] < 0) renumber[e.from] = count++;
			if (renumber[e.to] < 0) renumber[e.to] = count++;
			e.from = renumber[e.from];
			e.to = renumber[e.to];
		}
		return count;
	}

	void small(int n, std::span<Edge> edges, int lo) {
		std::uint64_t reach[64];
		for (int i = 0; i < n; ++i) reach[i] = std::uint64_t(1) << i;
		for (auto e : edges) {
			const auto bit = std::uint64_t(1) << e.from;
			for (int i = 0; i < n; ++i) if (reach[i] & bit) reach[i] |= reach[e.to];
			if (!(reach[e.to] & bit)) continue;
			for (auto a : edges) {
				if (a.time > e.time) break;
				if ((reach[a.to] >> a.from) & 1) answer[a.time] = std::min(answer[a.time], std::max(lo, e.time));
			}
		}
	}

	void cycles(std::span<const Edge> edges) {
		for (int i = 0; i < int(edges.size()); ++i) renumber[edges[i].from] = i;
		for (int i = int(edges.size()) - 1; i >= 0; --i) {
			int v = edges[i].from;
			while (renumber[v] != -1) {
				auto e = edges[renumber[v]];
				renumber[v] = -1;
				answer[e.time] = edges[i].time;
				v = e.to;
			}
		}
	}

	void solve(int n, std::span<Edge> edges, Edge *scratch, int lo) {
		while (!edges.empty()) {
			const int hi = edges.back().time;
			lo = std::max(lo, edges.front().time);
			if (hi <= lo) {
				for (auto e : edges) answer[e.time] = lo;
				return;
			}
			if (std::size_t(n) > 2 * edges.size()) n = compress(edges);
			if (edges.size() <= 32) return small(n, edges, lo);
			const int mid = lo + (hi - lo) / 2;
			auto end = std::upper_bound(edges.begin(), edges.end(), mid, [](int t, const Edge &e) { return t < e.time; });
			auto prefix = edges.first(end - edges.begin());
			int size = 0;
			int count = prefix.size() < 2 ? n : components(n, prefix, size);
			if (count == n) {
				lo = mid + 1;
				continue;
			}
			int left = 0, right = 0;
			for (auto e : prefix) {
				const auto &a = vertices[e.from], &b = vertices[e.to];
				edges[left] = {a.index, b.index, e.time};
				scratch[right] = {a.component, b.component, e.time};
				left += a.component == b.component;
				right += a.component != b.component;
			}
			for (auto e : edges.subspan(prefix.size())) {
				int a = vertices[e.from].component, b = vertices[e.to].component;
				if (a != b) scratch[right++] = {a, b, e.time};
				else answer[e.time] = e.time;
			}
			if (left == size) cycles(edges.first(left));
			else solve(size, edges.first(left), scratch + right, lo);
			Edge *spare = edges.data();
			edges = std::span<Edge>(scratch, right);
			scratch = spare;
			n = count;
			lo = mid + 1;
		}
	}

	std::vector<int> run(int n, std::span<const std::pair<int, int>> edges) {
		assert(n >= 0 && edges.size() <= std::size_t(std::numeric_limits<int>::max()));
		const int m = int(edges.size());
		if (!m) return {};
		const auto [count, id] = scc_detail::ids(n, edges);
		if (count == 1 && m == n) return std::vector<int>(m, m - 1);
		answer.assign(m, m);
		std::vector<Edge> active;
		if (count < n) active.reserve(std::min<std::size_t>(m, 2 * std::size_t(n - count)));
		for (int i = 0; i < m; ++i) {
			auto [a, b] = edges[i];
			if (a == b) answer[i] = i;
			else if (id[a] == id[b]) active.push_back({a, b, i});
		}
		if (active.empty()) return std::move(answer);
		renumber.resize(n);
		const int size = compress(active);
		if (active.size() == std::size_t(size)) {
			cycles(active);
			return std::move(answer);
		}
		vertices.resize(size);
		adjacency.resize(active.size());
		path.reserve(size);
		stack.reserve(size);
		auto scratch = std::make_unique_for_overwrite<Edge[]>(active.size());
		solve(size, active, scratch.get(), 0);
		return std::move(answer);
	}
};
}

[[nodiscard]] inline std::vector<int> incremental_scc(int n, std::span<const std::pair<int, int>> edges) {
	return incremental_scc_detail::Solver{}.run(n, edges);
}

template<class Emit>
void incremental_scc_merges(int n, std::span<const std::pair<int, int>> edges, Emit emit) {
	auto next = incremental_scc(n, edges);
	const int m = int(edges.size());
	std::vector<int> head(m, -1);
	for (int i = 0; i < m; ++i) if (next[i] < m && edges[i].first != edges[i].second) {
		int time = next[i];
		next[i] = head[time];
		head[time] = i;
	}
	dsu sets(n);
	for (int t = 0; t < m; ++t) for (int i = head[t]; i >= 0; i = next[i]) {
		int x = sets.leader(edges[i].first), y = sets.leader(edges[i].second);
		if (x == y) continue;
		if (sets.merge(x, y) == y) std::swap(x, y);
		emit(t, x, y);
	}
}

class IncrementalSCC {
	struct Vertex {
		int leader, start, size, out, in;
	};
	struct Edge {
		int from, to, out, in;
	};
	std::vector<Vertex> vertices_;
	std::vector<Edge> edges_;
	std::vector<int> order_, work_;
	std::vector<unsigned char> mark_;
	int count_, additions_ = 0;

	template<bool Reverse>
	int search(int source, int limit) {
		int tail = 1, total = 0;
		work_[0] = source;
		mark_[source] = Reverse ? 2 : 1;
		for (int head = 0; head < tail; ++head) {
			const auto &v = vertices_[work_[head]];
			total += v.size;
			for (int j = v.start; j < v.start + v.size; ++j) {
				const auto &u = vertices_[order_[j]];
				for (int i = Reverse ? u.in : u.out; i >= 0;) {
					const auto &e = edges_[i];
					int w = vertices_[Reverse ? e.from : e.to].leader;
					i = Reverse ? e.in : e.out;
					if (mark_[w] != (Reverse ? 1 : 0) || vertices_[w].start > limit) continue;
					mark_[w] = Reverse ? 2 : 1;
					work_[tail++] = w;
				}
			}
		}
		return total;
	}

	bool reorder(int a, int b) {
		const int l = vertices_[b].start, r = vertices_[a].start + vertices_[a].size;
		const int forward = search<false>(b, vertices_[a].start);
		const int merged = mark_[a] ? search<true>(a, vertices_[a].start) : 0;
		int cursor[] = {l, r - forward + merged, r - forward};
		for (int i = l; i < r;) {
			int c = vertices_[order_[i]].leader;
			int flag = mark_[c], length = vertices_[c].size;
			mark_[c] = 0;
			int &dest = cursor[flag];
			std::copy_n(order_.data() + i, length, work_.data() + dest);
			if (flag == 2) {
				count_ -= c != a;
				for (int j = i; j < i + length; ++j) vertices_[order_[j]].leader = a;
			} else vertices_[c].start = dest;
			dest += length;
			i += length;
		}
		std::copy(work_.begin() + l, work_.begin() + r, order_.begin() + l);
		if (!merged) return false;
		vertices_[a].start = r - forward;
		vertices_[a].size = merged;
		return true;
	}

  public:
	explicit IncrementalSCC(int n = 0) : count_(n) {
		assert(n >= 0);
		vertices_.reserve(n);
		order_.resize(n);
		work_.resize(n);
		mark_.resize(n);
		for (int i = 0; i < n; ++i) {
			vertices_.push_back({i, i, 1, -1, -1});
			order_[i] = i;
		}
	}
	int size() const { return int(vertices_.size()); }
	int edge_count() const { return additions_; }
	int component_count() const { return count_; }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max()));
		edges_.reserve(m);
	}
	int leader(int v) const {
		assert(0 <= v && v < size());
		return vertices_[v].leader;
	}
	bool same(int a, int b) const { return leader(a) == leader(b); }
	int component_size(int v) const { return vertices_[leader(v)].size; }
	bool add_edge(int from, int to) {
		assert(additions_ < std::numeric_limits<int>::max());
		++additions_;
		int a = leader(from), b = leader(to);
		if (a == b) return false;
		if (vertices_[a].start > vertices_[b].start && reorder(a, b)) return true;
		auto &out = vertices_[from].out, &in = vertices_[to].in;
		edges_.push_back({from, to, out, in});
		out = in = int(edges_.size()) - 1;
		return false;
	}
};


#line 1 "components/fast_io_bulk.hpp"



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


#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#include <bit>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#line 14 "components/fast_io.hpp"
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


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 4 "test/incremental_scc.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<unsigned> weight(n), answers(m);
	read_unsigned(input, weight);
	std::vector<std::pair<int, int>> edges;
	edges.reserve(m);
	read_unsigned_records<2>(input, m, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	constexpr unsigned mod = 998244353;
	unsigned total = 0;
	int at = 0;
	incremental_scc_merges(n, edges, [&](int t, int u, int v) {
		while (at < t) answers[at++] = total;
		total = (total + std::uint64_t(weight[u]) * weight[v]) % mod;
		weight[u] += weight[v];
		if (weight[u] >= mod) weight[u] -= mod;
	});
	while (at < m) answers[at++] = total;
	write_unsigned_records<1>(output, m, [&](std::size_t i) { return std::array{answers[i]}; });
}
