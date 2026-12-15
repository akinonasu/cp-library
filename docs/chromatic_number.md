---
title: 彩色数・最小頂点彩色
documentation_of: //graph/chromatic_number.hpp
library_category: graph
---

無向グラフの隣接する頂点を異なる色で塗るときの最小色数（彩色数）を求めます。各頂点の色も復元できます。

```cpp
#include "lib/graph/chromatic_number.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
	std::vector<std::pair<int, int>> edges{ {0, 1}, {1, 2}, {2, 0}, {2, 3} };
	assert(chromatic_number(5, edges) == 3);
	auto color = minimum_vertex_coloring(5, edges);
	for (int x : color) assert(0 <= x && x < 3);
	for (auto [u, v] : edges) assert(color[u] != color[v]);
}
```

| 関数 | 返り値 |
| --- | --- |
| `chromatic_number(n, edges)` | 彩色数を `int` で返す |
| `minimum_vertex_coloring(n, edges)` | 最小色数での彩色を長さ `n` の `std::vector<int>` で返す。要素 `v` は頂点 `v` の色番号 |

`n` は頂点数を表す `int` で、0 以上 64 以下です。`edges` は `std::span<const std::pair<int,int>>` で、各要素 `(u,v)` は頂点番号 `[0,n)` の異なる 2 頂点を結ぶ無向辺です。自己辺は渡せません。同じ辺を重ねて渡しても、両端を入れ替えて渡しても結果の色数は変わりません。どちらの関数も既定引数はなく、入力を変更しません。

彩色数を `k` とすると、色番号は `[0,k)` です。最適解が複数ある場合はそのうちの 1 つを返します。非連結グラフや孤立点にも対応します。`n = 0` では彩色数は 0 で、彩色は空配列です。頂点が 1 個以上あり辺がない場合は全頂点を色 0 で塗ります。

両関数とも厳密解を求めます。グラフを関節点でブロック（点双連結成分）に分けると、グラフ全体の彩色数は各ブロックの彩色数の最大値です。橋は両端の 2 頂点、孤立点は 1 頂点のブロックとして扱います。彩色を復元するときは、共有する関節点の色が一致するように、各ブロックの色番号を入れ替えます。

頂点数を $$n$$、入力の辺数を $$m$$、各ブロックの頂点数を $$b_i$$、$$k$$ 要素の集合の分割数（ベル数）を $$B_k$$ とします。両関数とも最悪 $$\displaystyle O\left(m+\sum_i b_i^2 B_{b_i}\right)$$ 時間・$$O(n)$$ 空間です。空間には返り値と再帰スタックを含みます。森林では $$O(n+m)$$ 時間です。全体が 1 ブロックのときは最悪 $$O(m+n^2 B_n)$$ 時間となり、64 頂点以内でも時間がかかる場合があります。
