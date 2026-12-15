---
title: dsu（Union-Find）
documentation_of: //data_structure/dsu.hpp
redirect_from:
- /data_structure/union_find.hpp.html
- /lightweight/data_structure/union_find.hpp.html
- /data_structure/union_find/union_find.hpp.html
- /lightweight/data_structure/union_find/union_find.hpp.html
library_category: data_structure/union_find
---

無向グラフに辺を追加しながら、2 頂点が同じ連結成分にあるかを判定します。各成分を代表する頂点を代表元と呼びます。

```cpp
#include "lib/data_structure/dsu.hpp"
#include <cassert>

int main() {
	dsu uf(5);
	int root = uf.merge(0, 2);
	assert(uf.same(0, 2) && !uf.same(0, 1));
	assert(uf.leader(2) == root && uf.size(2) == 2);
	assert(uf.merge(2, 0) == root);
	assert(uf.groups().size() == 4);
}
```

[AtCoder Library の dsu](https://atcoder.github.io/ac-library/production/document_ja/dsu.html) と同じ操作を使えます。両方を読み込む場合は、このライブラリの型を `::dsu`、AtCoder Library の型を `atcoder::dsu` と書けます。

頂点数を $$n$$ とします。`n` は非負の `int` で、構築後は固定です。頂点 `a`、`b` はいずれも `[0,n)` の `int` です。$$\alpha(n)$$ は逆アッカーマン関数です。

| 操作 | 内容・返り値 | 時間 |
| --- | --- | --- |
| `dsu()` | 頂点数 0 で構築する | $$O(1)$$ |
| `dsu(n)` | 各頂点が独立した状態で構築する | $$O(n)$$ |
| `merge(a,b)` | 2 頂点の成分を併合し、併合後の代表元を `int` で返す。既に同じ成分ならその代表元を返す | 償却 $$O(\alpha(n))$$ |
| `same(a,b)` | 2 頂点が同じ成分に属するかを `bool` で返す | 償却 $$O(\alpha(n))$$ |
| `leader(a)` | 頂点 `a` の成分の代表元を `int` で返す | 償却 $$O(\alpha(n))$$ |
| `size(a)` | 頂点 `a` の成分の頂点数を `int` で返す | 償却 $$O(\alpha(n))$$ |
| `groups()` | 全成分の頂点一覧を `std::vector<std::vector<int>>` で返す。頂点数 0 なら空配列を返す | $$O(n)$$ |

併合後の代表元は、併合前の 2 つの代表元のいずれかです。この実装の `groups()` は成分を代表元の昇順に、各成分の頂点を頂点番号の昇順に並べます。コピーしたオブジェクトは独立に更新できます。

本体の使用空間は $$O(n)$$ です。併合・検索の追加空間は $$O(1)$$、`groups()` の追加空間は返り値を含めて $$O(n)$$ です。
