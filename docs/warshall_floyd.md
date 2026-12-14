---
title: ワーシャルフロイド法
documentation_of: //graph/warshall_floyd.hpp
redirect_from:
- /graph/shortest_path/warshall_floyd.hpp.html
- /lightweight/graph/shortest_path/warshall_floyd.hpp.html
library_category: graph/shortest_path
---

重み付き有向グラフの全点対最短距離を求めます。負辺・多重辺・自己辺に対応し、グラフ全体の負閉路を検出します。頂点番号は 0 始まりです。

```cpp
#include "lib/graph/warshall_floyd.hpp"

int main() {
	WarshallFloyd<> graph(4);
	graph.add_edge(0, 1, 5);
	graph.add_edge(1, 2, -7);
	graph.add_edge(0, 2, 3);
	if (!graph.solve()) return 0;
	assert(graph(0, 2) == -2);
	assert(graph(3, 0) == graph.infinity());
	if (!graph.add_edge_and_update(3, 0, 1)) return 0;
	assert(graph(3, 2) == -1);
	bool ok = graph.add_edge_and_update(2, 3, 0);
	assert(!ok);
	assert(graph(2, 3) == graph.infinity());
}
```

距離型 `T` の既定は `std::int64_t` です。符号付きの 32 bit・64 bit 整数型を指定できます。到達不能を表す `inf` の既定は `std::numeric_limits<T>::max()`。有限の辺重み・最短距離は `T` の範囲内かつ `inf` 未満である必要があります。有限の負距離には `-1` も使えるため、到達不能の判定は `infinity()` との比較で行います。

`solve()` は負閉路がなければ `true`、あれば `false` を返します。`false` の後の距離は計算途中の値で、最短距離として使えません。負無限大になる全ての頂点対を列挙する機能や経路復元はありません。

行列から構築したり、既存の行列を更新したりすることもできます。対角成分は 0 と入力値の小さい方、到達不能な成分は `inf` としてください。

```cpp
#include "lib/graph/warshall_floyd.hpp"

int main() {
	std::int64_t inf = std::numeric_limits<std::int64_t>::max();
	std::vector<std::vector<std::int64_t>> d{
		{0, 5, inf},
		{inf, 0, -7},
		{inf, inf, 0}
	};
	bool ok = warshall_floyd(d);
	assert(ok && d[0][2] == -2);
}
```

`add_edge` は指定した頂点対の値と辺重みの小さい方を保持します。複数の辺をまとめて追加したら、再度 `solve()` を呼びます。

辺を 1 本追加するたびに最短距離が必要なら、`solve()` が成功した後で `add_edge_and_update(from,to,weight)` を繰り返し使えます。負閉路ができる場合は辺を追加せずに `false` を返し、距離を変更しません。それ以外は距離を更新して `true` を返します。既存の最短距離以上の辺を渡しても `true` です。`solve()` が未実行・失敗した場合や、直近の `solve()` の後に `add_edge` を使った場合は `std::logic_error` を送出します。

辺の削除や重みの増加には、新しいオブジェクトを構築してください。

負閉路がなく有限の最短距離が `T` の範囲外または `inf` 以上なら `std::overflow_error` を送出します。`add_edge_and_update` では例外発生時も更新前の距離が残ります。

`n < 0`、`inf <= 0`、正方行列でない入力、`weight >= inf` は `std::invalid_argument` です。頂点番号は範囲内である必要があります。

`WARSHALL_FLOYD_DISABLE_AVX512`、`WARSHALL_FLOYD_DISABLE_SIMD`、`WARSHALL_FLOYD_DISABLE_NARROWING` を include 前に定義すると、それぞれ AVX-512・明示的な SIMD・64 bit から 32 bit への変換を無効にできます。

実行時間は CPU・重みの範囲・負辺の有無・入出力に依存します。

頂点数を $$n$$、32 の倍数に切り上げた頂点数を $$p=32\lceil n/32\rceil$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `WarshallFloyd<T>(n,inf)` | 辺なし、対角 0 の行列を構築。`n` の既定値は 0 | 時間・空間 $$O(p^2)$$ |
| `WarshallFloyd<T>(matrix,inf)` | 正方行列 `vector<vector<T>>` から構築 | 時間・空間 $$O(p^2)$$ |
| `size()` / `infinity()` | 頂点数 `int` / 到達不能値 `T` | 時間・追加空間 $$O(1)$$ |
| `add_edge(from,to,weight)` | 有向辺を追加。`void` | 時間・追加空間 $$O(1)$$ |
| `solve()` | 全点対最短距離を計算し、負閉路がないかを `bool` で返す | 時間 $$O(p^3)$$、追加空間 $$O(p^2)$$ |
| `add_edge_and_update(from,to,weight)` | 有向辺を追加して全点対最短距離を更新。成功したかを `bool` で返す | 時間 $$O(n^2)$$、追加空間 $$O(1)$$ |
| `operator()(i,j)` | 現在の距離を `T` で取得 | 時間・追加空間 $$O(1)$$ |
| `distances()` | 現在の行列を `vector<vector<T>>` で取得 | 時間・追加空間 $$O(n^2)$$ |
| `warshall_floyd(matrix,inf)` | 行列を更新し、負閉路がないかを `bool` で返す | 時間 $$O(p^3)$$、追加空間 $$O(p^2)$$ |

本体の距離行列は `sizeof(T) * p * p` バイトです。`solve()` では `(p / 32)^2` バイトの補助配列を使います。型変換時は内部型の同じ要素数の作業領域が加わります。例えば 64 bit から 32 bit へ変換する場合、本体と作業領域で合計約 `12 * p * p` バイトです。行列版は呼び出し元の行列も別に保持するため、大きい入力では辺から直接 `WarshallFloyd` を構築するとメモリを抑えられます。
