#include "../../string/dynamic_pattern_matching.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <random>
#include <span>

std::vector<int> naive(std::string_view text, std::string_view pattern) {
	std::vector<int> result;
	for (std::size_t i = 0; i <= text.size(); ++i)
		if (pattern.size() <= text.size() - i && text.substr(i, pattern.size()) == pattern) result.push_back(static_cast<int>(i));
	return result;
}

void check(const DynamicPatternMatching &matching, const std::string &pattern) {
	assert(matching.size() == pattern.size());
	assert(matching.empty() == pattern.empty());
	assert(matching.str() == pattern);
	auto expected = naive(matching.text(), pattern), actual = matching.occurrences();
	assert(matching.count() == int(expected.size()));
	auto [l, r] = matching.occurrence_range();
	assert(r - l == matching.count());
	for (int i = 0; i < matching.count(); ++i) {
		assert(matching.occurrence(i) == actual[i]);
		assert(actual[i] == matching.suffix_array()[l + i]);
	}
	std::sort(actual.begin(), actual.end());
	assert(actual == expected);
	for (std::size_t i = 0; i < pattern.size(); ++i) assert(matching[i] == pattern[i]);
}

void ranges() {
	std::mt19937 rng(246);
	for (int n = 0; n <= 65; ++n) {
		std::string text(n, 'a');
		for (char &c : text) c = char(rng() % 5);
		SuffixRangeIndex index(text);
		auto missing = index.concat(index.character('x'), index.character('y'));
		assert(missing.left == missing.right && missing.length == 2);
		missing = index.concat(missing, index.character('a'));
		assert(missing.left == missing.right && missing.length == 3);
		std::vector<SuffixRangeIndex::SubstringQuery> queries;
		for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
			auto range = index.empty_range();
			for (int i = l; i < r; ++i) range = index.concat(range, index.character(text[i]));
			assert(range.length == r - l);
			assert(range.right - range.left == int(naive(text, text.substr(l, r - l)).size()));
			for (int k : {0, (r - l) / 2, r - l}) {
				queries.push_back({range, k, r - l});
				auto prefix = index.substring(range, 0, k), suffix = index.substring(range, k, r - l);
				assert(prefix.right - prefix.left == int(naive(text, text.substr(l, k)).size()));
				assert(suffix.right - suffix.left == int(naive(text, text.substr(l + k, r - l - k)).size()));
				auto joined = index.concat(prefix, suffix);
				assert(joined.left == range.left && joined.right == range.right && joined.length == range.length);
			}
		}
		auto cuts = index.substring_many(queries);
		assert(cuts.size() == queries.size());
		for (std::size_t i = 0; i < queries.size(); ++i) {
			auto [range, l, r] = queries[i];
			auto pattern = std::string_view(text).substr(index.suffix_array()[range.left] + l, r - l);
			auto expected = index.longest_prefix(pattern).first;
			assert(cuts[i].left == expected.left && cuts[i].right == expected.right && cuts[i].length == r - l);
		}
		for (int query = 0; query < 100; ++query) {
			std::string pattern(rng() % 70, '\0');
			for (char &c : pattern) c = char(rng() % 6);
			auto [range, length] = index.longest_prefix(pattern);
			int expected = 0;
			while (expected < int(pattern.size()) && !naive(text, pattern.substr(0, expected + 1)).empty()) ++expected;
			assert(length == expected && range.length == expected);
		}
	}
	SuffixRangeIndex repeated(std::string(1024, 'x'));
	assert(repeated.substring_many({}).empty());
	auto full = repeated.longest_prefix(repeated.text()).first;
	for (int q : {1, 512}) {
		std::vector<SuffixRangeIndex::SubstringQuery> queries(q, {full, 23, 70});
		auto cuts = repeated.substring_many(queries);
		assert(int(cuts.size()) == q);
		for (auto s : cuts) assert(s.left == 47 && s.right == 1025 && s.length == 47);
	}
}

std::string binary(int mask) {
	std::string result;
	for (; mask > 1; mask >>= 1) result += char('a' + (mask & 1));
	return result;
}

