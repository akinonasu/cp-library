#ifndef SQUARE_MATRIX_VIEW_HPP
#define SQUARE_MATRIX_VIEW_HPP

#include "compiler_features.hpp"
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace mint_detail { struct Mint; }

namespace matrix_detail {
template <class T>
struct LinearCombination {
	T x, y;
	LinearCombination(T a, T b) : x(a), y(b) {
		if constexpr (std::is_same_v<T, mint_detail::Mint>) {
			if (x.v >= T::mod()) x.v -= T::mod();
			if (y.v >= T::mod()) y.v -= T::mod();
		}
	}
	T operator()(T a, T b) const {
		if constexpr (std::is_same_v<T, mint_detail::Mint>)
			return T::word(T::reduce(std::uint64_t(x.v) * a.v + std::uint64_t(y.v) * b.v));
		else return x * a + y * b;
	}
};

template <class M>
using entry_type = std::remove_cvref_t<decltype(std::declval<const M &>()[0][0])>;

template <class M>
int square_order(const M &a) {
	if constexpr (requires { a.rows(); a.cols(); }) {
		assert(a.rows() == a.cols());
		return a.rows();
	} else {
		assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
#ifndef NDEBUG
		for (const auto &row : a) assert(row.size() == a.size());
#endif
		return int(a.size());
	}
}
}

#endif
