#include "convolution/min_plus_convolution.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <random>
#include <type_traits>
#include <vector>

template <class T, class Compare>
std::vector<T> naive(const std::vector<T> &a, const std::vector<T> &b, Compare compare) {
	if (a.empty() || b.empty()) return {};
	std::vector<T> result(a.size() + b.size() - 1);
	std::vector<bool> done(result.size());
	for (std::size_t i = 0; i < a.size(); ++i)
		for (std::size_t j = 0; j < b.size(); ++j) {
			T value = a[i] + b[j];
			if (!done[i + j] || compare(value, result[i + j])) result[i + j] = value;
			done[i + j] = true;
		}
	return result;
}

template <class T>
void check(const std::vector<T> &a, const std::vector<T> &b) {
	const auto saved_a = a, saved_b = b;
	assert(min_plus_convolution_convex(a, b) == naive(a, b, std::less<T>{}));
	assert(a == saved_a && b == saved_b);
	if constexpr (std::is_signed_v<T>) {
		std::vector<T> x = a, y = b;
		for (auto &value : x) value = -value;
		for (auto &value : y) value = -value;
		assert(max_plus_convolution_concave(x, y) == naive(x, y, std::greater<T>{}));
	}
}

template <class T>
void small_integers() {
	std::mt19937 rng(71651);
	for (int n : {0, 1, 2, 3, 15, 16, 17, 65, 130})
		for (int m : {0, 1, 2, 3, 15, 16, 17, 65, 140}) {
			std::vector<T> a(n), b(m);
			for (int i = std::max(0, n - 3); i < n; ++i) a[i] = (i - std::max(0, n - 3) + 1) * (i - std::max(0, n - 3) + 2) / 2;
			for (auto &value : b) value = T(rng() % 51);
			check(a, b);
			std::sort(b.begin(), b.end());
			for (int i = 1; i < m; ++i) b[i] = 0;
			check(a, b);
		}
}

void boundaries() {
	using I = std::int64_t;
	using U = std::uint64_t;
	std::mt19937_64 rng(934555);
	for (int repeat = 0; repeat < 12; ++repeat) {
		std::vector<I> a(130), b(140);
		for (int i = 0; i < int(a.size()); ++i) a[i] = I(i) * i;
		for (auto &value : b) value = I(rng() % 10001);
		I abase = repeat % 2 ? std::numeric_limits<I>::min() + 100000 : std::numeric_limits<I>::max() - 100000;
		I bbase = repeat % 2 ? std::numeric_limits<I>::max() - 100000 : std::numeric_limits<I>::min() + 100000;
		for (auto &value : a) value += abase;
		for (auto &value : b) value += bbase;
		check(a, b);
		std::vector<U> x(130), y(140);
		for (int i = 0; i < int(x.size()); ++i) x[i] = std::numeric_limits<U>::max() - 100000 + U(i) * i;
		for (auto &value : y) value = rng() % 10001;
		check(x, y);
	}
	check(std::vector<I>{std::numeric_limits<I>::min() + 10, -1, std::numeric_limits<I>::max() - 10}, std::vector<I>{0, 0, 0});
	check(std::vector<U>{0, 0, std::numeric_limits<U>::max() - 10}, std::vector<U>{0, 1});
	assert(min_plus_convolution_convex(std::vector<U>{std::numeric_limits<U>::max()}, std::vector<U>{1}) == std::vector<U>{0});
	std::vector<I> a(130), b(140);
	a.back() = I(std::numeric_limits<std::uint32_t>::max()) - 3;
	for (int i = 0; i < int(b.size()); ++i) b[i] = i & 1;
	check(a, b);
	a.back() = I(1) << 50;
	check(a, b);
#if defined(__SIZEOF_INT128__)
	assert((!min_plus_convolution_integral_detail::multiply<I, true>({std::numeric_limits<I>::max()}, {1})));
	assert((!min_plus_convolution_integral_detail::multiply<I, true>({std::numeric_limits<I>::min()}, {-1})));
	assert((!min_plus_convolution_integral_detail::multiply<U, true>({std::numeric_limits<U>::max()}, {1})));
#endif
}

