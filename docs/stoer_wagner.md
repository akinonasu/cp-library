---
title: Stoer–Wagner（大域最小カット）
documentation_of: //graph/stoer_wagner.hpp
library_category: graph/connectivity
---

非負整数容量の無向グラフを空でない 2 集合に分け、集合間の辺の容量和を最小にします。大域最小カット値と、その値を達成する分割を 1 つ返します。

```cpp
#include "lib/graph/stoer_wagner.hpp"
#include <cassert>

int main() {
    StoerWagner<> g(4);
    g.add_edge(0, 1, 3);
    g.add_edge(0, 2, 2);
    g.add_edge(1, 2, 4);
    g.add_edge(2, 3, 1);
    auto [value, side] = g.solve();
    assert(value == 1);
    assert(side[0] == side[1] && side[1] == side[2]);
    assert(side[2] != side[3]);
}
```

`StoerWagner<Cap = std::int64_t>` の `Cap` は `bool` を除く 64 bit 以下の整数型です。各辺の容量を非負とします。最小カット値が `Cap` に収まらない場合は `solve()` が `std::overflow_error` を送出します。多重辺は容量を合算した場合と同じ値になります。自己ループと容量 0 の辺はカット値に影響しません。

頂点数を $$n$$、追加済みの辺数を $$m$$ とし、それぞれ `INT_MAX/2 - 1` 以下、`INT_MAX/2` 以下とします。頂点番号は `[0,n)`、辺 ID は追加順の `[0,m)` です。`Edge` は `int from, to` と `Cap cap` を持ちます。

正容量の辺による二重頂点連結成分のうち、頂点数が 3 以上で単一の閉路でない成分の集合を $$B$$ とし、成分 $$i$$ の頂点数と辺数を $$n_i,m_i$$ とします。

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `StoerWagner(n = 0)` | 辺のないグラフを作る | $$O(1)$$ |
| `size()` / `edge_count()` | 頂点数／辺数を `int` で返す | $$O(1)$$ |
| `reserve(k)` | `k` 本分の領域を予約。`0 <= k <= INT_MAX/2`。`void` | $$O(m)$$ |
| `add_edge(u, v, cap = 1)` | 辺を追加して ID を `int` で返す | 償却 $$O(1)$$ |
| `get_edge(id)` / `edges()` | 指定した `Edge` のコピー／全辺の `const std::vector<Edge>&` | $$O(1)$$ |
| `clear()` | 全辺を消去し、辺 ID を 0 から振り直す。`void` | $$O(m)$$ |
| `solve()` | 現在のグラフに対する `Result` を返す | $$\displaystyle O(n+m+\sum_{i\in B}\min(n_i^3,n_im_i\log n_i))$$ |
| `Result::value` / `Result::side[v]` | 大域最小カット値 `Cap`／頂点の所属 `bool` | $$O(1)$$ |

`side` は長さ $$n$$ の `std::vector<bool>` で、辺 `e` は `side[e.from] != side[e.to]` のときカットを横切ります。どちらを `true` とするか、最小の分割が複数あるときにどれを返すかは未指定です。非連結なら値は 0 で、正容量の辺による連結成分の 1 つを切り離します。頂点数が 0 または 1 の場合は値が 0、`side` は全要素が `false` です。`solve()` は繰り返し使えます。辺を変更しても取得済みの `Result` は変わりません。

疎な大きい成分ではヒープ、その他の成分では隣接行列を使います。非連結の場合や、橋、2 頂点間の多重辺、単一の閉路だけからなる場合は $$O(n+m)$$ 時間です。予約・追加による辺配列の確保済み容量を $$r$$、隣接行列を使う成分の最大頂点数を $$d$$（該当なしなら 0）とすると、保持空間はグラフが $$O(r)$$、`Result` が $$O(n)$$、`solve()` の追加空間は $$O(n+m+d^2)$$ です。問い合わせは $$O(1)$$ の追加空間を使います。`clear()` は予約領域を保持します。
