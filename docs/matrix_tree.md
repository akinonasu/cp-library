---
title: Matrix Tree Theorem
documentation_of: //graph/matrix_tree.hpp
library_category: graph/spanning_tree
---

行列木定理を使い、無向グラフの全域木や、根を指定した有向全域木を数えます。辺に重みがある場合は、各全域木に含まれる辺の重みを掛け合わせ、その値を全域木について合計します。既定の重みは 1 です。

```cpp
#include "lib/graph/matrix_tree.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
	MatrixTree<> triangle(3);
	triangle.add_edge(0, 1);
	triangle.add_edge(1, 2);
	triangle.add_edge(2, 0);
	assert(triangle.count() == 3);
	assert(triangle.count_all() == std::vector<mint>(3, 3));

	using Tree = MatrixTree<long long>;
	std::vector<Tree::Edge> edges{ {0, 1}, {1, 2}, {2, 0}, {2, 3, 5} };
	assert(Tree::count_undirected(4, edges) == 15);

	MatrixTree<long long> graph(3);
	graph.add_directed_edge(0, 1, 2);
	graph.add_directed_edge(1, 2, 3);
	graph.add_directed_edge(0, 2, 5);
	assert(graph.count(0) == 16); // 根 0 から出る木。2×3 + 2×5
	assert(graph.count(2) == 0);
	assert(std::move(graph).count(2, true) == 21); // 根 2 に向かう木。3×2 + 3×5
}
```

## 使い方

`MatrixTree<T = mint>` の頂点数を $$n$$ とします。$$n \ge 1$$ とし、頂点番号 `u`、`v`、`root` はいずれも `int` 型で範囲は `[0,n)` です。辺の重み `weight` は `T` 型です。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `MatrixTree<T>(int n)` | 辺のないグラフを作る | $$O(n^2)$$ | $$O(n^2)$$ |
| `add_edge(u, v, weight = T(1))` | 無向辺を 1 本追加する。戻り値は `void` | $$O(1)$$ | $$O(1)$$ |
| `add_directed_edge(u, v, weight = T(1))` | `u` から `v` への有向辺を 1 本追加する。戻り値は `void` | $$O(1)$$ | $$O(1)$$ |
| `count(root = 0, bool toward_root = false)` | 根を指定し、全域木の重みの総和を `T` で返す | $$O(n^3)$$ | $$O(n^2)$$ |
| `std::move(graph).count(root = 0, bool toward_root = false)` | 同じ値を返し、非 const の `graph` を頂点 0 だけのグラフにする | $$O(n^3)$$ | 体では $$O(n)$$、整数では $$O(n^2)$$ |
| `count_all(bool toward_root = false)` | 各頂点を根とした集計値を頂点番号順に `std::vector<T>` で返す。体のみ | $$O(n^3)$$ | $$O(n^2)$$ |

`toward_root = false` なら根から全頂点に到達できる木、`true` なら全頂点から根に到達できる木を数えます。無向辺だけの場合は根と向きによらず同じ値です。混在する場合、無向辺はどちらの向きにも使えます。

自己ループは無視し、多重辺は別々の辺として扱います。重みが 0 や負の辺も追加できます。全域木がなければ 0、頂点が 1 個なら辺のない木の重みとして 1 を返します。通常の `graph.count()` はグラフを変更しないため、根や向きを変えて再計算したり、辺を追加したりできます。

`count_all(toward_root)` はグラフを変更しません。返り値の要素 `r` は `count(r, toward_root)` と同じ値です。

## 無向グラフの辺リストから数える

`MatrixTree<T>::count_undirected(int n, std::span<const Edge> edges)` は無向全域木の重みの総和を `T` で返す静的関数です。`MatrixTree<T>::Edge` は両端 `int u, v` と重み `T weight` をこの順に持ち、重みを省略すると 1 です。頂点番号と辺の扱いは `add_edge` と同じです。辺が空の場合を含め、非連結なら 0、頂点が 1 個なら 1 を返します。

辺数を $$m$$ とし、$$n,m$$ はともに `INT_MAX / 2` 以下とします。点双連結成分ごとに計算するため、関節点で小さな成分に分かれる場合に適しています。橋の両端も 1 成分とします。

## 重みの型

既定の `mint` は法 998244353 で計算します。ほかに素数を法とする modint などの体や、符号付き整数型を指定できます。法を実行時に設定する場合は、重みを作る前に設定し、集計が終わるまで変更しないでください。体では 0、1 からの構築、零判定、加算・符号反転・乗算・除算が必要で、加算と乗算には複合代入も使います。浮動小数点型では丸め誤差が生じるため、個数を正確に求める場合は整数型か modint を使ってください。

符号付き整数型では、重みの符号反転、辺の重みの累積和とその符号反転、返り値が `T` の範囲に収まる必要があります。行列式は Bareiss 法で求め、途中の積・差・商を含めて符号付き 128 bit 整数の範囲に収まることを仮定します。

## 計算量

各演算を定数時間とします。構築から辺の追加、`count` または `count_all` による 1 回の集計までの最悪時間計算量は $$O(m+n^3)$$、使用空間は $$O(n^2)$$ です。辺を追加するたびに重みを行列に集約するため、多重辺が増えても保持する領域は増えません。

`count_undirected` は各点双連結成分の頂点数を $$b_i$$ として、最悪 $$\displaystyle O(n+m+\sum_i b_i^3)$$ 時間、$$\displaystyle O(n+m+\max_i b_i^2)$$ 追加空間です。整数型では各成分での計算に加え、成分ごとの集計値とそれらを順に掛けた途中の値も `T` の範囲に収まる必要があります。
