---
title: 転倒数計算用の安定マージソート（補助部品）
documentation_of: //components/inversion_merge.hpp
library_category: components/util
---

列全体・静的区間の転倒数計算で使う補助部品です。比較には狭義弱順序を使います。

列長を $$n$$ とします。`inversion_detail::scan_monotone(n, less, equal)` は、添字で比較する `less(i,j)` を使い、単調非減少な最長接頭辞の長さと、列が単調非減少でなく単調非増加であるかを `std::pair<std::size_t,bool>` で返します。単調非増加の判定中、直前と同値の要素が見つかると `equal(i,previous)` にその添字と、連続する同値要素が直前に何個あるかを渡します。コールバックを定数時間とすると $$O(n)$$ 時間、追加空間は $$O(1)$$ です。

`inversion_detail::merge_sort<Count, CheapCompare>(current, buffer, prefix, less)` は長さ `INT_MAX` 以下の `current` を安定ソートします。`buffer` は同じ長さの別の作業領域、`prefix` は単調非減少な最長接頭辞の長さ、`less(x,y)` は要素を比較する関数です。`Count` が `true` なら転倒数を `std::int64_t` で返し、`false` なら 0 を返します。`CheapCompare` は安価な比較に線形探索を使う指定です。要素のコピーと比較を定数時間とすると、時間は $$O(n\log n)$$、作業領域は $$O(n)$$ です。