void exhaustive() {
	for (int t = 1; t < 64; ++t) {
		DynamicPatternMatching base(binary(t));
		for (int p = 1; p < 64; ++p) {
			auto pattern = binary(p);
			base.assign(pattern);
			check(base, pattern);
			for (std::size_t i = 0; i <= pattern.size(); ++i) {
				for (char c : {'a', 'b', 'c'}) {
					auto changed = base;
					changed.insert(i, c);
					auto expected = pattern; expected.insert(expected.begin() + i, c);
					check(changed, expected);
					if (i < pattern.size()) {
						changed = base; changed.set(i, c);
						expected = pattern; expected[i] = c;
						check(changed, expected);
					}
				}
				for (std::size_t j = i; j <= pattern.size(); ++j) {
					auto changed = base;
					changed.erase(i, j);
					auto expected = pattern; expected.erase(i, j - i);
					check(changed, expected);
					for (std::size_t k = 0; k <= pattern.size(); ++k) {
						changed = base; changed.copy(i, j, k);
						expected = pattern; expected.insert(k, pattern.substr(i, j - i));
						check(changed, expected);
						if (k <= pattern.size() - (j - i)) {
							changed = base; changed.move(i, j, k);
							expected = pattern; expected.erase(i, j - i); expected.insert(k, pattern.substr(i, j - i));
							check(changed, expected);
						}
					}
				}
			}
			check(base, pattern);
			base.compact();
		}
	}
}

void randomized() {
	std::mt19937_64 rng(985738);
	for (int trial = 0; trial < 100; ++trial) {
		std::string text(rng() % 150, '\0');
		int alphabet = trial % 3 == 0 ? 256 : trial % 3 + 1;
		for (char &c : text) c = char(rng() % alphabet);
		DynamicPatternMatching matching(text);
		std::string pattern;
		std::vector<std::pair<DynamicPatternMatching, std::string>> versions;
		for (int step = 0; step < 2000; ++step) {
			auto l = rng() % (pattern.size() + 1), r = rng() % (pattern.size() + 1);
			if (l > r) std::swap(l, r);
			char c = char(rng() % (alphabet + (alphabet < 256)));
			int op = rng() % 12;
			if (pattern.size() > 160) op = 2;
			if (op == 0) { matching.insert(l, c); pattern.insert(pattern.begin() + l, c); }
			if (op == 1 && l < pattern.size()) { matching.set(l, c); pattern[l] = c; }
			if (op == 2) { matching.erase(l, r); pattern.erase(l, r - l); }
			if (op == 3) {
				auto p = rng() % (pattern.size() + 1);
				matching.copy(l, r, p); pattern.insert(p, pattern.substr(l, r - l));
			}
			if (op == 4) {
				auto p = rng() % (pattern.size() - (r - l) + 1);
				matching.move(l, r, p);
				auto middle = pattern.substr(l, r - l); pattern.erase(l, r - l); pattern.insert(p, middle);
			}
			if (op == 5) {
				auto input = text.substr(rng() % (text.size() + 1), rng() % 40);
				matching.insert(l, input); pattern.insert(l, input);
			}
			if (op == 6) { pattern = text.substr(rng() % (text.size() + 1), rng() % 40); matching.assign(pattern); }
			if (op == 7) { versions.emplace_back(matching, pattern); if (versions.size() > 8) versions.erase(versions.begin()); }
			if (op == 8 && !versions.empty()) { auto &version = versions[rng() % versions.size()]; matching = version.first; pattern = version.second; }
			if (op == 9) { matching.compact(); }
			if (op == 10 && l < pattern.size()) { matching.erase(l); pattern.erase(l, 1); }
			if (op == 11 && rng() % 10 == 0) { matching.clear(); pattern.clear(); }
			check(matching, pattern);
			if (step % 50 == 0) for (auto &version : versions) check(version.first, version.second);
		}
	}
}

