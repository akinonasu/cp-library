#ifndef BIPARTITE_MATCHING_HPP
#define BIPARTITE_MATCHING_HPP

#include "../components/bipartite_matching_core.hpp"
#include "../components/radix_sort.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>

class BipartiteMatching {
public:
	struct VertexSet { std::vector<int> left, right; };
	enum class EdgeStatus : unsigned char { never, optional, forced };

private:
	int l_, r_, size_ = 0;
	bool dirty_ = false;
	std::vector<std::pair<int, int>> input_;
	std::vector<int> left_, right_;
	std::optional<bipartite_matching_detail::Analysis> analysis_;
	auto& analysis() {
		build();
		if (!analysis_) analysis_.emplace(l_, r_, input_, left_, right_);
		return *analysis_;
	}
	template<bool left_selected, bool right_selected>
	VertexSet select_vertices(const std::vector<unsigned char>& mask) const {
		VertexSet result;
		for (int u = 0; u < l_; ++u) if (bool(mask[u]) == left_selected) result.left.push_back(u);
		for (int v = 0; v < r_; ++v) if (bool(mask[l_ + v]) == right_selected) result.right.push_back(v);
		return result;
	}

	static std::vector<int> all_vertices(int n) {
		std::vector<int> result(n);
		std::iota(result.begin(), result.end(), 0);
		return result;
	}
	std::vector<int> sparse_edge_ids() const {
		std::vector<int> result;
		result.reserve(size_);
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			if (left_[u] == v) result.push_back(i);
		}
		auto key = [&](int i) { return unsigned(input_[i].first); };
		stable_radix_sort(result, key);
		result.erase(std::unique(result.begin(), result.end(), [&](int i, int j) { return key(i) == key(j); }), result.end());
		return result;
	}
	std::vector<std::pair<int, int>> sparse_edges() const {
		std::vector<std::pair<int, int>> result;
		result.reserve(size_);
		if (edge_count() < r_) {
			for (int id : sparse_edge_ids()) result.push_back(input_[id]);
		} else {
			for (int v = 0; v < r_; ++v) if (right_[v] >= 0) result.emplace_back(right_[v], v);
			stable_radix_sort(result, [](const auto& edge) { return unsigned(edge.first); });
		}
		return result;
	}

