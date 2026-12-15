---
title: Sparse Weighted Blossom（疎な一般グラフの最大重みマッチング）
documentation_of: //components/sparse_weighted_blossom.hpp
library_category: components/graph
---

疎な無向グラフの最大重みマッチングを主双対法で求める内部部品です。通常は `graph/general_weighted_matching.hpp` の `GeneralWeightedMatching` を使います。

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `weighted_matching_detail::sparse_solve(n, edges, mate)` | 辺の重みの総和を最大にし、各頂点の相手を `mate` に書き込む。未マッチの頂点は -1。返り値は `void` | $$O(nm+n^2\log n)$$ |

頂点数を $$n$$、辺数を $$m$$ とし、頂点番号は 0 始まりです。$$n$$ は非負で `2*n+1` が `int` に収まる値とします。`edges` は重みの降順に並べ替えてよい `std::vector<Edge>` で、既定構築・コピー・代入が可能な各辺には両端点 `int u, v` と正の重み `std::int64_t w` が必要です。自己ループと多重辺はあらかじめ取り除き、`mate` は長さ $$n$$ の `std::vector<int>` で全要素を -1 にしてください。入力は呼び出し中のみ参照し、呼び出し後に状態を保持しません。

頂点番号を 32 ビット、イベント時刻を 64 ビットの固定長として、補助空間は $$O(n+m)$$ です。双対変数の計算には最大重みに応じて符号付き 32、64、128 ビットのいずれかの整数を使います。$$n \le 1$$ では時間・空間ともに $$O(1)$$ です。