void unsigned_borrowed() {
	using U = std::uint32_t;
	std::mt19937 rng(409229);
	for (int n : {2, 17, 129, 257}) for (int m : {1, 2, 15, 127, 257}) {
		std::vector<U> a(n), b(m);
		U maximum = 0;
		for (int i = 0; i < n; ++i) {
			int d = i - n / 2;
			a[i] = U(d * d), maximum = std::max(maximum, a[i]);
		}
		for (auto &value : b) value = rng() % 1002;
		b[0] = 1001;
		check(a, b);
		U offset = UINT32_MAX - maximum - 2 * U(1001) - 1;
		for (auto &value : a) value += offset;
		for (int boundary = 0; boundary < 3; ++boundary) {
			check(a, b);
			for (auto &value : a) ++value;
		}
	}
}

void unsigned_rank() {
	using U = std::uint32_t;
	std::mt19937 rng(409555);
	constexpr int n = 4096, m = 4097;
	for (int kind = 0; kind < 4; ++kind) {
		std::vector<U> a(n), b(m);
		for (int i = 0; i < n; ++i) {
			int d = kind == 0 ? i - n / 2 : kind == 1 ? i : n - 1 - i;
			a[i] = kind == 3 ? (i == 0 || i == n - 1 ? 0 : UINT32_MAX - 1000) : U(n * n - d * d);
		}
		U bound = kind == 3 ? U(1000) : U(n * n);
		for (auto &v : b) v = rng() % (bound + 1);
		b[0] = bound;
		if (kind == 1) std::sort(b.begin(), b.end(), std::greater<U>{});
		if (kind == 2) std::sort(b.begin(), b.end());
		if (kind < 3) {
			U offset = UINT32_MAX - *std::max_element(a.begin(), a.end()) - bound;
			for (auto &v : a) v += offset;
		}
		min_plus_convolution_envelope_detail::Envelope::Rank rank(a, m);
		rank.build();
		for (int sample = 0; sample < 100; ++sample) {
			std::int64_t threshold = std::int64_t((std::uint64_t(rng()) << 32 | rng()) % (2 * std::uint64_t(UINT32_MAX) + 3)) - UINT32_MAX - 1;
			if (sample < 50) threshold = std::int64_t(rng() % 20001) - 10000;
			auto [low, high] = rank(threshold);
			int count = 0;
			for (int i = 1; i < n; ++i) count += std::int64_t(a[i]) - a[i - 1] >= threshold;
			assert(low <= count && count <= high);
		}
		const auto saved_a = a, saved_b = b;
		auto expected = naive(a, b, std::less<U>{});
		assert(min_plus_convolution_concave(a, b) == expected);
		assert(min_plus_convolution_envelope_detail::Envelope::execute<true>(a, b) == expected);
		assert(a == saved_a && b == saved_b);
		U amax = *std::max_element(a.begin(), a.end());
		for (auto &v : a) v = amax - v;
		for (auto &v : b) v = bound - v;
		assert(max_plus_convolution_convex(a, b) == naive(a, b, std::greater<U>{}));
	}
}

struct Value {
	long long value = 0;
	friend Value operator+(Value a, Value b) { return {a.value + b.value}; }
	friend bool operator<(Value a, Value b) { return a.value < b.value; }
	friend bool operator>(Value a, Value b) { return b < a; }
	friend bool operator==(Value, Value) = default;
};

