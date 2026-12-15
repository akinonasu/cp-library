---
title: Push-Relabel の内部演算
documentation_of: //components/push_relabel.hpp
library_category: components/graph
---

[最大流](https://qandori.github.io/cp-library/flow/max_flow.hpp.html) の内部部品です。容量型を超える一時的な流量にも対応します。

$$N$$ を頂点数、$$M$$ を辺数とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `flow_detail::push_relabel(graph,s,t)` | `Graph<Cap>` の残余グラフから最大流まで追加し、その流量を返す | $$O(N^2M)$$ |

`flow_detail::push_relabel_run<Cap,Excess,Preflow=false>(graph,s,t,labels=nullptr,initial=nullptr)` は構築済みの残余グラフを使い、追加流量を `Cap` で返します。`Excess` には始点から押し出す容量の総和が収まる整数型を使います。`initial` を渡す場合は、終点からの逆向き BFS で得た全頂点の有限距離を指定します。

`Preflow=true` の場合は余剰を始点に戻す前に終了し、`labels` が指す `std::vector<int>` に最終ラベルを保存します。ラベルが $$N$$ 未満の頂点が終点側です。この場合、各辺の流量は保存則を満たすとは限らないので、次の求解前に残余容量を復元します。

公開ライブラリと同じ前提条件が必要です。頂点は異なる有効な番号を指定し、返す流量は容量型に収めます。

一般の上界は $$O(N^2M)$$ 時間、$$O(N+M)$$ 空間です。
