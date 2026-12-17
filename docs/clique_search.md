---
title: クリークと独立集合の分枝限定法
documentation_of: //components/clique_search.hpp
library_category: components/graph
---

[最大クリーク](maximum_clique.md)と[最大独立集合](maximum_independent_set.md)の内部部品です。

`clique_search_detail::solve(n, edges, independent)` は、`independent` が `true` なら最大独立集合、`false` なら最大クリークの1つを `std::vector<int>` で返します。返す頂点番号は昇順です。既定引数はありません。

`n` は `0 <= n < INT_MAX` の `int`、`edges` は `std::span<const std::pair<int,int>>`、`independent` は `bool` です。頂点は `[0,n)` の整数で、無向辺は `INT_MAX / 2` 本以下とします。自己辺は不可で、同じ辺の重複は許します。頂点数 0 なら空配列を返します。

候補集合をビット列で管理し、貪欲彩色の各色から高々 1 頂点しか選べないことを利用して分枝を減らします。

頂点数を $$n$$、入力辺数を $$m$$ とします。64 頂点以下では候補集合が 1 語に収まり、最悪 $$O(m+n2^n)$$ 時間、返り値を含む追加空間は $$O(n)$$ です。

65 頂点以上での最悪時間と返り値を含む追加空間は次の通りです。各行の $$b$$ は二部グラフでない分割単位の最大頂点数で、該当しない場合は 0 とします。$$e$$ は二部グラフの連結成分に属する重複を除いた辺数です。

| 操作 | 分割単位 | 最悪時間 | 追加空間 |
| --- | --- | --- | --- |
| 最大クリーク | 点双連結成分 | $$O(m+n b 2^b+n)$$ | $$O(n+m+b^2)$$ |
| 最大独立集合 | 連結成分 | $$O(m+n b 2^b+n+e\sqrt{n})$$ | $$O(n+m+b^2)$$ |

グラフ全体が森林ならどちらも $$O(n+m)$$ 時間です。呼び出し間で保持する表はありません。