void generic() {
	std::vector<Value> a{{3}, {1}, {0}, {3}}, b{{5}, {1}, {3}, {3}, {2}};
	assert(min_plus_convolution_convex(a, b) == naive(a, b, std::less<Value>{}));
	auto compare = [](Value x, Value y) { return x < y; };
	assert(min_plus_convolution_detail::multiply(a, b, compare) == naive(a, b, compare));
	check(std::vector<double>{3, 1, 0, 3}, std::vector<double>{5, 1, 3, 3, 2});
	assert(min_plus_convolution_convex(std::vector<bool>(4, false), std::vector<bool>(5, true)) == std::vector<bool>(8, true));
#if defined(__SIZEOF_INT128__)
	static_assert(!min_plus_convolution_integral_detail::supported<__int128_t>);
	std::vector<__int128_t> x(130), y(140);
	for (int i = 0; i < int(x.size()); ++i) x[i] = (__int128_t(1) << 120) + i * i;
	for (int i = 0; i < int(y.size()); ++i) y[i] = -(__int128_t(1) << 120) + i % 7;
	assert(min_plus_convolution_convex(x, y) == naive(x, y, std::less<__int128_t>{}));
#endif
}

void kernel() {
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
	if (!min_plus_convolution_integral_detail::available()) return;
	using K = min_plus_convolution_integral_detail::Kernel;
	using U = std::uint32_t;
	constexpr int n = 17, m = 19, capacity = 48;
	alignas(32) std::array<U, n + 2 * K::pad + 1> storage_a{};
	alignas(32) std::array<U, m + 1> storage_b{};
	alignas(32) std::array<U, capacity + 2> output{};
	storage_a.fill(std::numeric_limits<U>::max() - 10);
	output.fill(71651);
	U *a = storage_a.data() + K::pad + 1, *b = storage_b.data() + 1;
	for (int i = 0; i < n; ++i) a[i] = i * i;
	for (int i = 0; i < m; ++i) b[i] = i % 11;
	const auto saved_a = storage_a;
	const auto saved_b = storage_b;
	const auto saved_output = output;
	assert(!K::multiply(a, b, n, m, output.data() + 1, capacity, 0));
	assert(output == saved_output);
	assert(K::multiply(a, b, n, m, output.data() + 1, capacity, 16 * (n + m)));
	assert(output.front() == saved_output.front() && output.back() == saved_output.back());
	assert(storage_a == saved_a && storage_b == saved_b);
	for (int k = 0; k < n + m - 1; ++k) {
		U best = std::numeric_limits<U>::max();
		for (int i = 0; i < n; ++i) if (0 <= k - i && k - i < m) best = std::min(best, a[i] + b[k - i]);
		assert(output[k + 1] == best);
	}
	assert(!K::multiply(a, b, n, m, output.data() + 1, capacity - 1, 16 * (n + m)));
	assert(!K::multiply(a, b, std::numeric_limits<int>::max(), m, output.data() + 1, capacity, 16 * (n + m)));
#endif
}

