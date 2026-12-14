---
title: 補グラフの連結成分分解
documentation_of: //graph/complement_connected_components.hpp
library_category: graph/connectivity
---

無向グラフの異なる 2 頂点を、元のグラフに辺がないときだけ結んだものを補グラフと呼びます。`ComplementConnectedComponents` は元のグラフの辺を受け取り、補グラフの連結成分を求めます。

```cpp
#include "lib/graph/complement_connected_components.hpp"
#include <cassert>

int main() {
	ComplementConnectedComponents graph(4);
	for (int v = 1; v < 4; ++v) graph.add_edge(0, v);
	graph.build();
	assert(graph.component_count() == 2);
	assert(!graph.same(0, 1));
	assert(graph.same(1, 3));
	assert(graph.group(graph.component[1]).size() == 3);
}
```

頂点数を $$n$$、追加した辺数を $$m$$ とします。頂点番号と辺 ID は 0 始まりです。

| 操作・変数 | 内容・返り値 | 時間 |
| --- | --- | --- |
| `ComplementConnectedComponents(n=0)` | 頂点数 `n` の辺のないグラフを作る | $$O(1)$$ |
| `add_edge(u,v)` | 元のグラフに無向辺を追加し、追加順の辺 ID を `int` で返す | 償却 $$O(1)$$ |
| `build()` | 補グラフの連結成分を求め直す。返り値は `void` | $$O(n+m)$$ |
| `component_count()` | 成分数を `int` で返す | $$O(1)$$ |
| `same(u,v)` | 2 頂点が同じ成分に属するかを `bool` で返す | $$O(1)$$ |
| `group(c)` | 成分 ID `c` の頂点列を `std::span<const int>` で返す | $$O(1)$$ |
| `groups()` | 成分 ID 順の頂点列を `std::vector<std::vector<int>>` にコピーして返す | $$O(n)$$ |
| `n` / `edges[id]` | 頂点数／元の辺 ID `id` の両端 | $$O(1)$$ |
| `component[v]` | 頂点 `v` が属する補グラフの成分 ID | $$O(1)$$ |

頂点数は 0 以上 `INT_MAX` 未満、辺数は `INT_MAX/2` 以下とします。自己ループは補グラフの辺に影響せず、多重辺は 1 本と同じ扱いです。頂点数 0 の場合は成分数 0、補グラフの孤立点はそれぞれ単独の成分です。

結果は `build()` 後に参照してください。辺を追加したら再構築が必要です。成分 ID は 0 から `component_count()-1` までで、成分と成分内の頂点の順序は未指定です。`group(c)` の参照は再構築・代入・破棄で無効になります。`n`・`edges`・`component` は直接書き換えないでください。辺を追加する前に `edges.reserve(m)` で領域を確保できます。

元の次数が $$n/2$$ 未満の頂点は、補グラフで自身を含めて $$n/2$$ より多い頂点と同じ成分に入るので、全て同一成分です。残りの頂点数を $$h$$ とすると、次数の総和から $$hn\le 4m$$ です。この $$h$$ 頂点についてだけ元の隣接関係をビット列に保存し、未訪問の非隣接頂点を探索します。

`build()` は $$O(n+m)$$ 時間・追加空間で、構築後の保持空間は $$O(n+m)$$ です。`groups()` は $$O(n)$$ 時間・追加空間、`group(c)`・`same(u,v)`・`component_count()` は $$O(1)$$ 時間・追加空間です。