public:
	explicit BipartiteMatching(int l, int r) : l_(l), r_(r), left_(l, -1), right_(r, -1) {
		assert(l >= 0 && r >= 0 && std::int64_t(l) + r < std::numeric_limits<int>::max());
	}
	int left_size() const { return l_; }
	int right_size() const { return r_; }
	int edge_count() const { return int(input_.size()); }
	void reserve(std::size_t m) { assert(m <= std::size_t(std::numeric_limits<int>::max())); input_.reserve(m); }
	int add_edge(int u, int v) {
		assert(0 <= u && u < l_ && 0 <= v && v < r_ && input_.size() < std::size_t(std::numeric_limits<int>::max()));
		int id = edge_count();
		input_.emplace_back(u, v);
		if (left_[u] < 0 && right_[v] < 0) left_[u] = v, right_[v] = u, ++size_;
		dirty_ = true;
		analysis_.reset();
		return id;
	}
	std::pair<int, int> get_edge(int id) const { assert(0 <= id && id < edge_count()); return input_[id]; }
	int build() {
		if (!dirty_) return size_;
		if (size_ < edge_count() && size_ < std::min(l_, r_)) {
			bool transpose = l_ > r_;
			bipartite_matching_detail::CSR graph(transpose ? r_ : l_, input_, transpose);
			size_ += bipartite_matching_detail::augment(graph, transpose ? right_ : left_, transpose ? left_ : right_);
		}
		dirty_ = false;
		return size_;
	}
	int matching_size() { return build(); }
	std::vector<std::pair<int, int>> maximum_matching() { return edges(); }
	const std::vector<int>& left_mates() { build(); return left_; }
	const std::vector<int>& right_mates() { build(); return right_; }
	bool covers_left() { return build() == l_; }
	bool covers_right() { return build() == r_; }
	std::optional<std::vector<std::pair<int, int>>> matching_covering(const VertexSet& required) const {
		if (required.left.empty() && required.right.empty()) return std::vector<std::pair<int, int>>{};
		bool covered = true;
		for (int u : required.left) { assert(0 <= u && u < l_); covered = covered && left_[u] >= 0; }
		for (int v : required.right) { assert(0 <= v && v < r_); covered = covered && right_[v] >= 0; }
		if (covered) {
			const std::size_t count = required.left.size() + required.right.size();
			if (count <= std::size_t(l_) / 16) {
				std::vector<int> ids;
				ids.reserve(count);
				ids.insert(ids.end(), required.left.begin(), required.left.end());
				for (int v : required.right) ids.push_back(right_[v]);
				stable_radix_sort(ids, [](int u) { return unsigned(u); });
				ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
				std::vector<std::pair<int, int>> result;
				result.reserve(ids.size());
				for (int u : ids) result.emplace_back(u, left_[u]);
				return result;
			}
			std::vector<unsigned char> selected(l_);
			for (int u : required.left) selected[u] = 1;
			for (int v : required.right) selected[right_[v]] = 1;
			std::vector<std::pair<int, int>> result(std::min(std::size_t(size_), count));
			std::size_t i = 0;
			for (int u = 0; u < l_ && i < result.size(); ++u) {
				result[i] = {u, left_[u]};
				i += selected[u];
			}
			result.resize(i);
			return result;
		}
		return bipartite_matching_detail::matching_covering(l_, r_, input_, required.left, required.right);
	}
	std::vector<std::pair<int, int>> edges() {
		build();
		if (!size_) return {};
		if (std::min(r_, edge_count()) <= l_ / 32) return sparse_edges();
		std::vector<std::pair<int, int>> result;
		if (size_ < l_) {
			result.resize(size_);
			for (int u = 0, i = 0; i < size_; ++u) {
				result[i] = {u, left_[u]};
				i += left_[u] >= 0;
			}
		} else {
			result.reserve(size_);
			for (int u = 0; u < l_; ++u) result.emplace_back(u, left_[u]);
		}
		return result;
	}
	std::vector<int> matching_edge_ids() {
		build();
		if (!size_) return {};
		if (edge_count() <= l_ / 32) return sparse_edge_ids();
		std::vector<int> ids(l_, -1), result;
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			if (left_[u] == v && ids[u] < 0) ids[u] = i;
		}
		if (size_ == l_) return ids;
		result.resize(size_);
		for (int u = 0, i = 0; i < size_; ++u) {
			result[i] = ids[u];
			i += ids[u] >= 0;
		}
		return result;
	}
	VertexSet minimum_vertex_cover() {
		if (!size_) return {};
		if (covers_left()) return {all_vertices(l_), {}};
		return select_vertices<false, true>(analysis().from_left);
	}
	VertexSet maximum_independent_set() {
		if (!size_) return {all_vertices(l_), all_vertices(r_)};
		if (covers_left()) return {{}, all_vertices(r_)};
		return select_vertices<true, false>(analysis().from_left);
	}
	std::optional<std::vector<int>> minimum_edge_cover() {
		build();
		if (edge_count() < l_ + r_ - size_) return std::nullopt;
		if (size_ == l_ && size_ == r_) return matching_edge_ids();
		std::vector<int> first_left(l_, -1), first_right(r_, -1);
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			if (first_left[u] < 0) first_left[u] = i;
			if (first_right[v] < 0) first_right[v] = i;
		}
		if (std::find(first_left.begin(), first_left.end(), -1) != first_left.end() ||
			std::find(first_right.begin(), first_right.end(), -1) != first_right.end()) return std::nullopt;
		auto result = matching_edge_ids();
		for (int u = 0; u < l_; ++u) if (left_[u] < 0) result.push_back(first_left[u]);
		for (int v = 0; v < r_; ++v) if (right_[v] < 0) result.push_back(first_right[v]);
		return result;
	}
	std::optional<VertexSet> hall_witness_left() {
		if (covers_left()) return std::nullopt;
		return select_vertices<true, true>(analysis().from_left);
	}
	std::optional<VertexSet> hall_witness_right() {
		if (covers_right()) return std::nullopt;
		return select_vertices<true, true>(analysis().to_right);
	}
	std::vector<EdgeStatus> edge_classification() {
		if (size_ == edge_count()) return std::vector<EdgeStatus>(size_, EdgeStatus::forced);
		auto& a = analysis();
		a.components();
		std::vector<EdgeStatus> result(edge_count());
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			bool flexible = a.from_left[u] || a.to_right[l_ + v] || a.component[u] == a.component[l_ + v];
			result[i] = flexible ? EdgeStatus::optional : a.matched_edge[u] == i ? EdgeStatus::forced : EdgeStatus::never;
		}
		return result;
	}
	void clear() {
		input_.clear();
		std::fill(left_.begin(), left_.end(), -1);
		std::fill(right_.begin(), right_.end(), -1);
		size_ = 0;
		dirty_ = false;
		analysis_.reset();
	}
};

#endif