void limits() {
	DynamicPatternMatching matching("abc", "z");
	for (int i = 0; i < 63; ++i) matching.copy(0, matching.size(), matching.size());
	assert(matching.size() == (std::uint64_t(1) << 63));
	matching.copy(1, matching.size(), 0);
	assert(matching.size() == std::numeric_limits<std::uint64_t>::max());
	assert(matching[0] == 'z' && matching[matching.size() - 1] == 'z');
	auto snapshot = matching;
	auto replaced = snapshot;
	const auto middle = replaced.size() / 2;
	replaced.set(0, char(0));
	replaced.set(middle, char(255));
	replaced.set(replaced.size() - 1, 'a');
	assert(replaced.size() == snapshot.size() && replaced[0] == char(0) && replaced[middle] == char(255) && replaced[replaced.size() - 1] == 'a');
	assert(snapshot[0] == 'z' && snapshot[middle] == 'z' && snapshot[snapshot.size() - 1] == 'z');
	replaced.erase(middle + 1, replaced.size() - 1);
	replaced.erase(1, middle);
	check(replaced, std::string({char(0), char(255), 'a'}));
	matching.move(0, 1000000000000000000ULL, matching.size() - 1000000000000000000ULL);
	matching.erase(1, matching.size() - 1);
	check(matching, "zz");
	snapshot.compact();
	assert(snapshot.storage_nodes() < 10000);
	snapshot.erase(0, snapshot.size()); check(snapshot, "");
	matching.build("banana", "ana"); check(matching, "ana");
	auto moved = std::move(matching); check(moved, "ana"); check(matching, "");
	matching = std::move(moved); check(matching, "ana"); check(moved, "");
	matching.swap(moved); check(moved, "ana"); check(matching, "");
	std::string bytes;
	for (int i = 0; i < 256; ++i) bytes += char(i);
	matching.build(bytes, bytes); check(matching, bytes);
	matching.erase(10, 250); check(matching, bytes.substr(0, 10) + bytes.substr(250));
	matching.insert(10, std::string_view(bytes).substr(10, 240)); check(matching, bytes);
	DynamicPatternMatching empty;
	empty.insert(0, bytes); check(empty, bytes);
	empty.erase(0, 256); check(empty, "");
	DynamicPatternMatching repeated(std::string(200000, 'a'), std::string(100000, 'a'));
	assert(repeated.count() == 100001);
	for (int i = 0; i < 5000; ++i) {
		repeated.insert(50000, 'b'); assert(repeated.count() == 0);
		repeated.erase(50000); assert(repeated.count() == 100001);
	}
	repeated.compact(); assert(repeated.storage_nodes() == 1);
}

void byte_sequences() {
	std::vector<char> text{char(0), char(255), 'a', char(0), char(255)};
	std::array<char, 2> pattern{char(0), char(255)};
	DynamicPatternMatching matching(text, pattern);
	check(matching, std::string(pattern.data(), pattern.size()));
	matching.assign(std::span<const char>(pattern));
	check(matching, std::string(pattern.data(), pattern.size()));
	matching.insert(1, std::span<char>(text).subspan(1, 2));
	check(matching, std::string({char(0), char(255), 'a', char(255)}));
	matching.build(text, "a"); check(matching, "a");
	matching.build("a", pattern); check(matching, std::string(pattern.data(), pattern.size()));
	matching.build(std::span<char>(text), std::span<const char>(pattern));
	check(matching, std::string(pattern.data(), pattern.size()));
	DynamicPatternMatching left(text, "a"), right("a", pattern), empty(std::array<char, 0>{});
	check(left, "a"); check(right, std::string(pattern.data(), pattern.size())); check(empty, "");
}

template <class T>
void check_integer(const BasicDynamicPatternMatching<T> &matching, const std::vector<T> &pattern) {
	assert(matching.size() == pattern.size() && matching.empty() == pattern.empty());
	assert(matching.str() == pattern);
	std::vector<int> expected;
	auto text = matching.text();
	for (std::size_t i = 0; i <= text.size(); ++i)
		if (pattern.size() <= text.size() - i && std::equal(pattern.begin(), pattern.end(), text.begin() + i)) expected.push_back(int(i));
	auto actual = matching.occurrences();
	assert(matching.count() == int(expected.size()));
	auto [l, r] = matching.occurrence_range();
	assert(r - l == matching.count());
	for (int i = 0; i < matching.count(); ++i) {
		assert(matching.occurrence(i) == actual[i]);
		assert(actual[i] == matching.suffix_array()[l + i]);
	}
	std::sort(actual.begin(), actual.end());
	assert(actual == expected);
	for (std::size_t i = 0; i < pattern.size(); ++i) assert(matching[i] == pattern[i]);
}

