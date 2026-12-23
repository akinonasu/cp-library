#line 1 "test/bipartite_edge_coloring.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/bipartite_edge_coloring"
#line 1 "graph/bipartite_edge_coloring.hpp"



#include <algorithm>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 7 "graph/bipartite_edge_coloring.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

class BipartiteEdgeColoring {
	using Edge = std::pair<int, int>;
	int l_, r_;
	std::vector<Edge> edges_;

	void paths(std::vector<int>& dl, std::vector<int>& dr, std::vector<int>& color) const {
		std::fill(dl.begin(), dl.end(), 0);
		std::fill(dr.begin(), dr.end(), 0);
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = edges_[i];
			dl[u] ^= i + 1, dr[v] ^= i + 1;
		}
		std::fill(color.begin(), color.end(), -1);
		for (int i = 0; i < edge_count(); ++i) if (color[i] < 0) {
			color[i] = 0;
			for (bool left : {true, false}) {
				int e = i;
				for (;;) {
					auto [u, v] = edges_[e];
					int f = ((left ? dl[u] : dr[v]) ^ (e + 1)) - 1;
					if (f == -1 || color[f] >= 0) break;
					color[f] = color[e] ^ 1;
					e = f, left = !left;
				}
			}
		}
	}

	bool cubic(std::vector<int>& color) const {
		const int n = l_;
		std::vector<int> at(n), ids(edge_count()), match(n, -1);
		std::vector<Edge> next(edge_count());
		for (int id = 0; id < edge_count(); ++id) {
			auto [u, v] = edges_[id];
			const int slot = 3 * u + at[u]++;
			ids[slot] = id;
			next[slot] = {v, at[u] == 3 ? slot - 2 : slot + 1};
		}
		std::uint64_t budget = 6 * std::uint64_t(edges_.size());
		for (int p = 0; p < edge_count(); p += 3) {
			if (next[p + 1].first == next[p + 2].first) {
				std::swap(next[p].first, next[p + 2].first);
				std::swap(ids[p], ids[p + 2]);
			}
			int e = p;
			if (next[p].first != next[p + 1].first && next[p].first != next[p + 2].first)
				e += int((unsigned(p) * 2654435761u) >> 31);
			int f = next[e].second;
			if (match[next[e].first] >= 0) e = match[next[f].first] < 0 ? f : next[f].second;
			while (e >= 0) {
				if (!budget--) return false;
				if (match[next[e].first] >= 0 && match[next[next[e].second].first] < 0) e = next[e].second;
				auto [v, successor] = next[e];
				e = std::exchange(match[v], successor);
			}
		}
		for (int i = 0, p = 0; i < n; ++i, p += 3) {
			int e = match[next[p].first] == p + 1 ? p : match[next[p + 1].first] == p + 2 ? p + 1 : p + 2;
			color[ids[e]] = 0;
			std::swap(ids[e], ids[p + 2]);
			std::swap(next[e].first, next[p + 2].first);
			ids[2 * i] = ids[p], ids[2 * i + 1] = ids[p + 1];
			next[i] = {next[p].first, next[p + 1].first};
		}
		std::fill(match.begin(), match.end(), 0);
		for (int i = 0; i < n; ++i) {
			match[next[i].first] ^= 2 * i;
			match[next[i].second] ^= 2 * i + 1;
		}
		for (int i = 0; i < n; ++i) if (at[i]) {
			int e = 2 * i;
			do {
				at[e / 2] = 0;
				color[ids[e]] = 1;
				color[ids[e ^ 1]] = 2;
				e ^= match[e & 1 ? next[e / 2].second : next[e / 2].first] ^ 1;
			} while (e != 2 * i);
		}
		return true;
	}

	bool first_fit(int d, std::vector<int>& color) const {
		const auto mask = d < 64 ? (std::uint64_t(1) << d) - 1 : ~std::uint64_t(0);
		const auto n = std::size_t(l_) + r_;
		std::vector<std::uint64_t> free(n, mask);
		std::vector<int> high(d > 64 ? n : 0, 64);
		for (int id = 0; id < edge_count(); ++id) {
			auto [u, v] = edges_[id];
			const auto w = std::size_t(l_) + v;
			if (auto bits = free[u] & free[w]) {
				const auto low = bits & -bits;
				free[u] ^= low, free[w] ^= low;
				color[id] = std::countr_zero(bits);
			} else {
				if (d <= 64) return false;
				int c = std::max(high[u], high[w]);
				if (c >= d) return false;
				high[u] = high[w] = c + 1;
				color[id] = c;
			}
		}
		return true;
	}

	struct Regular {
		int n;
		std::vector<Edge> edges, next;
		std::vector<int> left, right, tmp;

		static int group(std::vector<int>& degree, int d, std::vector<int>& sum) {
			sum.push_back(0);
			for (int& x : degree) {
				if (sum.back() > d - x) sum.push_back(0);
				sum.back() += x;
				x = int(sum.size()) - 1;
			}
			return int(sum.size());
		}

		Regular(const std::vector<Edge>& input, int d, std::vector<int> dl, std::vector<int> dr) {
			n = std::max(group(dl, d, left), group(dr, d, right));
			const std::size_t m = std::size_t(n) * d;
			if (m + n > std::size_t(std::numeric_limits<int>::max())) throw std::length_error("BipartiteEdgeColoring");
			left.resize(n), right.resize(n);
			edges.reserve(m);
			for (auto [u, v] : input) edges.emplace_back(dl[u], dr[v]);
			for (int u = 0, v = 0; edges.size() < m;) {
				while (left[u] == d) ++u;
				while (right[v] == d) ++v;
				int count = d - std::max(left[u], right[v]);
				left[u] += count, right[v] += count;
				edges.insert(edges.end(), count, Edge{u, v});
			}
		}

		bool greedy(int d, std::vector<int>& color) {
			const int blocks = (d - 1) / 64 + 1;
			const int offset = n * blocks;
			std::vector<std::uint64_t> free(2 * offset, ~std::uint64_t(0));
			if (d % 64) {
				const auto mask = (std::uint64_t(1) << (d % 64)) - 1;
				for (int i = blocks - 1; i < 2 * offset; i += blocks) free[i] = mask;
			}
			std::vector<int> at(2 * n), incident(2 * edges.size(), -1);
			std::uint64_t budget = 4 * std::uint64_t(edges.size());
			for (int id = 0; id < int(color.size()); ++id) {
				auto [u, v] = edges[id];
				v += n;
				const int a = u * blocks, b = v * blocks;
				while (!free[a + at[u]]) {
					if (!budget--) return false;
					++at[u];
				}
				while (!free[b + at[v]]) {
					if (!budget--) return false;
					++at[v];
				}
				int j = std::max(at[u], at[v]);
				while (j < blocks && !(free[a + j] & free[b + j])) {
					if (!budget--) return false;
					++j;
				}
				int c;
				if (j < blocks) {
					c = 64 * j + std::countr_zero(free[a + j] & free[b + j]);
					free[a + j] ^= std::uint64_t(1) << (c % 64);
					incident[std::size_t(u) * d + c] = id;
				} else {
					c = 64 * at[v] + std::countr_zero(free[b + at[v]]);
					int y = 64 * at[u] + std::countr_zero(free[a + at[u]]);
					int x = c, prev = id;
					for (;;) {
						if (!budget--) return false;
						auto row = incident.data() + std::size_t(u) * d;
						int next_id = row[x];
						row[x] = prev, row[y] = next_id;
						if (prev == id || next_id == -1) free[u * blocks + y / 64] ^= std::uint64_t(1) << (y % 64);
						if (next_id == -1) {
							free[u * blocks + x / 64] ^= std::uint64_t(1) << (x % 64);
							at[u] = std::min(at[u], y / 64);
							break;
						}
						color[next_id] = y;
						u = u < n ? n + edges[next_id].second : edges[next_id].first;
						prev = next_id;
						std::swap(x, y);
					}
				}
				free[b + c / 64] ^= std::uint64_t(1) << (c % 64);
				incident[std::size_t(v) * d + c] = id;
				color[id] = c;
			}
			return true;
		}

		void init() {
			const std::size_t m = edges.size();
			std::fill(left.begin(), left.end(), -1);
			std::fill(right.begin(), right.end(), -1);
			next.resize(m + n);
			tmp.resize(m);
		}

		template<bool odd>
		int split(std::span<int> ids) {
			for (int e : ids) {
				auto [u, v] = edges[e];
				int& a = left[u];
				int& b = right[v];
				if (a == -1) a = e;
				else next[e].first = a, next[a].first = e, a = -1;
				if (b == -1) b = e;
				else next[e].second = b, next[b].second = e, b = -1;
			}
			const int m = int(edges.size());
			if constexpr (odd) {
				for (int i = 0; i < n; ++i) if (left[i] >= 0) {
					int a = left[i], b = right[i];
					assert(b >= 0);
					next[m + i] = {a, b};
					next[a].first = next[b].second = m + i;
					left[i] = right[i] = -1;
				}
			}
			int lo = 0, hi = int(ids.size());
			for (int start : ids) if (next[start].first != -1) {
				int e = start;
				do {
					int f = next[e].first;
					if (!odd || e < m) tmp[lo++] = e;
					if (!odd || f < m) tmp[--hi] = f;
					next[e].first = next[f].first = -1;
					e = next[f].second;
				} while (e != start);
			}
			assert(lo == hi);
			if (odd && lo < int(ids.size()) - lo) {
				std::reverse_copy(tmp.begin(), tmp.begin() + ids.size(), ids.begin());
				return int(ids.size()) - lo;
			}
			std::copy_n(tmp.begin(), ids.size(), ids.begin());
			return lo;
		}

		bool try_matching(std::span<int> ids, int d) {
			std::fill(left.begin(), left.end(), 0);
			for (int id : ids) {
				int u = edges[id].first;
				tmp[u * d + left[u]++] = id;
			}
			std::fill(left.begin(), left.end(), -1);
			for (int p = 0; p < int(ids.size()); p += d) {
				if (d == 3 && edges[tmp[p + 1]] == edges[tmp[p + 2]]) std::swap(tmp[p], tmp[p + 2]);
				for (int j = 0; j < d; ++j)
					next[p + j] = {edges[tmp[p + j]].second, j + 1 < d ? p + j + 1 : p};
			}
			std::uint64_t budget = (d == 3 ? 6 : 2) * std::uint64_t(ids.size());
			for (int p = 0; p < int(ids.size()); p += d) {
				int e = p;
				while (right[next[e].first] >= 0 && e + 1 < p + d) ++e;
				while (budget) {
					--budget;
					auto [v, successor] = next[e];
					e = std::exchange(right[v], successor);
					if (e == -1) break;
				}
				if (!budget) break;
			}
			if (budget) {
				int lo = 0, hi = n;
				for (int i = 0; i < int(ids.size()); ++i)
					ids[right[next[i].first] == next[i].second ? lo++ : hi++] = tmp[i];
			}
			std::fill(right.begin(), right.end(), -1);
			return budget != 0;
		}

		void redistribute(std::span<const int> ids, std::vector<unsigned>& weight, unsigned cap) {
			for (int id : ids) {
				auto [u, v] = edges[id];
				next[id] = {std::exchange(left[u], id), std::exchange(right[v], id)};
				tmp[id] = u + n + v;
			}
			std::vector<int> parent(2 * n, -1);
			for (int start = 0; start < 2 * n; ++start) {
				int v = start;
				for (;;) {
					auto advance = [&](int& e) {
						while (e >= 0 && (!weight[e] || weight[e] >= cap))
							e = v < n ? next[e].first : next[e].second;
						return e;
					};
					int e = advance(v < n ? left[v] : right[v - n]);
					if (e >= 0 && e == parent[v]) e = advance(v < n ? next[e].first : next[e].second);
					if (e < 0) {
						if (v == start) break;
						int i = std::exchange(parent[v], -1);
						weight[i] += cap;
						v = tmp[i] - v;
						continue;
					}
					int w = tmp[e] - v;
					if (parent[w] < 0 && w != start) {
						parent[w] = e;
						v = w;
						continue;
					}
					int diff = int(weight[e]), x = v;
					unsigned up = cap - weight[e], down = weight[e];
					for (;;) {
						int i = parent[x];
						diff -= int(weight[i]);
						up = std::min(up, weight[i]);
						down = std::min(down, cap - weight[i]);
						x = tmp[i] - x;
						if (x == w) break;
						i = parent[x];
						diff += int(weight[i]);
						up = std::min(up, cap - weight[i]);
						down = std::min(down, weight[i]);
						x = tmp[i] - x;
					}
					int delta = diff >= 0 ? int(up) : -int(down);
					weight[e] += delta;
					do {
						int i = std::exchange(parent[v], -1);
						delta = -delta;
						weight[i] += delta;
						v = tmp[i] - v;
					} while (v != w);
				}
			}
			for (int e : ids) if (weight[e] > cap) weight[e] -= cap;
		}

		void round_weights(std::span<int> ids, unsigned d, std::vector<unsigned>& weight) {
			std::vector<int> active(ids.begin(), ids.end());
			for (unsigned w = 2; w <= d && !active.empty(); w *= 2) {
				redistribute(active, weight, w);
				std::erase_if(active, [&](int e) { return weight[e] != w; });
			}
			const unsigned unit = 1u << (std::bit_width(d) / 2);
			active.clear();
			for (int e : ids) if (weight[e] && weight[e] < unit) active.push_back(e);
			redistribute(active, weight, unit);
			active.clear();
			for (int e : ids) if (weight[e] >= unit) active.push_back(e);
			redistribute(active, weight, d);
			active.clear();
			unsigned power = std::bit_ceil(unsigned(ids.size()));
			for (int e : ids) if (weight[e]) {
				weight[e] *= power / d;
				active.push_back(e);
			}
			std::vector<int> odd;
			odd.reserve(active.size());
			for (; power > 1; power >>= 1) {
				odd.clear();
				for (int e : active) {
					if (weight[e] & 1) odd.push_back(e);
					weight[e] >>= 1;
				}
				const int count = split<true>(odd);
				for (int i = 0; i < count; ++i) ++weight[odd[i]];
			}
		}

		void take_matching(std::span<int> ids, int d) {
			if (try_matching(ids, d)) return;
			std::vector<unsigned> weight(edges.size());
			for (int id : ids) weight[id] = 1;
			if (std::uint64_t(d) * d <= 16u * std::bit_width(ids.size())) redistribute(ids, weight, d);
			else round_weights(ids, d, weight);
			[[maybe_unused]] auto end = std::partition(ids.begin(), ids.end(), [&](int e) { return weight[e] != 0; });
			assert(end == ids.begin() + n);
		}

		void divide(std::span<int> ids, int d) {
			if (d == 1) return;
			if (d & 1) {
				take_matching(ids, d);
				ids = ids.subspan(n);
				--d;
			}
			split<false>(ids);
			divide(ids.first(ids.size() / 2), d / 2);
			const int last = int(std::bit_floor(unsigned(d)));
			const int used = last == d ? d / 2 : d - last;
			divide(ids.subspan(std::size_t(used) * n), d - used);
		}

		void solve(int d, std::vector<int>& color) {
			if (d != 3 && greedy(d, color)) return;
			init();
			std::vector<int> ids(edges.size());
			std::iota(ids.begin(), ids.end(), 0);
			divide(ids, d);
			for (int c = 0, pos = 0; c < d; ++c)
				for (int i = 0; i < n; ++i) {
					int id = ids[pos++];
					if (id < int(color.size())) color[id] = c;
				}
		}
	};

