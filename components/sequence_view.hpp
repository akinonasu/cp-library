#ifndef SEQUENCE_VIEW_HPP
#define SEQUENCE_VIEW_HPP

#include <cstddef>
#include <functional>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

namespace sequence_view_detail {
template<class R>
concept CharSequence = requires(const R &s) { std::span<const char>(s); } && !std::is_convertible_v<const R &, std::string_view>;

inline std::string_view char_view(std::string_view s) { return s; }

template<CharSequence R>
std::string_view char_view(const R &s) {
	std::span<const char> view(s);
	return {view.data(), view.size()};
}

template<class View, class Push>
void append_with_prefix(View s, const std::vector<int> &prefix, Push push) {
	if constexpr (std::is_same_v<typename View::value_type, int>) {
		std::less<const int *> less;
		if (!s.empty() && !prefix.empty() && !less(s.data(), prefix.data()) && less(s.data(), prefix.data() + prefix.size())) {
			std::size_t start = s.data() - prefix.data(), end = start + s.size();
			for (std::size_t i = start; i < end; ++i) push(prefix[i]);
			return;
		}
	}
	for (auto c : s) push(c);
}
}

#endif