template <class T>
void integer_sequences() {
	using Matching = BasicDynamicPatternMatching<T>;
	std::mt19937_64 rng(129817240);
	std::vector<T> alphabet{std::numeric_limits<T>::min(), std::numeric_limits<T>::max(), T(0), T(1), T(257), T(-1)};
	for (int i = 0; i < 400; ++i) alphabet.push_back(T(rng()));
	std::array<T, 3> fixed{alphabet[0], alphabet[1], alphabet[2]};
	Matching from_array(fixed, std::span<T, 3>(fixed));
	check_integer(from_array, std::vector<T>(fixed.begin(), fixed.end()));
	from_array.assign(std::span<const T, 3>(fixed));
	check_integer(from_array, std::vector<T>(fixed.begin(), fixed.end()));
	for (int trial = 0; trial < 35; ++trial) {
		std::vector<T> text(rng() % 80);
		for (T &x : text) x = alphabet[rng() % (trial % 2 ? 5 : alphabet.size())];
		Matching matching(text);
		std::vector<T> pattern;
		std::vector<std::pair<Matching, std::vector<T>>> saved;
		for (int step = 0; step < 600; ++step) {
			std::size_t l = rng() % (pattern.size() + 1), r = rng() % (pattern.size() + 1);
			if (l > r) std::swap(l, r);
			T c = alphabet[rng() % alphabet.size()];
			int op = pattern.size() > 100 ? 2 : rng() % 12;
			if (op == 0) { matching.insert(l, c); pattern.insert(pattern.begin() + l, c); }
			if (op == 1 && l < pattern.size()) { matching.set(l, c); pattern[l] = c; }
			if (op == 2) { matching.erase(l, r); pattern.erase(pattern.begin() + l, pattern.begin() + r); }
			if (op == 3) {
				std::size_t p = rng() % (pattern.size() + 1);
				std::vector<T> middle(pattern.begin() + l, pattern.begin() + r);
				matching.copy(l, r, p); pattern.insert(pattern.begin() + p, middle.begin(), middle.end());
			}
			if (op == 4) {
				std::size_t p = rng() % (pattern.size() - (r - l) + 1);
				std::vector<T> middle(pattern.begin() + l, pattern.begin() + r);
				matching.move(l, r, p);
				pattern.erase(pattern.begin() + l, pattern.begin() + r);
				pattern.insert(pattern.begin() + p, middle.begin(), middle.end());
			}
			if (op == 5) {
				std::size_t p = rng() % (text.size() + 1), length = rng() % (text.size() - p + 1);
				auto input = std::span<const T>(text).subspan(p, length);
				matching.insert(l, input); pattern.insert(pattern.begin() + l, input.begin(), input.end());
			}
			if (op == 6) {
				std::size_t p = rng() % (text.size() + 1), length = rng() % (text.size() - p + 1);
				pattern.assign(text.begin() + p, text.begin() + p + length); matching.assign(pattern);
			}
			if (op == 7) { saved.emplace_back(matching, pattern); if (saved.size() > 5) saved.erase(saved.begin()); }
			if (op == 8 && !saved.empty()) { auto &version = saved[rng() % saved.size()]; matching = version.first; pattern = version.second; }
			if (op == 9) matching.compact();
			if (op == 10 && l < pattern.size()) { matching.erase(l); pattern.erase(pattern.begin() + l); }
			if (op == 11 && rng() % 5 == 0) { matching.clear(); pattern.clear(); }
			check_integer(matching, pattern);
			if (step % 100 == 0) for (const auto &version : saved) check_integer(version.first, version.second);
		}
		Matching moved(std::move(matching));
		check_integer(moved, pattern); check_integer(matching, std::vector<T>{});
		matching = std::move(moved);
		check_integer(matching, pattern); check_integer(moved, std::vector<T>{});
		matching.swap(moved);
		check_integer(moved, pattern); check_integer(matching, std::vector<T>{});
		matching.build(alphabet, alphabet);
		check_integer(matching, alphabet);
	}
	std::vector<T> one{alphabet[0]}, absent{T(1234567)};
	Matching huge(one, absent);
	for (int i = 0; i < 63; ++i) huge.copy(0, huge.size(), huge.size());
	huge.copy(1, huge.size(), 0);
	auto max = std::numeric_limits<std::uint64_t>::max();
	assert(huge.size() == max && huge[0] == absent[0] && huge[max - 1] == absent[0]);
	auto saved = huge;
	huge.set(max / 2, alphabet[1]);
	assert(huge[max / 2] == alphabet[1] && saved[max / 2] == absent[0]);
	huge.erase(max / 2 + 1, max);
	huge.erase(0, max / 2);
	check_integer(huge, std::vector<T>{alphabet[1]});
	saved.compact();
	assert(saved[0] == absent[0] && saved[max - 1] == absent[0]);
}

int main() {
	ranges(); exhaustive(); randomized(); limits();
	byte_sequences();
	integer_sequences<std::int64_t>();
	integer_sequences<std::uint64_t>();
	integer_sequences<int>();
	std::cout << "Dynamic pattern matching passed\n";
}
