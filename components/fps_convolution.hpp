#ifndef CP_COMPONENTS_FPS_CONVOLUTION_HPP
#define CP_COMPONENTS_FPS_CONVOLUTION_HPP
#include "fps_blocked.hpp"
#include "fps_output.hpp"
#include "fps_convolution_unbalanced.hpp"
#include "fps_convolution_constant.hpp"
#include <algorithm>
#include <bit>
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>
#if CP_GCC_LINUX64
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace fps_detail::multiply_detail {
namespace ntt {
namespace kernels = blocked_ntt::kernels;
namespace detail = blocked_ntt::detail;
class Convolution {
	size_t n_, m_, len_;
	blocked_poly::Arena arena_;
	blocked_poly::Transform transform_;
	Word *a_, *b_;
public:
	static int log_length(size_t n, size_t m) {
		if (n == 0 || m == 0 || n > (1u << 23) || m > (1u << 23) || n + m - 1 > (1u << 23)) std::abort();
		return std::max(6, int(std::bit_width(n + m - 2)));
	}

	Convolution(size_t n, size_t m, Word* borrowed = nullptr)
		: Convolution(n, m, borrowed, log_length(n, m)) {}
	Convolution(size_t n, size_t m, Word* borrowed, int lg, bool square = false)
		: n_(n), m_(m), len_(size_t(1) << lg),
		  arena_(blocked_poly::Transform::words(lg) + (borrowed ? 0 : blocked_poly::Arena::footprint(len_)) + (square ? 0 : blocked_poly::Arena::footprint(len_))),
		  transform_(arena_, lg), a_(borrowed ? borrowed : arena_.take(len_).data()), b_(square ? a_ : arena_.take(len_).data()) {
		assert(n && m && std::max(n, m) <= len_ && lg <= 23);
	}
	void bind_output(Word* out) { a_ = out; }
	size_t length() const { return len_; }
	Word* a() { return a_; }
	Word* b() { return b_; }
	const Word* multiply(bool square = false) { return multiply_words(square, false); }
	const Word* multiply_residues() { return multiply_words(false, true); }
	void multiply(std::span<const mint> a, std::span<const mint> b, blocked_poly::Half output) {
		blocked_poly::detail::mint_forward(transform_, b, Words(b_, len_));
		finish(blocked_poly::detail::MintSource(a), a.data() == b.data() && a.size() == b.size(), output);
	}
private:
	const Word* multiply_words(bool square, bool residues) {
		transform_.forward(ConstWords(b_, m_), 0, Words(b_, len_));
		return finish(blocked_poly::detail::Source(a_, n_, 0), square, blocked_poly::Half::kBoth, residues);
	}
	template <class Input>
	const Word* finish(const Input& left, bool square, blocked_poly::Half output, bool residues = false) {
		using namespace blocked_poly::detail;
		const Word* roots = transform_.roots();
		const Word* inverse = transform_.inverse_roots();
		const ProductBottom product{roots, inverse, b_};
		const Word scale = kInverseScales[residues][std::countr_zero(len_)];
		const Words out(a_, len_);
		if (square) transform_with(out, left, InverseProductBottom{product, b_}, roots, inverse, scale, output);
		else transform_with(out, left, product, roots, inverse, scale, output);
		return a_;
	}
};
}
using Product = ntt::Convolution;
inline bool can_shorten(size_t n, size_t m, size_t half) {
	return half >= 64 && n + m - 1 <= half + half / 4 && std::max(n, m) <= half;
}

template <class Plan>
inline std::vector<mint> cyclic_prefix(std::span<const mint> a, std::span<const mint> b, size_t len,
		size_t count, size_t capacity) {
	constexpr size_t alignment = 32;
	const size_t words = len + 16 + alignment / sizeof(mint) - 1;
	std::vector<mint> result;
	prepare_fps_output(result, std::max(words, capacity));
	result.resize(words);
	const auto address = reinterpret_cast<std::uintptr_t>(result.data());
	const size_t offset = (-address & (alignment - 1)) / sizeof(mint);
	mint* const to = result.data() + offset;
	const bool square = a.data() == b.data() && a.size() == b.size();
	const bool lower = count <= len / 2;
	static thread_local std::optional<Plan> cached;
	std::optional<Plan> local;
	auto& plan = !square && !lower && len <= (1u << 20) ? cached : local;
	auto* out = reinterpret_cast<Word*>(to);
	if (!plan || plan->length() != len) plan.emplace(a.size(), b.size(), out, std::countr_zero(len), square);
	plan->bind_output(out);
	plan->multiply(a, b, lower ? blocked_poly::Half::kLower : blocked_poly::Half::kBoth);
	plan->bind_output(nullptr);
	if (offset) std::memmove(static_cast<void*>(result.data()), to, count * sizeof(mint));
	result.resize(count);
	return result;
}

template <class Plan>
inline std::vector<mint> run_borrowed_as(std::span<const mint> a, std::span<const mint> b) {
	const size_t padded = size_t(1) << Plan::log_length(a.size(), b.size());
	const size_t size = a.size() + b.size() - 1, len = padded / 2;
	if (!can_shorten(a.size(), b.size(), len))
		return cyclic_prefix<Plan>(a, b, padded, size, size);
	const size_t excess = size - len;
	auto result = cyclic_prefix<Plan>(a, b, len, len, size);
	result.resize(size);
	std::vector<mint> prefix;
	if (excess * std::uint64_t(excess) > len)
		prefix = cyclic_prefix<Plan>(a.first(excess), b.first(excess), std::max<size_t>(64, std::bit_ceil(2 * excess - 1)), excess, excess);
	else {
		prefix.resize(excess);
		for (size_t i = 0; i < excess; ++i)
			for (size_t j = 0; j <= i; ++j) prefix[i] += a[j] * b[i - j];
	}
	for (size_t i = 0; i < excess; ++i) {
		result[len + i] = mint::word(blocked_poly::mint_scalar(result[i] - prefix[i]));
		result[i] = mint::word(blocked_poly::mint_scalar(prefix[i]));
	}
	return result;
}

inline std::vector<mint> multiply(const std::vector<mint>& a, const std::vector<mint>& b) {
	assert(!a.empty() && !b.empty() && a.size() + b.size() - 1 <= (1 << 23));
	if (constant::fits(a, b)) return constant::multiply(a, b);
	const size_t size = a.size() + b.size() - 1;
	size_t shift = 0;
	auto trim = [&](std::span<const mint> x) {
		while (!x.empty() && x.back() == 0) x = x.first(x.size() - 1);
		while (!x.empty() && x.front() == 0) x = x.subspan(1), ++shift;
		return x;
	};
	auto x = trim(a), y = trim(b);
	if (x.empty() || y.empty()) return std::vector<mint>(size);
	auto result = unbalanced::fits(x.size(), y.size()) ? unbalanced::multiply(x, y) : run_borrowed_as<Product>(x, y);
	if (shift) result.insert(result.begin(), shift, mint(0));
	result.resize(size);
	return result;
}
}
#pragma GCC pop_options
#endif
#endif
