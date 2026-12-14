---
title: 最大独立集合
documentation_of: //graph/maximum_independent_set.hpp
library_category: graph
---

無向グラフで、どの異なる2頂点の間にも辺がない頂点集合のうち、頂点数が最大のものを1つ求めます。

```cpp
#include "lib/graph/maximum_independent_set.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
	std::vector<std::pair<int, int>> edges{ {0, 1}, {0, 2}, {0, 3} };
	auto answer = maximum_independent_set(4, edges);
	assert((answer == std::vector<int>{1, 2, 3}));
}
```

`maximum_independent_set(int n, std::span<const std::pair<int,int>> edges)` は、選ばれた頂点番号を昇順に並べた `std::vector<int>` を返します。最適解が複数あれば、どれを返すかは未規定です。既定引数はありません。補グラフの最大クリークを求めることと同値です。関連する操作は[最大クリーク](maximum_clique.md)を参照してください。

頂点番号は `[0,n)` です。`0 <= n < INT_MAX` とし、辺数は `INT_MAX / 2` 以下とします。各辺の両端の順序は任意です。自己辺は渡せません。同じ辺を重複して渡しても結果の頂点数は変わりません。孤立点や非連結グラフにも対応します。入力は変更しません。

頂点がなければ空配列を返します。辺がなければ全頂点を返します。

貪欲彩色を使う分枝限定法で厳密解を求めます。大きな連結成分があると、辺の配置によっては探索に非常に時間がかかります。

頂点数を $$n$$、入力辺数を $$m$$ とします。最悪時間は $$O(m+n^2 2^n)$$ です。64 頂点以下では候補集合が1語に収まり、入力を除く使用空間は返り値を含めて $$O(n)$$ です。

65 頂点以上では元のグラフを連結成分に分けます。最大の成分の頂点数を $$c$$、そのビット集合を格納する 64 ビット整数の個数を $$w=\lceil c/64\rceil$$ とすると、最悪時間は $$O(m+nw2^c)$$、返り値を含む追加空間は $$O(n+m+cw)$$ です。事前の準備や呼び出し間で保持する表はありません。
