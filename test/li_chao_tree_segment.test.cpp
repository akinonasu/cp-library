#define PROBLEM "https://judge.yosupo.jp/problem/segment_add_get_min"
#include "../data_structure/li_chao_tree.hpp"
#include "../components/radix_sort.hpp"
#include <bit>
#include <algorithm>
#include <cstdint>
#include "../components/fast_io.hpp"
#include <utility>
#include <vector>

using namespace std;

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	struct Query {
		int32_t l, r, a;
		int type;
		int64_t b;
	};
	vector<Query> queries(n + q);
	vector<uint64_t> points;
	points.reserve(2 * queries.size());
	auto endpoint = [&](int32_t value, unsigned tag) { points.push_back((uint64_t(uint32_t(value) ^ (1U << 31)) << 32) | tag); };
	int count = 0;
	for (int i = 0; i < n + q; ++i) {
		auto &[l, r, a, type, b] = queries[i];
		if (i >= n) input.read(type);
		input.read(l);
		if (type == 0) {
			input.read(r), input.read(a), input.read(b);
			endpoint(l, 4U * i), endpoint(r, 4U * i + 1);
		} else {
			endpoint(l, 4U * i + 2);
			++count;
		}
	}
	if (!count) return 0;
	stable_radix_sort<11>(points, [](uint64_t point) { return uint32_t(point >> 32); });
	vector<int64_t> xs;
	xs.reserve(count);
	for (auto point : points) {
		const int x = bit_cast<int32_t>(uint32_t(point >> 32) ^ (1U << 31));
		unsigned tag = uint32_t(point);
		auto &query = queries[tag / 4];
		const bool seen = !xs.empty() && xs.back() == x;
		(tag & 1 ? query.r : query.l) = int(xs.size()) - int(seen);
		if ((tag & 2) && !seen) xs.push_back(x);
	}
	LiChaoTree<int64_t, false, int64_t> tree(std::move(xs));
	for (int i = n - 1; i >= 0; --i) {
		auto &[l, r, a, type, b] = queries[i];
		tree.add_segment_index(l, r, a, b);
	}
	if (count == q) {
		vector<int64_t> minima(tree.size());
		for (int i = 0; i < tree.size(); ++i) minima[i] = tree.query_index(i).value_or(INT64_MAX);
		for (int i = n; i < n + q; ++i) {
			const int64_t value = minima[queries[i].l];
			if (value == INT64_MAX) output.write("INFINITY\n");
			else output.println(value);
		}
		return 0;
	}
	for (int i = n; i < n + q; ++i) {
		const auto &[l, r, a, type, b] = queries[i];
		if (!type) tree.add_segment_index(l, r, a, b);
		else {
			auto value = tree.query_index(l);
			if (value) output.println(*value);
			else output.write("INFINITY\n");
		}
	}
}
