#ifndef CP_LIBRARY_INTEGER_PROGRAMMING_MODEL_HPP
#define CP_LIBRARY_INTEGER_PROGRAMMING_MODEL_HPP

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace integer_programming_detail {

using Int = std::int64_t;
using Wide = __int128_t;
using Term = std::pair<int, Wide>;

struct Row {
	std::vector<Term> terms;
	Wide rhs;
};

struct Model {
	std::vector<Int> lower, upper;
	std::vector<Wide> cost;
	std::vector<Row> rows;
};

struct Result {
	Wide value;
	std::vector<Int> x;
};

}

#endif
