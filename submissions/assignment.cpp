#line 1 "test/hungarian.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/assignment"
#line 1 "graph/hungarian.hpp"



#line 1 "components/dense_assignment.hpp"



#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

namespace dense_assignment_detail {
template<class Wide, class T>
#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3")]]
#endif
int monge_order(int n, int m, const std::vector<const T *> &a) {
	auto sum = [](T x, T y) {
		if constexpr (sizeof(T) <= 8) return Wide(x) + Wide(y);
		else if constexpr (!std::numeric_limits<T>::is_bounded) return T(x + y);
		else if constexpr (!std::is_same_v<T, __int128_t> && !std::is_same_v<T, __uint128_t>) {
			if (y > 0 && x > std::numeric_limits<T>::max() - y)
				return std::pair{1, T(x - (std::numeric_limits<T>::max() - y))};
			if (y < 0 && x < std::numeric_limits<T>::lowest() - y)
				return std::pair{-1, T(x - (std::numeric_limits<T>::lowest() - y))};
			return std::pair{0, T(x + y)};
		} else {
			constexpr __uint128_t bias = std::numeric_limits<T>::is_signed ? __uint128_t(1) << 127 : 0;
			__uint128_t u = __uint128_t(x) ^ bias, v = __uint128_t(y) ^ bias;
			return std::pair{u + v < u, u + v};
		}
	};
	int order = 3;
	for (int i = 1; i < n && order; ++i) {
		const T *prev = a[i - 1], *row = a[i];
		int directions = 3;
		for (int j = 1; j < m; ++j) {
			auto x = sum(prev[j - 1], row[j]);
			auto y = sum(prev[j], row[j - 1]);
			directions &= int(x <= y) | (int(x >= y) << 1);
		}
		order &= directions;
	}
	return order;
}

template<class Wide, class T>
bool permuted_monge(int n, const std::vector<const T *> &a, int *rows, int *cols) {
	auto extreme = [&](int r) {
		int end = 0;
		Wide best = 0;
		for (int i = 0; i < n; ++i) {
			Wide lo = Wide(a[r][0]) - Wide(a[i][0]), hi = lo;
			for (int j = 1; j < n; ++j) {
				Wide x = Wide(a[r][j]) - Wide(a[i][j]);
				lo = std::min(lo, x);
				hi = std::max(hi, x);
			}
			if (hi - lo > best) best = hi - lo, end = i;
		}
		return end;
	};
	int first = extreme(0), last = extreme(first);
	std::iota(cols, cols + n, 0);
	auto col_key = [&](int j) { return Wide(a[first][j]) - Wide(a[last][j]); };
	std::sort(cols, cols + n, [&](int j, int k) { return col_key(j) < col_key(k); });
	std::iota(rows, rows + n, 0);
	auto row_key = [&](int i) { return Wide(a[i][cols[0]]) - Wide(a[i][cols[n - 1]]); };
	std::sort(rows, rows + n, [&](int i, int k) { return row_key(i) < row_key(k); });
	for (int i = 1; i < n; ++i) {
		const T *prev = a[rows[i - 1]], *row = a[rows[i]];
		Wide d = Wide(prev[cols[0]]) - Wide(row[cols[0]]);
		for (int j = 1; j < n; ++j) {
			Wide next = Wide(prev[cols[j]]) - Wide(row[cols[j]]);
			if (next < d) return false;
			d = next;
		}
	}
	return true;
}

template<class Wide, class T>
bool monge_assignment(int n, const std::vector<const T *> &a, bool maximize,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	int order = monge_order<Wide>(n, n, a);
	if (order) {
		bool reverse = maximize ? bool(order & 1) : !(order & 1);
		for (int i = 0; i < n; ++i) {
			int j = reverse ? n - 1 - i : i;
			row_to_col[i] = j;
			col_to_row[j] = i;
		}
		return true;
	}
	return false;
}

template<class T>
bool permuted_assignment(int n, const std::vector<const T *> &a, bool maximize,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	using Wide = std::conditional_t<(sizeof(T) < 8), long long, __int128_t>;
	if constexpr (sizeof(T) <= 8) {
		constexpr int sample = 6;
		int p[sample], q[sample];
		if (n < sample || !permuted_monge<Wide>(sample, a, p, q)) return false;
		std::vector<int> rows(n), cols(n);
		if (!permuted_monge<Wide>(n, a, rows.data(), cols.data())) return false;
		for (int i = 0; i < n; ++i) {
			int r = rows[i], c = cols[maximize ? n - 1 - i : i];
			row_to_col[r] = c;
			col_to_row[c] = r;
		}
		return true;
	}
	return false;
}

template<bool Maximize, class Cost, class T, class Value>
int column_reduction(int n, const std::vector<const T *> &a, const Value &value,
	std::vector<Cost> &price, std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	std::vector<T> minimum(a[0], a[0] + n);
	std::vector<int> owner(n), count(n);
	for (int i = 1; i < n; ++i)
		for (int j = 0; j < n; ++j) {
			T x = a[i][j];
			bool better = Maximize ? x > minimum[j] : x < minimum[j];
			minimum[j] = better ? x : minimum[j];
			owner[j] = better ? i : owner[j];
		}
	for (int j = 0; j < n; ++j) price[j] = Maximize ? -Cost(minimum[j]) : Cost(minimum[j]);
	int matched_count = 0;
	for (int j = n - 1; j >= 0; --j) {
		int i = owner[j];
		if (a[j][j] == minimum[j]) i = j;
		if (!count[i]++) {
			row_to_col[i] = j, col_to_row[j] = i;
			++matched_count;
		}
	}
	if (matched_count == n) return n;
	{
		std::vector<int> free_columns;
		free_columns.reserve(n - matched_count);
		for (int j = 0; j < n; ++j) if (col_to_row[j] == -1) free_columns.push_back(j);
		for (int i = 0; i < n && !free_columns.empty(); ++i) if (row_to_col[i] == -1) {
			for (std::size_t k = 0; k < free_columns.size(); ++k) {
				int j = free_columns[k];
				if (a[i][j] != minimum[j]) continue;
				row_to_col[i] = j, col_to_row[j] = i;
				free_columns[k] = free_columns.back();
				free_columns.pop_back();
				++matched_count;
				break;
			}
		}
		if (matched_count == n) return n;
	}
	if (permuted_assignment(n, a, Maximize, row_to_col, col_to_row)) return n;
	for (int i = 0; i < n; ++i) if (count[i] == 1) {
		int matched = row_to_col[i], first = matched == 0;
		Cost delta = value(i, first) - price[first];
		for (int j = first + 1; j < n; ++j)
			if (j != matched) delta = std::min(delta, Cost(value(i, j) - price[j]));
		price[matched] -= delta;
	}
	return matched_count;
}

template<bool Maximize, class Cost, class T, class Value>
bool reduce_square(int n, const std::vector<const T *> &a, const Value &value,
	std::vector<Cost> &price, std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	int matched = column_reduction<Maximize>(n, a, value, price, row_to_col, col_to_row);
	for (int pass = 0; pass < 2 && matched < n; ++pass)
		for (int i = 0; i < n; ++i) if (row_to_col[i] == -1) {
			int first = 0;
			Cost best = value(i, 0) - price[0], second = value(i, 1) - price[1];
			if (second < best) std::swap(best, second), first = 1;
			for (int j = 2; j < n; ++j) {
				Cost x = value(i, j) - price[j];
				if (x >= second) continue;
				second = x;
				if (x < best) second = best, best = x, first = j;
			}
			if (best < second) price[first] -= second - best;
			else if (col_to_row[first] != -1)
				for (int j = 0; j < n; ++j)
					if (col_to_row[j] == -1 && value(i, j) - price[j] == best) { first = j; break; }
			int old = col_to_row[first];
			if (old != -1) row_to_col[old] = -1;
			else ++matched;
			row_to_col[i] = first;
			col_to_row[first] = i;
		}
	return matched == n;
}

template<bool Maximize, class Cost, class T>
#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3"), gnu::always_inline]]
#endif
inline Cost relax(int m, int i, const T *row, const Cost *price, Cost offset,
	Cost *__restrict dist, int *__restrict pred, int free_col) {
	Cost level = dist[free_col];
	for (int j = 0; j < m; ++j) {
		Cost c = Maximize ? -Cost(row[j]) : Cost(row[j]);
		bool settled = pred[j] < 0;
		Cost x = settled ? dist[j] : Cost(c - price[j] - offset);
		pred[j] = x < dist[j] ? i : pred[j];
		dist[j] = std::min(dist[j], x);
		if (!settled) level = std::min(level, dist[j]);
	}
	return level;
}

template<bool Maximize, class Cost, class T>
#if defined(__GNUC__) && !defined(__clang__)
[[gnu::optimize("O3")]]
#endif
void augment(int n, int m, const std::vector<const T *> &a, std::vector<Cost> &price,
	std::vector<int> &row_to_col, std::vector<int> &col_to_row) {
	auto value = [&](int i, int j) -> Cost { return Maximize ? -Cost(a[i][j]) : Cost(a[i][j]); };
	std::vector<Cost> dist(m);
	std::vector<int> pred(m), columns(n), free_columns;
	for (int j = 0; j < m; ++j) if (col_to_row[j] == -1) free_columns.push_back(j);
	for (int root = 0; root < n; ++root) if (row_to_col[root] == -1) {
		Cost level = dist[0] = value(root, 0) - price[0];
		pred[0] = root;
		for (int j = 1; j < m; ++j) {
			dist[j] = value(root, j) - price[j], pred[j] = root;
			level = std::min(level, dist[j]);
		}
		int count = 0, target = -1;
		while (true) {
			for (int &j : free_columns) if (dist[j] == level) {
				target = j;
				j = free_columns.back();
				free_columns.pop_back();
				break;
			}
			if (target != -1) break;
			int at = 0;
			while (dist[at] != level || pred[at] < 0) ++at;
			columns[count++] = at;
			pred[at] = ~pred[at];
			int i = col_to_row[at];
			Cost offset = value(i, at) - price[at] - level;
			level = relax<Maximize>(m, i, a[i], price.data(), offset, dist.data(), pred.data(), free_columns.back());
		}
		for (int k = 0; k < count; ++k) {
			int j = columns[k];
			price[j] += dist[j] - level;
		}
		while (target != -1) {
			int i = pred[target] < 0 ? ~pred[target] : pred[target];
			int next = row_to_col[i];
			row_to_col[i] = target;
			col_to_row[target] = i;
			target = next;
		}
	}
}
}


