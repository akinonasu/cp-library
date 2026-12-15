---
title: クリークと独立集合の分枝限定法
documentation_of: //components/clique_search.hpp
library_category: components/graph
---

[最大クリーク](maximum_clique.md)と[最大独立集合](maximum_independent_set.md)の内部部品です。

`clique_search_detail::solve(n, edges, independent)` は、`independent` が `true` なら最大独立集合、`false` なら最大クリークの1つを `std::vector<int>` で返します。返す頂点番号は昇順です。既定引数はありません。

`n` は `0 <= n < INT_MAX` の `int`、`edges` は `std::span<const std::pair<int,int>>`、`independent` は `bool` です。頂点は `[0,n)` の整数で、無向辺は `INT_MAX / 2` 本以下とします。自己辺は不可で、同じ辺の重複は許します。頂点数 0 なら空配列を返します。

頂点数を $$n$$、入力辺数を $$m$$ とします。候補集合をビット列で管理し、貪欲彩色の各色から高々1頂点しか選べないことを利用して分枝を減らします。探索する部分集合は高々 $$2^n$$ 個で、最悪時間は $$O(m+n^2 2^n)$$、追加空間は返り値を含めて $$O(m+n^2)$$ です。64 頂点以下では最悪 $$O(m+n2^n)$$ 時間・$$O(n)$$ 追加空間です。
