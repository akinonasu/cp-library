---
title: 長さ 4 の閉路数
documentation_of: //graph/counting_c4.hpp
library_category: graph
---

無向グラフで異なる4頂点を通る長さ4の閉路を数えます。閉路を回る向きや始点だけが異なるものは同じとみなします。対角線にあたる辺があっても数えます。

```cpp
#include "lib/graph/counting_c4.hpp"
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

int main() {
	std::vector<std::pair<int, int>> edges{ {0, 1}, {1, 2}, {2, 3}, {3, 0}, {1, 0} };
	assert(count_c4(4, edges) == 2);
	auto counts = count_c4_per_edge(4, edges);
	assert((counts == std::vector<std::int64_t>{1, 2, 2, 2, 1}));
}
```

| 関数 | 返り値 |
| --- | --- |
| `count_c4(n, edges)` | 閉路の総数を `__int128_t` で返す |
| `count_c4_per_edge(n, edges)` | 入力の各辺を含む閉路の個数を `std::vector<std::int64_t>` で返す。要素 `i` は `edges[i]` に対応する |

`n` は `0 <= n < INT_MAX` を満たす頂点数を表す `int`、`edges` は `std::span<const std::pair<int,int>>` です。辺数は `INT_MAX / 2` 以下、頂点番号は `[0,n)` です。既定引数はありません。入力は変更しません。128ビット整数を使える環境が必要です。辺ごとに求める場合は各辺の答えが `std::int64_t` に収まるものとします。

無向辺は1本につき1組で渡します。両端の順序は任意です。平行辺は別の辺として数え、自己ループはどの閉路にも含めません。空グラフや非連結グラフも扱えます。該当する閉路がないとき、総数は0、辺ごとの結果は全要素が0の辺数と同じ長さの配列です。

頂点数を $$n$$、辺数を $$m$$ とすると、どちらも $$O(n+m\sqrt{m})$$ 時間・$$O(n+m)$$ 空間です。次数と頂点番号で順序を付け、各閉路の最大の頂点から出る長さ2の経路を組み合わせます。密な単純グラフでは共通の隣接頂点の数をビット演算で求めます。
