---
title: General Weighted Matching（一般グラフ最大重みマッチング）
documentation_of: //graph/general_weighted_matching.hpp
redirect_from:
- /graph/matching/general_weighted_matching.hpp.html
- /lightweight/graph/matching/general_weighted_matching.hpp.html
library_category: graph/matching
---

```cpp
#include "lib/graph/general_weighted_matching.hpp"

GeneralWeightedMatching graph(4);
graph.add_edge(0, 1, 1);
graph.add_edge(1, 2, 3);
graph.add_edge(2, 3, 1);
auto total = graph.build(); // 3
auto count = graph.matching_size(); // 1
auto pairs = graph.edges(); // { {1,2} }
auto partner = graph.mate[1]; // 2
```

無向一般グラフで、重みの合計が最大になるマッチングを求めます。奇数長の閉路も扱えます。頂点数を $$n$$ とし、頂点番号は `0..n-1` です。自己ループと重み 0 以下の辺を除き、多重辺をまとめた後の辺数を $$m$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `GeneralWeightedMatching(n = 0)` | `n` 頂点の空グラフを作る | $$n \le 512$$ で $$O(n^2)$$、それ以外は $$O(n)$$ |
| `size()` | 頂点数 | $$O(1)$$ |
| `add_edge(u,v,w)` | 重み `w` の無向辺を追加。同じ頂点対では最大の重みを使う | $$O(1)$$ |
| `build()` | 最大重みマッチングを計算し、重みの合計を `total_type` で返す。変更がなければ前回の結果を返す | 変更後は $$O(nm+n^2\log n)$$、変更なしは $$O(1)$$ |
| `weight()` | 計算済みの重みの合計 | $$O(1)$$ |
| `matching_size()` | 計算済みのマッチングの組数 | $$O(1)$$ |
| `edges()` | マッチングの頂点対を `vector<pair<int,int>>` で返す。各組は `u < v` | $$O(n)$$ |
| `mate[v]` | 相手の頂点。マッチしていなければ -1。参照用 | $$O(1)$$ |
| `clear()` | 頂点数・確保容量を保ち、全辺と計算結果を消す | $$n \le 512$$ で $$O(n^2)$$、それ以外は $$O(n)$$ |
| `swap(other)` | 頂点数・辺・計算結果を交換 | $$O(1)$$ |
| `weight_type` | 辺重みの型。`int64_t` | —（型） |
| `total_type` | 重みの合計の型。`__int128_t` | —（型） |

組数の指定はなく、未マッチの頂点が残る場合があります。同じ最大重みを持つ解が複数ある場合、どの解を返すかは未規定です。上の例では重み 3 の 1 組を選び、重み 1 の 2 組は選びません。

自己ループと重み 0 以下の辺は無視します。負の重みや `INT64_MIN` も渡せます。辺重みは `int64_t` の全範囲で使え、合計が 64 bit を超えても正しく計算します。内部の整数型は頂点数と最大重みに応じて 32／64／128 bit から選びます。

辺の追加後に再び `build()` できます。有効な辺を追加した後は、再計算するまで `weight()`・`matching_size()`・`edges()`・`mate` を使わないでください。構築直後・`clear()` 直後は空の結果を参照できます。`mate` は書き換えないでください。

コピー・ムーブに対応し、移動元は 0 頂点の空グラフになります。`n` は非負で `2*n+1` が int に収まる値としてください。重みは整数だけに対応します。

構築以降の $$m$$ の最大値を $$M$$ とします。`clear()` でも確保した容量は保持します。通常版・軽量版ともに、$$n \le 512$$ のときは構築・`clear()` に $$O(n^2)$$ 時間、保持に $$O(n^2)$$ 空間を使います。$$n>512$$ のときは構築・`clear()` に $$O(n)$$ 時間、保持に $$O(n+M)$$ 空間を使います。辺の追加は固定長の頂点番号を使い、同じ頂点対の探索を含めて $$O(1)$$ 時間です。

変更後の `build()` では、まず $$n \le 512$$ なら $$O(n^2)$$ 時間、それ以外は $$O(n+m)$$ 時間で連結成分に分けます。各成分の頂点数を $$k$$、辺数を $$h$$ とし、次の順に最初に当てはまる方法を使います。

| 成分の条件 | 時間計算量 | 追加空間 |
| --- | --- | --- |
| 木、または閉路が 1 つ | $$O(k)$$ | $$O(k)$$ |
| 全辺が同じ重みで `h <= INT_MAX / 2` | $$O(h\sqrt k)$$ | $$O(k+h)$$ |
| $$96 \le k \le 512$$、$$32h \ge k^2$$、最大重みが $$1{,}048{,}575$$ 以下 | $$O(k^3)$$ | $$O(k^2)$$ |
| $$k \ge 96$$ | $$O(kh+k^2\log k)$$ | $$O(k+h)$$ |
| その他 | $$O(k^3)$$ | $$O(k^2)$$ |

3 行目では $$k^2 \le 32h$$、最後の行では $$k<96$$ です。したがって通常版・軽量版ともに、成分分解を含めた `build()` 全体の時間は $$O(nm+n^2\log n)$$、追加空間は $$O(n+m)$$ です。変更がない場合の `build()` と `size()`・`weight()`・`matching_size()`・`swap()`・`mate[v]` は定数時間・定数空間です。`edges()` は $$O(n)$$ 時間で、組数に比例する空間を返り値に使います。$$n=0$$ ではどの操作も定数時間・定数空間です。
