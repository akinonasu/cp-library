---
title: 区間集合・区間マップの共通木
documentation_of: //components/interval_tree.hpp
library_category: components/data_structure
---

[Interval Set](interval_set.md) と [Interval Map](interval_map.md) が使う内部部品です。左端をキーにして重ならない非空の半開区間を保持します。`T` は座標型、`Size` は長さの型です。`TrackContinuity` が `true` なら `Mapped::right` が右端、`false` なら `Mapped` 自体が右端です。全区間の長さの合計は `Size` に収めます。

保持する区間数を $$n$$、削除する区間数を $$k$$ とします。

| 操作 | 内容・返り値 | 時間 |
| --- | --- | --- |
| `covered_count(l,r)` | 半開区間内の被覆長を `Size` で返す | $$O(\log n)$$ |
| `covers(l,r)` | 半開区間全体が被覆されていれば `true`。`TrackContinuity` が `true` の場合に利用できる | $$O(\log n)$$ |
| `covered_size()` | 全体の被覆長を `Size` で返す | $$O(1)$$ |
| `lower_bound(key)` / `upper_bound(key)` | 左端が `key` 以上／`key` より大きい最初の区間のイテレータ | $$O(\log n)$$ |
| `emplace_hint(hint,key,mapped)` / `resize_right(it,right)` / `cut(it,l,r)` | `hint` の直前に区間を挿入／右端を変更／区間内部の半開区間 `[l,r)` を取り除き、右側の区間のイテレータを返す。`cut` は `l==r` なら区間を分割する | $$O(\log n)$$ |
| `erase(first,last)` / `replace(first,last,key,mapped)` | イテレータ範囲 `[first,last)` を削除／同じ位置を新たな一区間で置き換え、そのイテレータを返す | $$O(\log n+k)$$ |
| `replace(first,last,entries)` | 範囲を左端の昇順で渡した最大3区間に置き換える。`entries` は `(左端, Mapped)` の省略可能な組を3個持つ配列 | $$O(\log n+k)$$ |
| `assign_sorted(first,last)` | 左端の昇順に並んだ区間列で置き換える。入力の区間数を $$m$$ とする | $$O(n+m)$$ |
| `begin()` / `end()` / `rbegin()` / `rend()` | 読み取り専用の双方向イテレータ | $$O(1)$$ |
| `size()` / `empty()` / `swap(other)` | 保持区間数／空判定／交換 | $$O(1)$$ |
| `clear()` | 全区間を削除 | $$O(n)$$ |

空区間の `covered_count` は 0、`covers` は `true` です。変更後も左端が重複せず、区間同士が重ならないことが必要です。`erase(it)` は一区間を削除する overload です。`length(l,r)` は `Size` で区間の長さを計算します。

保持空間は $$O(n)$$、木を辿る操作の追加空間は高々 $$O(\log n)$$ です。比較・演算・コピーを定数時間とします。
