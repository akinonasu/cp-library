---
title: Gomory–Hu Tree（全点対最小カット）
documentation_of: //graph/gomory_hu_tree.hpp
library_category: graph/connectivity
---

非負整数容量の無向グラフから、元の頂点を結ぶ重み付き木を作ります。異なる 2 頂点間の最小カット値は、木上の経路にある最小の辺重みです。その辺を木から取り除いたときの 2 成分で、元のグラフの最小カットも復元できます。

```cpp
#include "lib/graph/gomory_hu_tree.hpp"
#include <cassert>

int main() {
    GomoryHuTree<> g(4);
    g.add_edge(0, 1, 3);
    g.add_edge(0, 2, 2);
    g.add_edge(1, 2, 4);
    g.add_edge(2, 3, 1);
    auto tree = g.solve();
    assert(tree.min_cut(0, 2) == 5);
    int e = tree.min_cut_edge(0, 3);
    assert(tree.value[e] == 1);
    auto side = tree.cut_side(0, 3);
    assert(side[0] && side[1] && side[2] && !side[3]);
}
```

`GomoryHuTree<Cap = std::int64_t>` の `Cap` は `bool` を除く 64 bit 以下の整数型です。各辺の容量は非負とします。いずれかの頂点対の最小カット値が `Cap` に収まらない場合は `solve()` が `std::overflow_error` を送出します。多重辺は容量を合算した場合と同じ値になります。自己ループと容量 0 の辺はカット値に影響しません。非連結なら成分間を重み 0 の辺で結びます。

頂点数を $$n$$、追加済みの辺数を $$m$$ とし、それぞれ `INT_MAX/2 - 1` 以下、`INT_MAX/2` 以下とします。頂点番号は `[0,n)`、元の辺 ID は追加順の `[0,m)` です。`Edge` は `int from, to` と `Cap cap` を持ちます。

正容量の辺による二重頂点連結成分のうち、頂点数が 3 以上で単一の閉路でない成分の集合を $$B$$ とし、成分 $$i$$ の頂点数と辺数を $$n_i,m_i$$ とします。$$\alpha$$ は逆アッカーマン関数です。

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `GomoryHuTree(n = 0)` | 辺のないグラフを作る | $$O(1)$$ |
| `size()` / `edge_count()` | 頂点数／辺数を `int` で返す | $$O(1)$$ |
| `reserve(k)` | `k` 本分の領域を予約。`0 <= k <= INT_MAX/2`。`void` | $$O(m)$$ |
| `add_edge(u, v, cap = 1)` | 辺を追加して ID を `int` で返す | 償却 $$O(1)$$ |
| `get_edge(id)` / `edges()` | 指定した `Edge` のコピー／全辺の `const std::vector<Edge>&` | $$O(1)$$ |
| `clear()` | 全辺を消去し、辺 ID を 0 から振り直す。`void` | $$O(m)$$ |
| `solve()` | 現在のグラフに対する `Result` を返す | $$\displaystyle O(n\alpha(n)+m+\sum_{i\in B} n_i^3m_i)$$ |
| `Result::parent[v]` / `Result::value[v]` | 木上の親 `int` と、親を結ぶ辺の重み `Cap` | $$O(1)$$ |
| `Result::min_cut(u, v)` | 2 頂点間の最小カット値 `Cap` | $$O(1)$$ |
| `Result::min_cut_edge(u, v)` | 木上の経路で重みが最小の辺の子の頂点番号 `int` | $$O(1)$$ |
| `Result::cut_side(u, v)` | 上の辺を除き `u` 側を `true` とする長さ $$n$$ の `std::vector<bool>` | $$O(n)$$ |

`Result` の `parent` は `std::vector<int>`、`value` は `std::vector<Cap>` です。空入力なら両方とも空、それ以外では長さ $$n$$ です。`parent[v] == -1` は根だけで、根の `value[v]` は 0 です。根や同じ最小値を取る辺の選択は未指定です。問い合わせでは `u != v` が必要です。両配列は書き換えないでください。`solve()` は繰り返し使えます。辺を変更しても取得済みの `Result` は変わりません。

各成分 $$i\in B$$ で最大流を $$n_i-1$$ 回求めます。橋、2 頂点間の多重辺、単一の閉路だけからなる場合は全体で $$O(n\alpha(n)+m)$$ 時間です。予約・追加による辺配列の確保済み容量を $$r$$ とすると、グラフの保持空間は $$O(r)$$、`solve()` の追加空間は $$O(n+m)$$、前計算を含む `Result` の保持空間は $$O(n)$$ です。`cut_side` は返り値を含めて $$O(n)$$、他の問い合わせは $$O(1)$$ の追加空間を使います。`clear()` は予約領域を保持します。