void kernel_blocks() {
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
	if (!min_plus_convolution_integral_detail::available()) return;
	using K = min_plus_convolution_integral_detail::Kernel;
	using U = std::uint32_t;
	std::mt19937 rng(409564);
	for (int n : {1, 63, 64, 65, 127, 128, 129, 255, 256, 257}) {
		std::vector<U> input(n), output((n + 63) / 64);
		for (auto &x : input) x = rng();
		K::block_minima(input.data(), n, output.data());
		for (int j = 0; j < int(output.size()); ++j)
			assert(output[j] == *std::min_element(input.begin() + j * 64, input.begin() + std::min(n, (j + 1) * 64)));
	}
	for (auto [n, m] : std::array<std::array<int, 2>, 8>{std::array{2, 4097}, {3, 4096}, {17, 257}, {2048, 2048}, {2048, 2049}, {2049, 2049}, {257, 4097}, {4097, 257}}) {
		for (int kind = 0; kind < 3; ++kind) {
			int length = n + m - 1, capacity = (length + K::group - 1) / K::group * K::group;
			std::vector<U> storage(n + 2 * K::pad + 2, U(-1) - 1000), b(m), output(capacity + 2, 71651);
			storage.front() = storage.back() = 0;
			U *a = storage.data() + K::pad + 1;
			int center = kind == 1 ? 0 : n / 2;
			for (int i = 0; i < n; ++i) {
				std::int64_t d = i - center;
				a[i] = kind == 0 ? 0 : kind == 1 ? U(std::uint64_t(i) * ((UINT32_MAX - 4000) / (n - 1))) : U(d * d);
			}
			for (auto &x : b) x = kind == 0 ? 0 : rng() % 1001;
			const auto saved_a = storage, saved_b = b, saved_output = output;
			assert(!K::multiply(a, b.data(), n, m, output.data() + 1, capacity, 0));
			assert(output == saved_output);
			assert(K::multiply(a, b.data(), n, m, output.data() + 1, capacity, std::uint64_t(n + m) * 16));
			assert(output.front() == saved_output.front() && output.back() == saved_output.back());
			assert(storage == saved_a && b == saved_b);
			for (int row = 0; row < length; ++row) {
				U best = U(-1);
				for (int j = std::max(0, row + 1 - n); j < m && j <= row; ++j) best = std::min(best, a[row - j] + b[j]);
				assert(output[row + 1] == best);
			}
			std::vector<U> amin((n + 63) / 64), bmin((m + 63) / 64);
			K::block_minima(a, n, amin.data());
			K::block_minima(b.data(), m, bmin.data());
			for (int i = int(amin.size()) - 1; i; --i) amin[i] = std::min(amin[i], amin[i - 1]);
			for (int sample = 0; sample < 80; ++sample) {
				int row = int(rng() % length), low = std::max(0, row + 1 - n), high = std::min(m - 1, row);
				if (high - low > 128) low += rng() % (high - low - 127);
				int best = low;
				for (int j = low + 1; j <= high; ++j) if (a[row - j] + b[j] < a[row - best] + b[best]) best = j;
				assert(K::bounded_argmin(a, b.data(), row, low, high, amin.data(), bmin.data(), center) == best);
			}
		}
	}
#endif
}

void opposite() {
	std::mt19937_64 rng(5738);
	for (int n : {0, 1, 2, 7, 63, 64, 65, 127, 256})
		for (int m : {0, 1, 2, 13, 65, 257}) {
			std::vector<std::int64_t> a(n), b(m);
			std::int64_t slope = 500;
			for (int i = 1; i < n; ++i) {
				slope -= rng() % 31;
				a[i] = a[i - 1] + slope;
			}
			for (auto &v : b) v = std::int64_t(rng() % 100000) - 50000;
			assert(min_plus_convolution_concave(a, b) == naive(a, b, std::less<>{}));
			for (auto &v : a) v = -v;
			assert(max_plus_convolution_convex(a, b) == naive(a, b, std::greater<>{}));
		}
	for (int n : {0, 1, 2, 7, 8, 9, 16, 63, 64, 65, 130, 257})
		for (int m : {0, 1, 2, 8, 9, 13, 65, 140}) {
			using V = std::uint32_t;
			std::vector<V> a(n), b(m);
			for (int i = 0; i < n; ++i) a[i] = UINT32_MAX - 1000 - V(i) * i;
			for (auto &v : b) v = V(rng() % 1001);
			if (!b.empty()) b[0] = 1000;
			auto original_a = a, original_b = b;
			assert(min_plus_convolution_concave(a, b) == naive(a, b, std::less<>{}));
			assert(a == original_a && b == original_b);
		}
	assert((min_plus_convolution_concave(std::vector<std::uint32_t>{UINT32_MAX - 1}, std::vector<std::uint32_t>{1})
		== std::vector<std::uint32_t>{UINT32_MAX}));
	assert((!min_plus_convolution_envelope_detail::multiply<std::uint32_t, true>({UINT32_MAX}, {1})));
	using I = std::int64_t;
	using U = std::uint64_t;
	I lower = std::numeric_limits<I>::min(), upper = std::numeric_limits<I>::max();
	for (I offset : {lower + 1000000, upper - 1000000}) {
		std::vector<I> a(130), b(140);
		for (int i = 0; i < 130; ++i) a[i] = offset - I(i) * i;
		for (int i = 0; i < 140; ++i) b[i] = i;
		assert(min_plus_convolution_concave(a, b) == naive(a, b, std::less<>{}));
	}
	std::vector<U> a(130), b(140);
	for (int i = 0; i < 130; ++i) a[i] = std::numeric_limits<U>::max() - I(i) * i - 1000;
	for (int i = 0; i < 140; ++i) b[i] = i;
	assert(min_plus_convolution_concave(a, b) == naive(a, b, std::less<>{}));
	std::vector<I> wide(130, I(1) << 50);
	wide.front() = wide.back() = 0;
	assert(min_plus_convolution_concave(wide, std::vector<I>{1, -1}) == naive(wide, std::vector<I>{1, -1}, std::less<>{}));
	std::vector<I> full(130, std::numeric_limits<std::uint32_t>::max());
	full.front() = full.back() = 0;
	assert(min_plus_convolution_concave(full, std::vector<I>{0, 0}) == naive(full, std::vector<I>{0, 0}, std::less<>{}));
	std::vector<Value> generic_a{{0}, {5}, {7}, {6}}, generic_b{{3}, {-1}, {2}};
	assert(min_plus_convolution_concave(generic_a, generic_b) == naive(generic_a, generic_b, std::less<>{}));
}

