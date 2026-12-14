---
title: 辺追加に対応する強連結成分分解
documentation_of: //graph/incremental_scc.hpp
library_category: graph/connectivity
---

```cpp
#include "lib/graph/incremental_scc.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
	std::vector<std::pair<int, int>> edges = {
		{0, 1}, {1, 0}, {1, 2}, {2, 3}, {3, 1}, {2, 2}, {3, 4}
	};
	auto time = incremental_scc(5, edges);
	assert((time == std::vector<int>{1, 1, 4, 4, 4, 5, 7}));

	std::vector<int> sizes(5, 1), changes(edges.size());
	incremental_scc_merges(5, edges, [&](int t, int keep, int drop) {
		sizes[keep] += sizes[drop];
		++changes[t];
	});
	assert(changes[1] == 1 && changes[4] == 2);

	IncrementalSCC graph(5);
	for (auto [u, v] : edges) graph.add_edge(u, v);
	assert(graph.same(0, 3) && !graph.same(0, 4));
	assert(graph.component_size(1) == 4 && graph.component_count() == 2);
}
```

有向グラフに辺を 1 本ずつ追加したときの強連結成分を求めます。追加する辺がすべて分かっている場合は一括処理を、途中の結果に応じて次の辺を決める場合は `IncrementalSCC` を使います。

頂点数 $$n$$ は非負の `int`、頂点番号は `[0,n)`、辺数 $$m$$ は `INT_MAX` 以下です。自己ループと多重辺もそれぞれ 1 本として扱います。頂点が 0 個の場合は辺を追加できません。

### 一括処理

`edges` は `std::span<const std::pair<int, int>>` で、時刻 `i` に `edges[i]` の第 1 要素から第 2 要素へ辺を追加します。時刻は `[0,m)` です。

- `incremental_scc(n, edges)` は長さ $$m$$ の `std::vector<int>` を返します。要素 `i` は、辺 `i` が存在して両端が同じ強連結成分になる最初の時刻です。追加した時点で同じ成分なら、自己ループも含めて `i`、最後まで異なる成分なら `m` です。辺がなければ空配列です。
- `incremental_scc_merges(n, edges, emit)` の返り値は `void` です。初めは各頂点が自分自身を代表とし、成分が統合されるたびに時刻順に `emit(t, keep, drop)` を呼びます。引数はすべて `int` で、時刻 `t` に代表 `drop` の成分を代表 `keep` の成分に統合し、以降は `keep` を代表にします。同じ時刻に複数の統合が起こる場合、順序と残る代表の選び方は未規定です。その時刻の呼び出しがすべて終わると、辺 `t` の追加直後の分割が得られます。統合のない時刻には呼び出しません。`emit` の実行中は `edges` を変更しないでください。

### オンライン処理

`IncrementalSCC(n = 0)` は辺のない $$n$$ 頂点のグラフを作ります。削除には対応しません。

| 操作 | 返り値 | 内容 |
| --- | --- | --- |
| `size()` | `int` | 頂点数 |
| `edge_count()` | `int` | これまでに追加した辺数 |
| `reserve(r)` | `void` | `std::size_t` の `r` 本分の容量を予約。`r` は `INT_MAX` 以下 |
| `add_edge(from, to)` | `bool` | `from` から `to` へ辺を追加し、成分数が減った場合に限り `true` |
| `component_count()` | `int` | 現在の強連結成分数 |
| `leader(v)` | `int` | `v` の成分の代表頂点。統合時に変わることがある |
| `same(a, b)` | `bool` | `a` と `b` が同じ強連結成分に属するか |
| `component_size(v)` | `int` | `v` の成分に属する頂点数 |

### 計算量

一括処理はどちらも最悪 $$O(n+m\log m)$$ 時間、$$O(n+m)$$ 追加空間です。`incremental_scc_merges` では、さらに `emit` の実行分がかかります。頂点がある場合、呼び出し回数は全体で最大 $$n-1$$ 回です。

オンライン処理の構築は $$O(n)$$ 時間・空間です。現在の辺数を $$m$$ とすると、`add_edge` は 1 回最悪 $$O(n+m)$$ 時間、同じ成分内の辺や現在のトポロジカル順に沿う辺は償却 $$O(1)$$ 時間です。`reserve(r)` は再確保時に $$O(m)$$ 時間、それ以外は $$O(1)$$ 時間です。各問い合わせは $$O(1)$$ 時間・追加空間です。作業領域を含む保持空間は $$O(n+m)$$ で、容量を予約した場合はその分の $$O(r)$$ も含めます。
