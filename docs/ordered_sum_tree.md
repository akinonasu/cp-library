---
title: 個数と座標和を持つ平衡二分探索木
documentation_of: //components/ordered_sum_tree.hpp
library_category: components/data_structure
---

[Slope Trick](slope_trick.md) が整数の折れ点を保持する内部部品です。`ordered_sum_detail::Tree<T, Acc, Compare>` の `T` は整数の座標型、`Acc` は `uint64_t` または `__uint128_t` です。和は `Acc` の幅で折り返します。`Compare` は既定構築可能な比較関数で、`std::less<T>` なら大きい座標から、`std::greater<T>` なら小さい座標から並びます。重複はそれぞれ数えます。

要素数を $$n$$、確保容量を $$C$$ とします。比較・コールバックは定数時間を仮定します。

| 操作 | 内容・返り値 | 時間 |
| --- | --- | --- |
| `Tree()` / `size()` / `empty()` | 空で初期化／要素数を `std::size_t` で返す／空かを `bool` で返す | $$O(1)$$ |
| `push(x)` | 座標 `x` を挿入 | 償却 $$O(\log n)$$ |
| `top()` / `replace_top(x)` | 先頭座標を `T` で返す／先頭を `x` に置き換え、元の座標を `T` で返す。どちらも非空であること | 取得 $$O(1)$$、置換 $$O(\log n)$$ |
| `prefix(take)` | 先頭から `take(x)` が真となる要素の個数と和を `std::pair<std::size_t, Acc>` で返す。真の要素は並び順の先頭にまとまること。該当なしなら両方 0 | $$O(\log n)$$ |
| `for_each(visit)` | 各座標を順不同で `visit` に渡す | $$O(n)$$ |
| `reserve(count)` / `clear()` / `swap(other)` | 容量を予約／容量を残して空にする／内容と容量を交換 | 予約の再確保時 $$O(n)$$、それ以外は $$O(1)$$ |

保持空間は $$O(C)$$ です。コピーは $$O(n)$$ 時間・追加空間です。挿入・予約で領域を再確保するときは $$O(n)$$ の追加空間を使います。それ以外の操作の追加空間は固定幅整数の添字を使うため $$O(1)$$ です。空または 1 要素の場合の検索・置換は定数時間です。