#if defined(__SIZEOF_INT128__)

template <class T, bool Minimum>
std::vector<T> merge_reference(const std::vector<T> &a, const std::vector<T> &b) {
	using W = __int128_t;
	int i = 0, j = 0;
	std::vector<T> result{T(W(a[0]) + W(b[0]))};
	while (i + 1 < int(a.size()) || j + 1 < int(b.size())) {
		bool left = j + 1 == int(b.size());
		if (i + 1 < int(a.size()) && j + 1 < int(b.size())) {
			W x = W(a[i + 1]) - W(a[i]), y = W(b[j + 1]) - W(b[j]);
			left = Minimum ? x < y : x > y;
		}
		if (left) ++i;
		else ++j;
		result.push_back(T(W(a[i]) + W(b[j])));
	}
	return result;
}

void unsigned_merge() {
	using U = std::uint32_t;
	std::mt19937 rng(409575);
	for (auto [n, m] : std::array<std::array<int, 2>, 7>{std::array{2048, 2048}, {2048, 2049}, {2050, 2051}, {2060, 2079}, {3000, 1001}, {4095, 2}, {8001, 17}}) {
		for (int kind = 0; kind < 4; ++kind) {
			auto shape = [&](int count) {
				std::vector<std::int64_t> values(count);
				std::int64_t slope = -3000;
				for (int i = 1; i < count; ++i) {
					slope += kind == 0 ? rng() % 7 : kind == 3 ? i % 2 : 0;
					values[i] = values[i - 1] + (kind == 1 ? 0 : slope);
				}
				auto low = *std::min_element(values.begin(), values.end());
				std::vector<U> result(count);
				for (int i = 0; i < count; ++i) result[i] = U(values[i] - low);
				return result;
			};
			auto a = shape(n), b = shape(m);
			U amax = *std::max_element(a.begin(), a.end()), bmax = *std::max_element(b.begin(), b.end());
			if (kind & 1) for (auto &v : a) v += UINT32_MAX - amax - bmax;
			const auto saved_a = a, saved_b = b;
			auto minimum = merge_reference<U, true>(a, b);
			assert(min_plus_convolution_convex(a, b) == minimum);
			assert(a == saved_a && b == saved_b);
			if (n == 2050 && kind == 0) assert(minimum == naive(a, b, std::less<U>{}));
			amax = *std::max_element(a.begin(), a.end());
			for (auto &v : a) v = amax - v;
			for (auto &v : b) v = bmax - v;
			if (kind & 1) {
				U offset = UINT32_MAX - *std::max_element(a.begin(), a.end()) - *std::max_element(b.begin(), b.end());
				for (auto &v : a) v += offset;
			}
			auto maximum = merge_reference<U, false>(a, b);
			assert(max_plus_convolution_concave(a, b) == maximum);
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
			if (min_plus_convolution_integral_detail::available() && n + m - 1 >= 4096) {
				std::vector<U> output(maximum.size() + 2, 71651);
				min_plus_convolution_integral_detail::Kernel::merge32<false>(a.data(), b.data(), n, m, output.data() + 1);
				assert(output.front() == 71651 && output.back() == 71651);
				assert(std::equal(maximum.begin(), maximum.end(), output.begin() + 1));
			}
#endif
		}
	}
}

