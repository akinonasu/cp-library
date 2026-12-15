---
title: 無向最小カットのグラフと成分分解
documentation_of: //components/undirected_cut_graph.hpp
library_category: components/graph
---

`undirected_cut_detail::Graph<Cap>` は `GomoryHuTree` と `StoerWagner` が共用する内部部品です。無向辺を追加順に保存し、正容量の非ループ辺で二重頂点連結成分に分けます。多重辺は残し、橋の両端と孤立点もそれぞれ 1 成分として扱います。

`Cap` は `bool` を除く 64 bit 以下の整数型で、各辺の容量は非負です。頂点数を $$n$$、辺数を $$m$$ とし、それぞれ `INT_MAX/2 - 1` 以下、`INT_MAX/2` 以下とします。頂点番号は `[0,n)`、辺 ID は `[0,m)` です。`Edge` は `int from, to` と `Cap cap` を持ちます。

| 操作・メンバー | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `Graph(n = 0)` | 辺のないグラフを作る | $$O(1)$$ |
| `size()` / `edge_count()` | 頂点数／辺数を `int` で返す | $$O(1)$$ |
| `reserve(k)` | `k` 本分を予約。`0 <= k <= INT_MAX/2`。`void` | $$O(m)$$ |
| `add_edge(u, v, cap = 1)` | 辺を追加して ID を `int` で返す | 償却 $$O(1)$$ |
| `get_edge(id)` / `edges()` | 指定した `Edge` のコピー／全辺の `const std::vector<Edge>&` | $$O(1)$$ |
| `clear()` | 全辺を消去し、辺 ID を 0 から振り直す。`void` | $$O(m)$$ |
| `blocks(visit)` | 各成分で `visit(block, first)` を呼ぶ。`void` | 呼び出し先を除き $$O(n+m)$$ |
| `narrow(value)` | `__uint128_t` の値を `Cap` に変換。範囲外なら `std::overflow_error` | $$O(1)$$ |

後ろの 2 操作は派生クラス用です。`blocks` は連結成分ごとにまとめて処理し、各連結成分の最初の呼び出しだけ `first` が `true` です。空グラフでは呼び出しません。`block` は `Block` 型で、`vertices` は成分内番号から元の頂点番号への対応を表す `std::span<const int>`、`edges` は成分内番号で表した `std::span<const Edge>` です。これらの参照は呼び出し中だけ有効です。`first` が `false` のとき、既に処理した部分との共有頂点は `vertices[0]` だけです。

`Block::size()` は成分の頂点数を `int` で、`cycle()` は単一の閉路かどうかを `bool` で返し、`total` は辺の容量和を `__uint128_t` で保持します。`connected` は正容量の辺で元のグラフが連結かを表す `bool` です。これらの参照は $$O(1)$$ 時間です。`cycle()` が真の場合のみ使える `cycle_path(visit)` は最小容量の辺を 1 本除いたパスを順にたどります。各辺の成分内頂点番号 `u, v` と、その容量に除いた辺の容量を足した `__uint128_t` の値 `c` で `visit(u, v, c)` を呼びます。返り値は `void` です。

辺配列の確保済み容量を $$r$$ とすると保持空間は $$O(r)$$ で、`clear()` は予約領域を保持します。`blocks` は $$O(n+m)$$ 時間・追加空間、`cycle_path` は対象の成分の頂点数を $$k$$ として $$O(k)$$ 時間・追加空間です。いずれも呼び出し先の処理を除きます。問い合わせは $$O(1)$$ の追加空間です。
