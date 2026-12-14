---
title: 中国人郵便配達問題（無向グラフ）
documentation_of: //graph/undirected_chinese_postman.hpp
library_category: graph
---

無向グラフで、全ての辺を少なくとも 1 回通って出発点に戻る巡回路の最小費用を求めます。奇数次数の頂点間の最短距離から、最小費用の完全マッチングを求めます。有向グラフには [DirectedChinesePostman](directed_chinese_postman.md) を使います。

```cpp
#include "lib/graph/undirected_chinese_postman.hpp"
#include <cassert>

int main() {
	UndirectedChinesePostman graph(3);
	graph.add_edge(0, 1, 2);
	graph.add_edge(1, 2, 3);
	auto result = graph.solve();
	assert(result && result->cost == 10);
	assert((result->multiplicity == std::vector<int>{2, 2}));

	auto tour = graph.solve_tour(2);
	assert(tour && (tour->vertices == std::vector<int>{2, 1, 0, 1, 2}));
}
```

頂点番号は `[0,n)`、辺 ID は追加順の `[0,m)` です。無向辺は両端を指定して 1 回だけ追加します。自己ループ・多重辺・重み 0 の辺に対応し、それぞれの辺を ID で区別します。`weight_type` は `std::int64_t`、`cost_type` は `__int128_t` です。

`Result` と `Tour` の `cost`（`cost_type`）は、繰り返し通る分も含めた巡回路全体の最小費用です。`Result::multiplicity`（`vector<int>`）は元の辺 ID ごとの通過回数で、どちら向きに通っても数えます。`Tour::vertices` と `Tour::edges`（ともに `vector<int>`）は通る順に並べた頂点番号と元の辺 ID です。`edges[i]` は `vertices[i]` と `vertices[i+1]` の間を通る辺です。同じ最小費用の巡回路が複数ある場合、どれを返すかは未規定です。どちらの求解操作もグラフを変更しません。

孤立点を除いた部分が連結でなければ、両方の求解操作が `std::nullopt` を返します。`start = -1` では辺に接続する最小番号の頂点を始点に選びます。辺があるときに孤立点を指定した場合は `std::nullopt` です。辺が 0 本の場合は費用 0、空の通過回数・辺列を返します。このときの頂点列は指定した始点だけを含み、自動選択では頂点 0 だけを含みます。頂点も 0 個の場合は頂点列も空です。

頂点数は `0` 以上 `INT_MAX - 2` 以下、辺数は `INT_MAX/2` 以下とします。各辺の重み `w` は非負で、自己ループ以外では `n*w < INT64_MAX` が必要です。奇数次数の頂点が `INT_MAX/2` 個を超える場合や、`solve_tour` の巡回路で通過する辺数が `INT_MAX/2` を超える場合は `std::length_error` を送出します。後者の場合も `solve()` で費用と通過回数を求められます。

頂点数を $$n$$、辺数を $$m$$、奇数次数の頂点数を $$k$$、巡回路で通過する辺数を $$L$$ とします。固定幅整数の演算を定数時間として、最悪時間と返り値を含む追加空間を示します。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `UndirectedChinesePostman(n = 0)` | `n` 頂点の空グラフを作る | $$O(1)$$ | $$O(1)$$ |
| `size()` / `edge_count()` | 頂点数／辺数を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `add_edge(u,v,w)` | 重み `w` の無向辺を追加し、辺 ID を `int` で返す | 償却 $$O(1)$$ | 通常 $$O(1)$$、再確保時 $$O(m)$$ |
| `solve()` | 費用と通過回数を `optional<Result>` で返す | $$O(n+m+k(n+m)+k^3)$$ | $$O(n+m+k^2)$$ |
| `solve_tour(start = -1)` | 費用と巡回路を `optional<Tour>` で返す | $$O(n+m+k(n+m)+k^3+L)$$ | $$O(n+m+k^2+L)$$ |

辺を保持する本体の空間は $$O(m)$$ です。辺が 0 本なら、両方の求解操作は $$O(1)$$ 時間・追加空間です。共有する前計算はありません。
