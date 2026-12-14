---
title: 二部グラフ（自動色分け）
documentation_of: //graph/bipartite_graph.hpp
library_category: graph/matching
redirect_from:
- /graph/matching/bipartite_graph.hpp.html
- /lightweight/graph/matching/bipartite_graph.hpp.html
---

無向グラフの隣接リストまたは辺の一覧を渡し、二部判定・色分け・最大マッチング・最大独立集合・最小頂点被覆を求めます。左右の頂点番号を付け直す必要はなく、結果はすべて元の頂点番号です。

```cpp
#include "lib/graph/bipartite_graph.hpp"

int main() {
	std::vector<std::vector<int>> g(5);
	for (auto [u, v] : std::vector<std::pair<int, int>>{ {0, 1}, {1, 2}, {2, 3}, {3, 0} }) {
		g[u].push_back(v);
		g[v].push_back(u);
	}
	BipartiteGraph graph(g);
	if (!graph.is_bipartite()) return 0;
	auto independent = graph.maximum_independent_set();
	auto cover = graph.minimum_vertex_cover();
	auto matching = graph.maximum_matching();
	assert(independent.size() == 3);
	assert(cover.size() == 2 && matching.size() == 2);
}
```

隣接リストを使う場合は、各無向辺を両端の隣接リストへ追加します。頂点番号は $$[0,N)$$、頂点数は `INT_MAX` 未満、辺数は `INT_MAX` 以下です。非連結グラフ・孤立頂点・多重辺・空グラフに対応します。自己ループや奇数長の閉路があれば `is_bipartite()` は偽になります。

二部グラフでない場合、`size()`・`empty()`・`is_bipartite()`・再構築の `build(g)`・`build(n, edges)` を使えます。色分けや集合を取得する操作は、二部グラフであることを確認してから呼びます。入力を変更せず、構築後は入力を参照しません。

$$N$$ を頂点数、$$M$$ を無向辺数、$$K$$ を色分け後の小さい側の頂点数、$$Q$$ を `required` の要素数（重複を含む）とします。`matching_covering()` 以外の集合取得では、必要なら最大マッチングを計算し、その結果を再利用します。下表の取得操作の計算量は、`matching_covering()` を除き、最大マッチングを計算済みの場合です。

`BipartiteGraph(n, edges)` と `build(n, edges)` には、頂点数 `0 <= n < INT_MAX` と、各無向辺を 1 回ずつ並べた `std::span<const std::pair<int,int>>` を渡せます。両端点は 0 始まりで $$[0,N)$$ に収め、辺数は `INT_MAX / 2` 以下にします。多重辺を扱えます。自己ループがあると二部判定は失敗します。空の辺列を渡せます。辺列は呼び出し後に破棄できます。追加空間は $$O(N+M)$$ です。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `BipartiteGraph(g)` | 無向隣接リストから構築し、二部判定・色分けを行う | $$O(N+M)$$ |
| `BipartiteGraph(n, edges)` | 頂点数と無向辺の一覧から構築し、二部判定・色分けを行う | $$O(N+M)$$ |
| `build(n, edges)` | 同じ形式で構築し直し、二部グラフなら `true` を返す | $$O(N+M)$$ |
| `build(g)` | 指定したグラフで構築し直し、二部グラフなら真を返す | $$O(N+M)$$ |
| `size()` / `empty()` | 頂点数／頂点数が 0 か | $$O(1)$$ |
| `is_bipartite()` | 二部グラフか | $$O(1)$$ |
| `coloring()` | 各頂点の色 0 または 1 の `const vector<int>&` | $$O(1)$$ |
| `matching_size()` | 最大マッチングの辺数 | $$O(1)$$ |
| `maximum_matching()` | 最大マッチングの頂点対 `(色0,色1)` の列 | 時間・追加空間 $$O(K)$$ |
| `matching_covering(required)` | 指定した頂点を全て対応付ける頂点対 `(色0,色1)` の列を `optional<vector<pair<int,int>>>` で返す。存在しなければ `nullopt` | 時間 $$O(N+Q+M\sqrt{\min(K,M,Q)})$$、追加空間 $$O(N+M)$$ |
| `mates()` | 各頂点の対応相手。未対応は -1 | $$O(N)$$ |
| `minimum_vertex_cover()` | 全辺を少なくとも片端で覆う最小の頂点集合 | $$O(N+M)$$ |
| `maximum_independent_set()` | 選んだ頂点間に辺がない最大の頂点集合 | $$O(N+M)$$ |
| `minimum_edge_cover()` | 全頂点を覆う最小の頂点対の列。孤立頂点があれば `nullopt` | $$O(N+M)$$ |

最大独立集合の頂点数は $$N-\lvert\mathrm{matching}\rvert$$、最小頂点被覆の頂点数は最大マッチングの辺数です。両者は互いの補集合になります。最小辺被覆が存在する場合、その辺数も $$N-\lvert\mathrm{matching}\rvert$$ です。空グラフの最小辺被覆は空の列です。最大マッチングの計算後、辺数が $$N-\lvert\mathrm{matching}\rvert$$ 未満なら、$$O(1)$$ 時間・追加空間で `nullopt` を返します。

`matching_covering(required)` の `required` は、元の頂点番号を並べた `vector<int>` です。範囲は $$[0,N)$$ で、順序は任意、重複指定も使えます。指定した全頂点が、返す辺のいずれかの端点になります。相手には指定していない頂点も使えます。返す列は色 0 側の元の頂点番号の昇順です。指定が空なら空の列を返します。本数を最大にする操作ではなく、保存済みの最大マッチングや、`mates()` などが返す結果も変更しません。

```cpp
#include "lib/graph/bipartite_graph.hpp"
#include <cassert>

int main() {
	std::vector<std::vector<int>> g{ {1}, {0, 2}, {1, 3}, {2} };
	BipartiteGraph graph(g);
	auto matching = graph.matching_covering({0, 3});
	assert(matching && matching->size() == 2);
}
```

現在のマッチングで指定頂点が全て対応済みなら、`matching_covering()` は $$O(Q)$$ 時間・$$O(\min(N,Q))$$ 追加空間です。指定が空なら $$O(1)$$ 時間・追加空間、片側が空で指定がある場合は $$O(N+Q)$$ 時間・$$O(N)$$ 追加空間で `nullopt` を返します。

左右を指定して辺を追加したり、Hall 条件の反例・辺の分類を求めたりする場合は [二部マッチング](bipartite_matching.md) を使います。このライブラリも同じマッチング処理を利用します。

構築は $$O(N+M)$$、最大マッチングの計算は $$K>0$$ なら $$O(N+M\sqrt{\min(K,M)})$$ 時間、$$K=0$$ なら $$O(1)$$ 時間です。保存領域は $$O(N+M)$$ です。最大マッチングの計算後は、頂点対の一覧を $$O(K)$$ 時間・追加空間で取得できます。
