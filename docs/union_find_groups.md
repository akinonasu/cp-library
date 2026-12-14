---
title: Union Find の成分列挙
documentation_of: //components/union_find_groups.hpp
library_category: components/data_structure
---

[dsu](dsu.md)、[永続 Union Find](persistent_union_find.md)、[Rollback Union Find](rollback_union_find.md) の内部部品です。頂点数を $$n$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `groups(parent,components,root_order)` | 親配列と成分数から、成分ごとの頂点を昇順に並べた `vector<vector<int>>` を返す | 時間・結果を含む追加空間とも $$O(n)$$ |

頂点番号は `[0,n)` です。根には成分サイズの負値、それ以外には親の頂点番号を格納します。`root_order` が真なら代表頂点、偽なら各成分の最小頂点の昇順で返します。頂点数 0 なら結果は空です。
