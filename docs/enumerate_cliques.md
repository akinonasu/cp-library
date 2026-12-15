---
title: クリーク列挙
documentation_of: //graph/enumerate_cliques.hpp
library_category: graph
---

無向単純グラフに含まれる空でないクリークを、それぞれ1回ずつ列挙します。孤立点を含め、1頂点の集合も列挙します。頂点数が最大のものを1つだけ求める場合は[最大クリーク](maximum_clique.md)を使えます。

```cpp
#include "lib/graph/enumerate_cliques.hpp"
#include <cassert>
#include <span>
#include <utility>
#include <vector>

int main() {
	std::vector<std::pair<int, int>> edges{ {0, 1}, {2, 0}, {1, 2} };
	auto cliques = enumerate_cliques(4, edges);
	assert(cliques.size() == 8);

	std::vector<int> count(5);
	enumerate_cliques(4, edges, [&](std::span<const int> c) {
		++count[c.size()];
	});
	assert((count == std::vector<int>{0, 4, 3, 1, 0}));
}
```

| 関数 | 内容・返り値 |
| --- | --- |
| `enumerate_cliques(n, edges, visit)` | 各クリークについて `visit(c)` を呼ぶ。返り値は `void` |
| `enumerate_cliques(n, edges)` | 全クリークの頂点列を `std::vector<std::vector<int>>` で返す |

`n` は頂点数を表す `int`、`edges` は `std::span<const std::pair<int,int>>` です。既定引数はありません。頂点番号は `[0,n)` とし、`0 <= n < INT_MAX`、辺数は `INT_MAX / 2` 以下とします。無向辺の両端の順序は任意です。自己辺と多重辺には対応しません。`(u,v)` と `(v,u)` の両方を渡す場合も多重辺です。

非連結グラフも扱えます。頂点数が0のときは `visit` を呼ばず、配列を返す形式では空配列になります。辺がないときは1頂点の集合だけを列挙します。

`visit` は `std::span<const int>` を1個受け取る関数などを指定します。返り値は使いません。`c` が参照する頂点列は呼び出し中だけ有効です。後で使う場合は要素をコピーしてください。配列を返す形式では各列をそのまま保持できます。入力は変更しません。列挙中は入力を書き換えないでください。

頂点列は昇順とは限りません。2頂点以上の列 `c` を訪問する時点では、長さが `c.size() - 1` の列で直近に訪問したものが、ちょうど `c` の末尾を除いた列です。各長さで最後に計算した値を記録しておくと、そこに `c.back()` を加えたときの値を計算できます。それ以外の列挙順は未規定です。

頂点数を $$n$$、辺数を $$m$$、縮退度（空でない部分グラフの最小次数の最大値）を $$d$$、列挙するクリーク数を $$C$$、各クリークの頂点数の合計を $$S$$ とします。頂点数が0のときは $$d=0$$ とします。最大 $$d+1$$ 頂点の集合を表す64ビット整数の個数を $$w=\lceil(d+1)/64\rceil$$ とします。

- コールバック版は `visit` の処理を除いて $$O(n+md+Cw)$$ 時間、$$O(n+m)$$ 作業空間です。
- 配列を返す形式は $$O(n+md+Cw+S)$$ 時間、返り値を含めて $$O(n+m+S)$$ 追加空間です。

呼び出し前の準備や呼び出し間で保持する表はありません。完全グラフでは $$C=2^n-1$$ となるので、結果をすべて保存する必要がなければコールバック版を使ってください。
