#line 1 "test/chromatic_number.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/chromatic_number"
#line 1 "graph/chromatic_number.hpp"



#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace chromatic_number_detail {
template<bool Restore>
struct Solver {
	using Mask = std::uint64_t;
	Mask adjacent[64]{}, forbidden[64], blocked[64];
	int color[64], *result;
	int best, lower;

	static Mask bit(int i) { return Mask(1) << i; }
	static Mask first(int n) { return n == 64 ? ~Mask(0) : bit(n) - 1; }

	int select(Mask vertices, bool saturation) const {
		int v = -1, score = -1;
		for (Mask s = vertices; s; s &= s - 1) {
			int u = std::countr_zero(s);
			int value = std::popcount(adjacent[u] & vertices);
			if (saturation) value += 64 * std::popcount(forbidden[u]);
			if (value > score) score = value, v = u;
		}
		return v;
	}
	void search(Mask remaining, int used, Mask component) {
		if (!remaining) {
			best = used;
			if constexpr (Restore)
				for (Mask s = component; s; s &= s - 1) {
					int v = std::countr_zero(s);
					result[v] = color[v];
				}
			return;
		}
		int v = select(remaining, true);
		remaining ^= bit(v);
		Mask choices = first(std::min(used + 1, best - 1)) & ~forbidden[v];
		for (Mask s = choices; s; s &= s - 1) {
			int c = std::countr_zero(s);
			int next = std::max(used, c + 1);
			if (next >= best) break;
			bool duplicate = false;
			for (Mask prev = choices & (bit(c) - 1); prev; prev &= prev - 1)
				if (!((blocked[c] ^ blocked[std::countr_zero(prev)]) & remaining)) {
					duplicate = true;
					break;
				}
			if (duplicate) continue;
			Mask change = remaining & adjacent[v] & ~blocked[c];
			blocked[c] |= change;
			for (Mask t = change; t; t &= t - 1) forbidden[std::countr_zero(t)] |= bit(c);
			if constexpr (Restore) color[v] = c;
			search(remaining, next, component);
			if (best == lower) return;
			for (Mask t = change; t; t &= t - 1) forbidden[std::countr_zero(t)] ^= bit(c);
			blocked[c] ^= change;
		}
	}
	int solve(Mask vertices, bool connected = false) {
		if (!vertices) return 0;
		if (std::has_single_bit(vertices)) {
			if constexpr (Restore) result[std::countr_zero(vertices)] = 0;
			return 1;
		}
		for (int complement = connected; complement < 2; ++complement) {
			Mask part = vertices & -vertices;
			for (Mask todo = part; todo;) {
				Mask neighbors = adjacent[std::countr_zero(todo)];
				if (complement) neighbors = ~neighbors;
				Mask add = vertices & neighbors & ~part;
				todo = (todo & (todo - 1)) | add;
				part |= add;
			}
			Mask rest = vertices ^ part;
			if (rest) {
				int a = solve(part), b = solve(rest);
				if (!complement) return std::max(a, b);
				if constexpr (Restore)
					for (Mask s = rest; s; s &= s - 1) result[std::countr_zero(s)] += a;
				return a + b;
			}
		}
		best = std::popcount(vertices) + 1;
		lower = 0;
		for (Mask s = vertices; s; s &= s - 1) forbidden[std::countr_zero(s)] = 0;
		std::fill_n(blocked, best - 1, Mask(0));
		Mask remaining = vertices;
		for (Mask clique = vertices; clique;) {
			int v = select(clique, false);
			clique &= adjacent[v];
			remaining ^= bit(v);
			blocked[lower] = adjacent[v] & remaining;
			for (Mask s = blocked[lower]; s; s &= s - 1) forbidden[std::countr_zero(s)] |= bit(lower);
			if constexpr (Restore) color[v] = lower;
			++lower;
		}
		Mask peeled = 0;
		for (Mask s = remaining; s; s &= s - 1) {
			int v = std::countr_zero(s);
			if (std::popcount(adjacent[v] & vertices) < lower) {
				if constexpr (Restore) peeled |= bit(v);
				remaining ^= bit(v);
				vertices ^= bit(v);
			}
		}
		search(remaining, lower, vertices);
		if constexpr (Restore) while (peeled) {
			int v = 63 - std::countl_zero(peeled);
			peeled ^= bit(v);
			Mask used = 0;
			for (Mask t = adjacent[v] & vertices; t; t &= t - 1) used |= bit(result[std::countr_zero(t)]);
			result[v] = std::countr_zero(~used);
			vertices |= bit(v);
		}
		return best;
	}
	int solve_blocks(Mask unseen) {
		struct Block {
			Mask others;
			int anchor;
		} blocks[64];
		int count = 0;
		auto visit = [&](auto &&self, int v, Mask ancestors, Mask &group) -> Mask {
			unseen ^= bit(v);
			group = bit(v);
			Mask back = adjacent[v] & ancestors;
			while (Mask children = adjacent[v] & unseen) {
				Mask child;
				Mask reached = self(self, std::countr_zero(children), ancestors | bit(v), child) & ~bit(v);
				if (!reached) blocks[count++] = {child, v};
				else group |= child, back |= reached;
			}
			return back;
		};
		while (unseen) {
			Mask group;
			visit(visit, std::countr_zero(unseen), 0, group);
		}
		int answer = 1;
		while (count) {
			auto [others, anchor] = blocks[--count];
			if (std::has_single_bit(others)) {
				answer = std::max(answer, 2);
				if constexpr (Restore) result[std::countr_zero(others)] = !result[anchor];
				continue;
			}
			Mask block = others | bit(anchor);
			int wanted = Restore ? result[anchor] : 0;
			answer = std::max(answer, solve(block, true));
			if constexpr (Restore) {
				int local = result[anchor];
				if (local == wanted) continue;
				for (Mask s = block; s; s &= s - 1) {
					int &c = result[std::countr_zero(s)];
					if (c == local) c = wanted;
					else if (c == wanted) c = local;
				}
			}
		}
		return answer;
	}
	int run(int n, std::span<const std::pair<int, int>> edges, int *out) {
		assert(0 <= n && n <= 64);
		for (auto [u, v] : edges) {
			assert(0 <= u && u < n && 0 <= v && v < n && u != v);
			adjacent[u] |= bit(v);
			adjacent[v] |= bit(u);
		}
		result = out;
		return n ? solve_blocks(first(n)) : 0;
	}
};
}

[[nodiscard]] inline int chromatic_number(int n, std::span<const std::pair<int, int>> edges) {
	chromatic_number_detail::Solver<false> solver;
	return solver.run(n, edges, nullptr);
}

[[nodiscard]] inline std::vector<int> minimum_vertex_coloring(int n, std::span<const std::pair<int, int>> edges) {
	assert(0 <= n && n <= 64);
	std::vector<int> result(n);
	chromatic_number_detail::Solver<true> solver;
	solver.run(n, edges, result.data());
	return result;
}


#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#line 8 "components/fast_io.hpp"
#include <charconv>
#include <cstddef>
#line 11 "components/fast_io.hpp"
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


#line 6 "test/chromatic_number.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<std::pair<int, int>> edges(m);
	for (auto &[u, v] : edges) input.read(u), input.read(v);
	output.println(chromatic_number(n, edges));
}