public:
	explicit BipartiteEdgeColoring(int l, int r) : l_(l), r_(r) { assert(l >= 0 && r >= 0); }
	int left_size() const { return l_; }
	int right_size() const { return r_; }
	int edge_count() const { return int(edges_.size()); }
	void reserve(std::size_t m) { assert(m <= std::size_t(std::numeric_limits<int>::max())); edges_.reserve(m); }
	int add_edge(int u, int v) {
		assert(0 <= u && u < l_ && 0 <= v && v < r_ && edge_count() < std::numeric_limits<int>::max());
		int id = edge_count();
		edges_.emplace_back(u, v);
		return id;
	}
	std::pair<int, int> get_edge(int id) const { assert(0 <= id && id < edge_count()); return edges_[id]; }

	[[nodiscard]] std::pair<int, std::vector<int>> solve() const {
		if (edges_.empty()) return {};
		std::vector<int> dl(l_), dr(r_), color(edges_.size());
		int d = 0;
		for (auto [u, v] : edges_) d = std::max({d, ++dl[u], ++dr[v]});
		if (d == edge_count()) std::iota(color.begin(), color.end(), 0);
		else if (d == 2) paths(dl, dr, color);
		else if (d > 2) {
			if (edges_.size() <= std::numeric_limits<int>::max() / 4) {
				if (d == 3 && l_ == r_ && 3LL * l_ == edge_count() && cubic(color)) return {d, std::move(color)};
				if (d > 3 && std::size_t(l_) + r_ <= 4 * edges_.size() && first_fit(d, color)) return {d, std::move(color)};
			}
			Regular(edges_, d, std::move(dl), std::move(dr)).solve(d, color);
		}
		return {d, std::move(color)};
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
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#line 15 "components/fast_io.hpp"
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


#line 4 "test/bipartite_edge_coloring.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int l = 0, r = 0, m = 0;
	input.read(l), input.read(r), input.read(m);
	BipartiteEdgeColoring graph(l, r);
	graph.reserve(m);
	read_unsigned_records<2>(input, m, [&](int u, int v) { graph.add_edge(u, v); });
	auto [k, color] = graph.solve();
	output.println(k);
	write_unsigned_records<1>(output, color.size(), [&](std::size_t i) { return std::array<int, 1>{color[i]}; });
}
