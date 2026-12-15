---
title: 二部グラフの辺彩色
documentation_of: //graph/bipartite_edge_coloring.hpp
library_category: graph/matching
---

二部グラフの辺を、同じ頂点に接続する辺が全て異なる色になるように、最小の色数で塗ります。多重辺も扱えます。最小の色数は左右を合わせた最大次数に等しく、各色の辺はマッチングになります。

```cpp
#include "lib/graph/bipartite_edge_coloring.hpp"
#include <cassert>

int main() {
	BipartiteEdgeColoring graph(3, 2);
	graph.add_edge(0, 0);
	graph.add_edge(0, 1);
	graph.add_edge(2, 1);
	graph.add_edge(0, 0);
	auto [k, color] = graph.solve();
	assert(k == 3);
	assert(color[0] != color[3] && color[1] != color[2]);
}
```

左右の頂点数を $$L,R$$、その和を $$N$$、辺数を $$M$$、最大次数を $$D$$ とします。頂点番号は左が $$[0,L)$$、右が $$[0,R)$$ で、同じ番号でも左右で別の頂点を表します。`reserve` 以外の引数は全て `int` 型です。辺 ID は追加順に $$[0,M)$$ です。

| 操作 | 内容・返り値 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `BipartiteEdgeColoring(l,r)` | 左 `l` 頂点、右 `r` 頂点の空グラフを作る | $$O(1)$$ | $$O(1)$$ |
| `left_size()` / `right_size()` | 左／右の頂点数を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `edge_count()` | 辺数を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `reserve(m)` | `std::size_t` 型の `m` 本分の領域を予約する。返り値なし | $$O(M)$$ | $$O(m)$$ |
| `add_edge(u,v)` | 左 `u` と右 `v` を結び、辺 ID を `int` で返す | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `get_edge(id)` | 辺 `id` の両端を `pair<int,int>` の順序 `(左,右)` で返す | $$O(1)$$ | $$O(1)$$ |
| `solve()` | 最小色数と辺 ID 順の色の列を `pair<int,vector<int>>` で返す | $$O(N+M(\log D+\min\{D,\sqrt{\log M}\}))$$ | $$O(N+M)$$ |

`solve()` の返り値を `[k, color]` とすると、`color[id]` は $$[0,k)$$ に入ります。辺がなければ色数は 0 で、色の列は空です。辺を追加した後にも呼び出せます。毎回独立に計算し、前に返した列は変化しません。

頂点数・辺数・予約本数はそれぞれ 0 以上 `INT_MAX` 以下にします。$$3\le D<M$$ の場合、左右別々に頂点番号順に次数の和が $$D$$ を超えない限り同じ組にまとめます。左右の組数の大きい方を $$P$$ として、$$P(D+1)$$ が `INT_MAX` を超える場合は `std::length_error` を送出します。$$M$$ が `INT_MAX / 4` 以下なら $$P(D+1)$$ は必ず `INT_MAX` 以下です。

保存領域は予約分を除き $$O(M)$$ です。辺配列の再確保を伴う `add_edge` は最悪 $$O(M)$$ 時間・追加空間です。`solve()` は最悪 $$O(N+M(\log D+\min\{D,\sqrt{\log M}\}))$$ 時間、返り値を含めて $$O(N+M)$$ 追加空間です。辺が 0 本なら $$O(1)$$ 時間・追加空間です。$$D$$ が定数または $$D=M$$ の場合は $$O(N+M)$$ 時間・追加空間で処理します。共有表や計算結果の保持はありません。