template <class T>
void large_convex() {
	using W = __int128_t;
	std::mt19937 rng(7251);
	W abase = W(std::numeric_limits<T>::max()) - 4000000000LL;
	if constexpr (std::is_signed_v<T>) abase = W(std::numeric_limits<T>::min()) + 4000000000LL;
	W bbase = std::is_signed_v<T> ? W(std::numeric_limits<T>::max()) - 4000000000LL : W(2000000000LL);
	for (auto [n, m] : std::array<std::array<int, 2>, 6>{std::array{2, 4095}, {4095, 2}, {2050, 2051}, {2060, 2079}, {3000, 1001}, {8001, 17}}) {
		for (int kind = 0; kind < 3; ++kind) {
			auto shape = [&](int count) {
				std::vector<std::int64_t> values(count);
				std::int64_t slope = -3000;
				for (int i = 1; i < count; ++i) {
					slope += kind == 0 ? rng() % 7 : 0;
					values[i] = values[i - 1] + (kind == 2 ? slope : kind == 0 ? slope : 0);
				}
				auto low = *std::min_element(values.begin(), values.end());
				for (auto &v : values) v -= low;
				return values;
			};
			auto x = shape(n), y = shape(m);
			std::vector<T> a(n), b(m), c(n), d(m);
			for (int i = 0; i < n; ++i) a[i] = T(abase + x[i]), c[i] = T(abase - x[i]);
			for (int i = 0; i < m; ++i) b[i] = T(bbase + y[i]), d[i] = T(bbase - y[i]);
			assert((min_plus_convolution_convex(a, b) == merge_reference<T, true>(a, b)));
			assert((max_plus_convolution_concave(c, d) == merge_reference<T, false>(c, d)));
		}
	}
	std::vector<T> wide(4097, std::numeric_limits<T>::lowest() + 100), zero(17);
	wide.back() = std::numeric_limits<T>::max() - 100;
	assert((min_plus_convolution_convex(wide, zero) == merge_reference<T, true>(wide, zero)));
	std::fill(wide.begin(), wide.end(), std::numeric_limits<T>::max() - 100);
	wide.front() = std::numeric_limits<T>::lowest() + 100;
	assert((max_plus_convolution_concave(wide, zero) == merge_reference<T, false>(wide, zero)));
	zero.resize(wide.size());
	zero.back() = 1;
	std::fill(wide.begin(), wide.end(), std::numeric_limits<T>::lowest() + 100);
	wide.back() = std::numeric_limits<T>::max() - 100;
	assert((min_plus_convolution_convex(wide, zero) == merge_reference<T, true>(wide, zero)));
	std::fill(zero.begin(), zero.end(), T(1));
	zero.front() = 0;
	std::fill(wide.begin(), wide.end(), std::numeric_limits<T>::max() - 100);
	wide.front() = std::numeric_limits<T>::lowest() + 100;
	assert((max_plus_convolution_concave(wide, zero) == merge_reference<T, false>(wide, zero)));
}

#endif

int main() {
	static_assert(!min_plus_convolution_integral_detail::supported<bool>);
	small_integers<std::int8_t>();
	small_integers<std::uint8_t>();
	small_integers<std::int16_t>();
	small_integers<std::uint16_t>();
	small_integers<std::int32_t>();
	small_integers<std::uint32_t>();
	small_integers<std::int64_t>();
	small_integers<std::uint64_t>();
	boundaries();
	unsigned_borrowed();
	unsigned_rank();
	generic();
	kernel();
	kernel_blocks();
	opposite();
#if defined(__SIZEOF_INT128__)
	unsigned_merge();
	large_convex<std::int64_t>();
	large_convex<std::uint64_t>();
#endif
}
