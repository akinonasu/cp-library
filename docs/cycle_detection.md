---
title: 有向・無向グラフの閉路検出
documentation_of: //graph/cycle_detection.hpp
library_category: graph
---

閉路を1つ見つけ、通る順に頂点列と入力の辺番号列を返します。

```cpp
#include "lib/graph/cycle_detection.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
	std::vector<std::pair<int, int>> edges{ {0, 1}, {1, 2}, {0, 2} };
	assert(!cycle_detection<true>(3, edges));
	auto cycle = cycle_detection<false>(3, edges);
	assert(cycle && cycle->vertices.size() == 3);
	assert(cycle->edges.size() == 3);
}
```

| 関数 | 対象 |
| --- | --- |
| `cycle_detection<true>(n, edges)` | 有向グラフ。各組 `(u,v)` は `u` から `v` への辺 |
| `cycle_detection<false>(n, edges)` | 無向グラフ。両端の順序は任意で、各辺を1回だけ渡す |

`n` は非負の頂点数を表す `int`、`edges` は `std::span<const std::pair<int,int>>` です。辺数は `INT_MAX` 以下、頂点番号は `[0,n)` です。テンプレート引数と関数の引数に既定値はありません。入力は変更しません。

どちらも `std::optional<GraphCycle>` を返します。閉路がないときは `std::nullopt` です。空のグラフや非連結グラフも扱えます。複数の閉路がある場合、どれを返すかは未規定です。

`GraphCycle` の `vertices` と `edges` は同じ長さの `std::vector<int>` です。長さを `k` とすると、`0 <= i < k` について `edges[i]` は `vertices[i]` から `vertices[(i+1)%k]` へ進む辺の入力中の番号（0始まり）です。頂点も辺もそれぞれ重複せず、末尾に始点を付けません。自己ループは長さ1、無向の平行辺2本や互いに逆向きの有向辺2本は長さ2の閉路になります。

頂点数を $$n$$、辺数を $$m$$ とします。有向版は $$O(n+m)$$ 時間・$$O(n+m)$$ 空間です。無向版は先頭の $$n$$ 本だけでも辺数が頂点数以上なら必ず閉路があるため、使う辺を最大 $$n$$ 本に絞り、$$O(n)$$ 時間・$$O(n)$$ 空間で処理します。どちらも返り値の格納領域を含みます。
