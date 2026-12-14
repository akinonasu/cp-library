---
title: 成長する木の辺の縮約
documentation_of: //components/incremental_tree_union.hpp
library_category: components/tree
---

[General Matching](general_matching.md) の探索木で、葉の追加と親辺の縮約を扱う内部部品です。頂点番号の上限を $$n$$ とします。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `IncrementalTreeUnion(n)` | 根 0 だけを持つ木を作る。頂点番号は `[0,n]` | $$O(n)$$ |
| `reset()` | 根 0 だけの状態に戻す。頂点番号の上限は構築時と同じ | $$O(n)$$ |
| `grow(p,v)` | 追加済みの頂点 `p` の子として未追加の `v` を追加する | 償却 $$O(1)$$ |
| `link(v)` | 根以外の頂点 `v` とその親を同じ成分にする | $$O(1)$$ |
| `find(v)` | 成分内で根に最も近い頂点を `int` で返す。未追加なら `v` | 償却 $$O(1)$$ |

初期化または `reset()` の後、次の `reset()` までの操作数を $$q$$ とすると、初期化または `reset()` を含む合計時間は $$O(n+q)$$、使用空間は $$O(n)$$ です。
