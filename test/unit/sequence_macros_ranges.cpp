#include <algorithm>
#include <iterator>
#include <vector>
#define CP_ALL_SELECT(first, ...) first
#define CP_ALL_RANGE(a) std::begin(a), std::end(a)
#define all(...) CP_ALL_SELECT(__VA_OPT__(CP_ALL_RANGE,) all)(__VA_ARGS__)
#include "sequence/lis.hpp"
#include "sequence/inversion_count.hpp"
#include "sequence/run_length_encoding.hpp"
#include "tree/cartesian_tree.hpp"
#include "string/concatenation_order.hpp"
#include "data_structure/range_lis_query.hpp"
#include "data_structure/static_range_inversions.hpp"
#include "convolution/multivariate_convolution.hpp"

int main() {
	std::vector<int> values{3, 1, 2};
	assert(lis_length(values) == 2);
	assert(inversion_count(values) == 2);
	assert(cartesian_tree(values).root == 1);
	std::sort(all(values));
	assert((values == std::vector<int>{1, 2, 3}));
	assert(run_length_encode(std::views::iota(0, 3)).size() == 3);
}
