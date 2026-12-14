---
title: 指定した深さの祖先
documentation_of: //components/level_ancestor.hpp
library_category: components/tree
---

[Functional Graph](functional_graph.md) が、閉路に入る前の長い移動に使う内部部品です。森の頂点数を $$n$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `build(parent,depth,preorder)` | 根の親を `-1`、深さを 0 とする森を構築し直す。`preorder` は各根の木を順に DFS の行きがけ順で並べた頂点列 | 時間・空間とも $$O(n)$$ |
| `ancestor(preorder_index,depth,k)` | `preorder[preorder_index]` の深さを `depth` として、親を `k` 回たどった頂点を `int` で返す | 最悪 $$O(1)$$ 時間・追加空間 $$O(1)$$ |

3 配列の長さは等しく、頂点番号と `preorder_index` は `[0,n)` です。`k` は `unsigned` で `min_jump <= k <= depth` を満たすものとします。空の森も構築できます。

参考文献は [Linear Level Ancestors](https://www.lrvideckis.com/blog/2024/02/29/linear_level_ancestors.html) です。
