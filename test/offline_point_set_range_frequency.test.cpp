#define PROBLEM "https://judge.yosupo.jp/problem/point_set_range_frequency"
#include "data_structure/offline_range_frequency.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	std::vector<std::uint32_t> a(n);
	read_unsigned(input, a);
	OfflineRangeFrequency queries(a);
	queries.reserve(q);
	std::vector<std::uint32_t> words(3 * std::size_t(q));
	std::size_t used = 0;
	while (q) {
		const auto count = 3 * std::size_t(q);
		read_unsigned(input, std::span(words).subspan(used, count - used));
		std::size_t i = 0;
		while (i + 3 <= count) {
			const auto type = words[i++], l = words[i++], r = words[i++];
			if (type == 0) queries.set(l, r);
			else {
				std::uint32_t x = 0;
				if (i < count) x = words[i++];
				else input.read(x);
				queries.add_query(l, r, x);
			}
			--q;
		}
		used = count - i;
		std::copy_n(words.data() + i, used, words.data());
	}
	const auto answers = queries.solve();
	write_unsigned_records<1>(output, answers.size(), [&](std::size_t i) {
		return std::array{answers[i]};
	});
}
