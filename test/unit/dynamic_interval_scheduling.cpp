#include "data_structure/dynamic_interval_scheduling.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <random>
#include <set>
#include <tuple>
#include <vector>

using Schedule = DynamicIntervalScheduling;
using Interval = std::pair<std::int64_t, std::int64_t>;

int brute(const std::vector<Interval> &jobs, std::int64_t start = INT64_MIN) {
	int best = 0;
	for (auto [l, r] : jobs)
		if (l >= start) best = std::max(best, 1 + brute(jobs, r));
	return best;
}

int main() {
	Schedule s;
	assert(s.empty() && !s.maximum_size() && !s.erase(-1) && !s.erase(0));
	int a = s.insert(INT64_MIN, INT64_MIN + 1);
	int b = s.insert(INT64_MIN + 1, INT64_MAX);
	int c = s.insert(INT64_MIN + 1, INT64_MAX);
	s.insert(INT64_MIN, INT64_MAX);
	auto copy = s;
	assert(s.maximum_size() == 2 && s.size() == 4);
	assert(s.erase(b) && !s.erase(b) && s.maximum_size() == 2);
	assert(s.erase(c) && s.maximum_size() == 1);
	assert(copy.erase(a) && copy.maximum_size() == 1 && copy.size() == 3);

	s.clear();
	for (int i = 0; i < 255; ++i) {
		std::int64_t start = i < 128 ? INT64_MIN + i : INT64_MAX - i;
		s.insert(start, start + 1);
	}
	for (int i = 0; i < 128; ++i) {
		assert(s.erase(i));
		assert(s.maximum_size() == 254 - i);
	}
	s.insert(INT64_MIN, INT64_MAX - 254);
	assert(s.maximum_size() == 128);

	std::mt19937_64 gen(777);
	for (int t = 0; t < 32; ++t) {
		s.clear();
		std::vector<Interval> jobs;
		std::vector<int> ids;
		int next = 0;
		for (int i = 0; i < 256; ++i) {
			if (jobs.empty() || (jobs.size() < 10 && gen() % 2)) {
				auto pick = [&]() { return t % 2 ? std::int64_t(gen()) : std::int64_t(gen() % 9) - 4; };
				auto l = pick(), r = pick();
				while (l == r) r = pick();
				if (l > r) std::swap(l, r);
				jobs.emplace_back(l, r);
				ids.push_back(s.insert(l, r));
				assert(ids.back() == next++);
			} else {
				int j = gen() % jobs.size();
				assert(s.erase(ids[j]));
				ids.erase(ids.begin() + j);
				jobs.erase(jobs.begin() + j);
			}
			assert(s.size() == int(jobs.size()) && s.empty() == jobs.empty());
			assert(s.maximum_size() == brute(jobs));
		}
	}

	for (int width : {1, 17, 512}) {
		s.clear();
		std::set<std::tuple<int, int, int>> live;
		auto check = [&]() {
			int count = 0, start = 0;
			for (auto [r, l, id] : live)
				if (l >= start) ++count, start = r;
			assert(s.maximum_size() == count);
		};
		std::vector<decltype(live)::iterator> order;
		for (int i = 0; i < 2048; ++i) {
			int l = i % 3 ? i : gen() % 2048;
			int r = l + (i % 3 ? width : 1 + gen() % width);
			order.push_back(live.emplace(r, l, s.insert(l, r)).first);
			check();
		}
		std::shuffle(order.begin(), order.end(), gen);
		for (auto it : order) {
			assert(s.erase(std::get<2>(*it)));
			live.erase(it);
			check();
		}
		assert(s.empty());
	}
}
