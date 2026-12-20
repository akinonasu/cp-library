#include "data_structure/dynamic_li_chao_tree.hpp"
#include "data_structure/li_chao_tree.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <cassert>

template<bool Maximize>
void check() {
	using Integer = boost::multiprecision::cpp_int;
	constexpr int sign = Maximize ? -1 : 1;
	auto verify = [](auto tree) {
		assert(!tree.query(3));
		tree.add_segment(2, 5, sign * 3, sign * 2);
		assert(tree.query(3) == sign * 11);
		assert(!tree.query(5));
		tree.add_line(-sign, sign * 11);
		assert(tree.query(2) == sign * 8);
		assert(tree.query(3) == sign * 8);
		assert(tree.query(5) == sign * 6);
	};
	verify(LiChaoTree<int, Maximize, Integer>({2, 3, 5}));
	verify(DynamicLiChaoTree<int, Maximize, Integer>(0, 6));
}

int main() {
	check<false>();
	check<true>();
}
