---
title: 中国人郵便配達問題（有向グラフ）
documentation_of: //graph/directed_chinese_postman.hpp
library_category: graph
---

有向グラフで、全ての辺を向きに沿って少なくとも 1 回通り、出発点に戻る巡回路の最小費用を求めます。入次数と出次数の差を打ち消す費用が最小になるように、最小費用流で追加の通過回数を決めます。無向グラフには [UndirectedChinesePostman](undirected_chinese_postman.md) を使います。

```cpp
#include "lib/graph/directed_chinese_postman.hpp"
#include <cassert>

int main() {
	DirectedChinesePostman graph(2);
	graph.add_edge(0, 1, 2);
	graph.add_edge(0, 1, 1);
	graph.add_edge(1, 0, 3);
	auto result = graph.solve();
	assert(result && result->cost == 9);
	assert((result->multiplicity == std::vector<int>{1, 1, 2}));

	auto tour = graph.solve_tour(1);
	assert(tour && (tour->vertices == std::vector<int>{1, 0, 1, 0, 1}));
}
```

頂点番号は `[0,n)`、辺 ID は追加順の `[0,m)` です。自己ループ・多重辺・重み 0 の辺に対応し、それぞれの辺を ID で区別します。`weight_type` は `std::int64_t`、`cost_type` は `__int128_t` です。

`Result` と `Tour` の `cost`（`cost_type`）は、繰り返し通る分も含めた巡回路全体の最小費用です。`Result::multiplicity`（`vector<int>`）は元の辺 ID ごとの通過回数です。`Tour::vertices` と `Tour::edges`（ともに `vector<int>`）は通る順に並べた頂点番号と元の辺 ID です。`edges[i]` は `vertices[i]` から `vertices[i+1]` へ進む辺です。同じ最小費用の巡回路が複数ある場合、どれを返すかは未規定です。どちらの求解操作もグラフを変更しません。

孤立点を除いた部分が強連結でなければ、両方の求解操作が `std::nullopt` を返します。`start = -1` では辺に接続する最小番号の頂点を始点に選びます。辺があるときに孤立点を指定した場合は `std::nullopt` です。辺が 0 本の場合は費用 0、空の通過回数・辺列を返します。このときの頂点列は指定した始点だけを含み、自動選択では頂点 0 だけを含みます。頂点も 0 個の場合は頂点列も空です。

頂点数は `0` 以上 `INT_MAX - 2` 以下、辺数は `INT_MAX/2` 以下とします。各辺の重み `w` は非負で、自己ループ以外では `4*(n+2)*w <= INT64_MAX` が必要です。最小費用流を使う場合、自己ループを除く辺数と入次数・出次数が異なる頂点数の和は `INT_MAX/2` 未満とします。これを超える場合や、`solve_tour` の巡回路で通過する辺数が `INT_MAX/2` を超える場合は `std::length_error` を送出します。巡回路の長さが上限を超える場合も `solve()` で費用と通過回数を求められます。

頂点数を $$n$$、辺数を $$m$$、巡回路で通過する辺数を $$L$$ とします。最小費用流の要求流量は、入次数が出次数を上回る頂点でその差を合計した値です。要求流量と 2 の大きい方を $$U$$ とします。固定幅整数の演算を定数時間として、全辺を通る巡回路が存在し要求流量が正の場合の最悪時間と、返り値を含む追加空間を示します。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `DirectedChinesePostman(n = 0)` | `n` 頂点の空グラフを作る | $$O(1)$$ | $$O(1)$$ |
| `size()` / `edge_count()` | 頂点数／辺数を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `add_edge(from,to,w)` | `from` から `to` への重み `w` の辺を追加し、辺 ID を `int` で返す | 償却 $$O(1)$$ | 通常 $$O(1)$$、再確保時 $$O(m)$$ |
| `solve()` | 費用と通過回数を `optional<Result>` で返す | $$O(m(n+m\log(n+m))\log U)$$ | $$O(n+m)$$ |
| `solve_tour(start = -1)` | 費用と巡回路を `optional<Tour>` で返す | $$O(m(n+m\log(n+m))\log U+L)$$ | $$O(n+m+L)$$ |

辺を保持する本体の空間は $$O(m)$$ です。辺が 0 本なら、両方の求解操作は $$O(1)$$ 時間・追加空間です。辺があり、巡回路が存在しない場合や全頂点で入次数と出次数が等しい場合は、いずれも $$O(n+m)$$ 時間・追加空間です。共有する前計算はありません。