#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 8 "graph/hungarian.hpp"
#include <iterator>
#line 13 "graph/hungarian.hpp"

template <class Cost = long long>
struct Hungarian {
	static_assert(std::numeric_limits<Cost>::is_integer && std::numeric_limits<Cost>::is_signed);
	Cost cost = 0;
	std::vector<int> row_to_col, col_to_row;
	template <class Matrix>
	explicit Hungarian(const Matrix &a, bool maximize = false) {
		int n = int(a.size()), m = n ? int(a[0].size()) : 0;
		using T = std::remove_cvref_t<decltype(a[0][0])>;
		std::vector<const T *> rows(n);
		for (int i = 0; i < n; ++i) {
			assert(int(a[i].size()) == m);
			rows[i] = std::data(a[i]);
		}
		if (maximize) solve<true>(n, m, rows);
		else solve<false>(n, m, rows);
	}
	template <class T>
	Hungarian(int n, int m, const T *a, int stride = -1, bool maximize = false) {
		assert(0 <= n && n <= m);
		if (stride == -1) stride = m;
		assert(stride >= m);
		std::vector<const T *> rows(n);
		for (int i = 0; i < n; ++i) rows[i] = a + std::size_t(i) * stride;
		if (maximize) solve<true>(n, m, rows);
		else solve<false>(n, m, rows);
	}
private:
	template <bool maximize, class Wide, class T>
	void ordered_assignment(int n, int m, const std::vector<const T *> &a, bool reverse) {
		std::vector<Wide> prefix(m - n + 1), suffix(m - n + 1);
		auto row = [&](int i) { return reverse ? n - 1 - i : i; };
		auto value = [&](int i, int skip) {
			Wide x = Wide(a[row(i)][i + skip]);
			return maximize ? -x : x;
		};
		auto solve = [&](auto &self, int first, int last, int lo, int hi) -> void {
			if (first == last) return;
			if (lo == hi) {
				for (int i = first; i < last; ++i) row_to_col[row(i)] = i + lo;
				return;
			}
			int mid = first + (last - first) / 2;
			std::fill(prefix.begin() + lo, prefix.begin() + hi + 1, 0);
			std::fill(suffix.begin() + lo, suffix.begin() + hi + 1, 0);
			for (int i = first; i < mid; ++i) {
				prefix[lo] += value(i, lo);
				for (int j = lo + 1; j <= hi; ++j)
					prefix[j] = std::min(prefix[j - 1], prefix[j] + value(i, j));
			}
			for (int i = last - 1; i > mid; --i) {
				suffix[hi] += value(i, hi);
				for (int j = hi - 1; j >= lo; --j)
					suffix[j] = std::min(suffix[j + 1], suffix[j] + value(i, j));
			}
			int chosen = lo;
			auto total = [&](int j) { return prefix[j] + value(mid, j) + suffix[j]; };
			Wide best = total(lo);
			for (int j = lo + 1; j <= hi; ++j) {
				Wide cost = total(j);
				if (cost < best) best = cost, chosen = j;
			}
			row_to_col[row(mid)] = mid + chosen;
			self(self, first, mid, lo, chosen);
			self(self, mid + 1, last, chosen, hi);
		};
		solve(solve, 0, n, 0, m - n);
		std::fill(col_to_row.begin(), col_to_row.end(), -1);
		for (int i = 0; i < n; ++i) col_to_row[row_to_col[i]] = i;
	}
	template <bool maximize, class T>
	void solve(int n, int m, const std::vector<const T *> &a) {
		assert(n <= m);
		row_to_col.assign(n, -1);
		col_to_row.assign(m, -1);
		if (!n) return;
		auto value = [&](int i, int j) -> Cost {
			if constexpr (maximize) return -Cost(a[i][j]);
			else return Cost(a[i][j]);
		};
		auto finish = [&] {
			for (int i = 0; i < n; ++i) cost += Cost(a[i][row_to_col[i]]);
		};
		using Wide = std::conditional_t<(sizeof(T) < 8), long long, __int128_t>;
		if (n == m) {
			if (dense_assignment_detail::monge_assignment<Wide>(n, a, maximize, row_to_col, col_to_row)) {
				finish();
				return;
			}
		}
		std::vector<Cost> price(m);
		if (n == m) {
			if (dense_assignment_detail::reduce_square<maximize>(n, a, value, price, row_to_col, col_to_row)) return finish();
		} else {
			for (int i = 0; i < n; ++i) {
				int best_col = 0;
				Cost best = value(i, 0);
				for (int j = 1; j < m; ++j) {
					Cost x = value(i, j);
					if (x < best || (x == best && col_to_row[best_col] != -1 && col_to_row[j] == -1)) best = x, best_col = j;
				}
				if (col_to_row[best_col] == -1) row_to_col[i] = best_col, col_to_row[best_col] = i;
			}
			if (std::find(row_to_col.begin(), row_to_col.end(), -1) == row_to_col.end()) return finish();
			if constexpr (sizeof(T) <= 8) {
				int order = dense_assignment_detail::monge_order<Wide>(n, m, a);
				if (order) {
					ordered_assignment<maximize, Wide>(n, m, a, maximize ? bool(order & 1) : !(order & 1));
					return finish();
				}
			}
		}
		dense_assignment_detail::augment<maximize>(n, m, a, price, row_to_col, col_to_row);
		finish();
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
#line 10 "components/fast_io.hpp"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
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


#line 8 "components/fast_io_bulk.hpp"
#include <span>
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


#line 6 "test/hungarian.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int n;
	in.read(n);
	std::vector<std::int32_t> a;
	const auto count = std::size_t(n) * n;
	a.reserve(count);
	read_signed_blocks(in, count, [&](const std::int32_t *values, std::size_t size) {
		a.insert(a.end(), values, values + size);
	});
	Hungarian res(n, n, a.data());
	out.write(res.cost);
	out.write('\n');
	for (int i = 0; i < n; ++i) {
		if (i) out.write(' ');
		out.write(res.row_to_col[i]);
	}
	out.write('\n');
}
