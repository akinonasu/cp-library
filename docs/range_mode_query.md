---
title: Range Mode Query（区間最頻値）
documentation_of: //data_structure/range_mode_query.hpp
library_category: data_structure/range_query
---

`RangeModeQuery<T, Compare = std::less<>>` は変更のない列を前計算し、指定した区間で最も多く現れる値とその出現回数を返します。問い合わせを事前に列挙する必要はありません。

```cpp
#include "lib/data_structure/range_mode_query.hpp"
#include <vector>

std::vector<int> a{4, 2, 4, 1, 4, 2};
RangeModeQuery modes(a);
auto [value, count] = modes.query(1, 5); // 4, 2
auto [i, freq] = modes.query_index(1, 5); // i は 2 または 4、freq は 2
```

列の長さを $$n$$ とします。添字は 0 始まりで、問い合わせは $$0\le l<r\le n$$ を満たす半開区間 $$[l,r)$$ に限ります。同率の最頻値が複数ある場合はそのうちの 1 つを返します。`query_index` はその値が区間内に現れる位置を 1 つ返します。最左位置の保証はありません。空列でも構築できますが、空区間には問い合わせできません。

`T` はコピー可能な型、`compare` は狭義弱順序を与える比較関数です。どちらの向きに比較しても false なら同じ値として数えます。要素の比較・コピー・破棄は定数時間とし、列の長さは `INT_MAX` 以下とします。構築後に元の列を変更しても結果は変わりません。

通常版・軽量版の計算量は共通です。再構築・全消去の直前の列の長さを $$m$$ とします。

| 操作 | 返り値・動作 | 最悪時間 | 追加空間 |
| --- | --- | --- | --- |
| `RangeModeQuery()` | 空列で構築 | $$O(1)$$ | $$O(1)$$ |
| `RangeModeQuery(const std::vector<T>& a, Compare compare = {})` | 列 `a` で構築 | $$O(n\sqrt n)$$ | $$O(n)$$ |
| `build(const std::vector<T>& a, Compare compare = {})` | `void`。列 `a` で再構築 | $$O(m+n\sqrt n)$$ | $$O(n)$$ |
| `query(int l, int r) const` | `std::pair<T, int>`。最頻値と出現回数 | $$O(\sqrt n)$$ | $$O(1)$$ |
| `query_index(int l, int r) const` | `std::pair<int, int>`。最頻値の位置と出現回数 | $$O(\sqrt n)$$ | $$O(1)$$ |
| `size() const` / `empty() const` | `int` の要素数 / `bool` の空判定 | $$O(1)$$ | $$O(1)$$ |
| `clear()` | `void`。列と前計算結果を破棄 | $$O(m)$$ | $$O(1)$$ |

[Faster range mode queries in linear space](https://github.com/iwiwi/algorithm-proofs/tree/main/09-Faster-range-mode-queries-in-linear-space) の出現位置リストと、頻度が初めて増える位置を使う方法を参考にしています。高頻度の値はブロック境界ごとに個数を保持します。

通常版・軽量版ともに、前計算は最悪 $$O(n\sqrt n)$$ 時間、問い合わせは最悪 $$O(\sqrt n)$$ 時間です。より詳しくは、列全体で $$t$$ 回を超えて出現する値が $$2t$$ 種類以下となる最小の非負整数を $$t$$ とすると、前計算は $$O(n\log n+nt)$$ 時間、問い合わせは $$O(t)$$ 時間です。前計算結果を含む使用空間は $$O(n)$$ で、共有表は不要です。
