---
title: 永続 Union Find
documentation_of: //data_structure/persistent_union_find.hpp
redirect_from:
- /data_structure/persistent/persistent_union_find.hpp.html
- /lightweight/data_structure/persistent/persistent_union_find.hpp.html
library_category: data_structure/persistent
---

過去のバージョンを残したまま連結成分を併合します。更新後も、以前の状態の連結判定・成分サイズをその都度取得できます。操作列が事前に分かる場合は、後述の `OfflinePersistentUnionFind` でまとめて処理できます。更新の取り消しだけなら [Rollback Union Find](rollback_union_find.md) も使えます。

## その都度答えを得る場合

```cpp
#include "lib/data_structure/persistent_union_find.hpp"
#include <cassert>

int main() {
	PersistentUnionFind uf(5);
	assert(uf.size() == 5 && uf.vertex_count() == 5);
	auto v0 = uf.initial_root();
	auto v1 = uf.merge(v0, 0, 1);
	auto v2 = uf.merge(v1, 1, 2);
	auto v3 = uf.merge(v0, 3, 4);
	assert(!uf.same(v0, 0, 1) && uf.same(v2, 0, 2));
	assert(uf.size(v1, 0) == 2 && uf.size(v2, 0) == 3);
	assert(uf.component_count(v3) == 4);
	assert(uf.count(v3) == 4);
}
```

各バージョンは `root_type` の値（ルート）で指定します。各更新は新しいバージョンのルートを返し、引数で指定したバージョンは変更しません。`initial_root()` が最初のバージョンです。ルートをコピーするだけなら時間・追加領域ともに $$O(1)$$ で、任意の過去のバージョンから分岐できます。同じオブジェクトから得たルートだけを渡してください。バージョンごとのノード解放は行いません。オブジェクト自体のコピーは全ノードの複製になります。

以下では、頂点数を $$n$$ とします。

| 操作 | 内容 | 計算量 |
| --- | --- | --- |
| `PersistentUnionFind(n = 0)` | `n` 頂点、辺なしの初期バージョン | $$O(1)$$ |
| `merge(root,a,b)` | `a,b` の成分を併合したバージョンの `root_type`。同一成分なら同じルート | 償却 $$O(\log^2 n)$$ |
| `leader(root,x)` | 成分の代表頂点を `int` で返す | $$O(\log^2 n)$$ |
| `same(root,a,b)` | 同じ成分かを `bool` で返す | $$O(\log^2 n)$$ |
| `size(root,x)` | `x` の成分の頂点数を `int` で返す | $$O(\log^2 n)$$ |
| `count(root)` / `component_count(root)` | 指定したバージョンの連結成分数を `int` で返す同じ操作 | 時間・追加空間とも $$O(1)$$ |
| `size()` / `vertex_count()` | 全頂点数を `int` で返す同じ操作 | 時間・追加空間とも $$O(1)$$ |
| `groups(root)` | 各成分の頂点を昇順に並べた `vector<vector<int>>`。成分は代表頂点の昇順、頂点数 0 なら空 | $$O(n)$$ |

`0 <= n <= INT_MAX`、頂点は `0 <= x < n` とします。`root_type::data` は、そのバージョンの親・成分サイズを持つ永続配列のルートです。`root_type::components` はそのバージョンの連結成分数（`int`）で、孤立した頂点も 1 成分として数えます。返された `root_type` はそのまま保存してください。

`reserve(count)` は全バージョンを合わせたノード数を予約します。`node_count()` は作成済みノード数、`memory_usage()` は予約済みノード領域のバイト数を返します。ルートは再確保後も有効です。値のコピー・演算は定数時間とします。更新時間は領域確保を含む償却計算量です。

全バージョンを合わせた作成済みノード数を $$K$$、確保容量を $$C$$ とすると、保持空間は $$O(C)$$、オブジェクト自体のコピーは $$O(K)$$ 時間・追加空間です。コピー代入には、代入先の旧ノードを破棄する時間も加わります。`initial_root()`・`node_count()`・`memory_usage()` は $$O(1)$$、`reserve(count)` は容量が十分なら $$O(1)$$、再確保時は $$O(K)$$ 時間です。作成済みノード数と `count` は $$2^{32}-2$$ 以下とし、ノードがない場合にもコピー・予約には定数時間かかります。`groups(root)` は結果も含めて $$O(n)$$ 追加空間を使います。

初期構築は時間・領域とも $$O(1)$$、併合・代表取得・連結判定・成分サイズ取得は $$O(\log^2 n)$$ 時間です。併合 1 回の追加領域は $$O(\log n)$$ で、同一成分の併合はノードを作りません。代表取得・連結判定・成分サイズ取得の追加空間は $$O(1)$$ です。頂点数が 0・1 のとき、有効な問い合わせは定数時間です。

## 操作をまとめて処理する場合

```cpp
#include "lib/data_structure/persistent_union_find.hpp"
#include <cassert>

int main() {
	OfflinePersistentUnionFind uf(5);
	uf.reserve(6);
	int v0 = uf.initial_root();
	int v1 = uf.merge(v0, 0, 1);
	int a = uf.query_size(v1, 0);
	int v2 = uf.merge(v1, 1, 2);
	int v3 = uf.merge(v0, 3, 4);
	int b = uf.query_same(v2, 0, 2);
	int c = uf.query_same(v3, 0, 2);
	auto result = uf.solve();
	assert(result[a] == 2 && result[b] == 1 && result[c] == 0);
}
```

`merge` と `query_*` の合計回数を $$q$$ とし、$$0 \le q \le \mathrm{INT\_MAX}$$ とします。頂点数・頂点番号の範囲は通常版と同じです。初期バージョンの番号は 0 です。併合と問い合わせを合わせて 1 番から順に数え、各併合の操作番号が新しいバージョン番号になります。問い合わせはバージョンを作りません。`root` には同じオブジェクトの `initial_root()` または登録済みの `merge` の戻り値を渡します。

各 `query_*` は問い合わせを登録し、結果を参照するための 0 始まりの添字を `int` で返します。`solve()` の後にも操作を追加でき、再度呼ぶと登録済みの操作全体を処理します。

| 操作 | 内容 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `OfflinePersistentUnionFind(n = 0)` | 全頂点が孤立した状態で初期化 | $$O(1)$$ | $$O(1)$$ |
| `reserve(operations)` | 併合と問い合わせの合計 `operations` 件分を予約。非負の `int` を渡す。戻り値は `void` | 再確保時 $$O(q)$$、それ以外は $$O(1)$$ | $$O(\mathrm{operations})$$ |
| `initial_root()` | 初期バージョン番号を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `merge(root,a,b)` | 指定した状態で `a,b` の成分を併合し、新しいバージョン番号を `int` で返す。同一成分でも新しい番号を返す | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `query_same(root,a,b)` | `a,b` が同一成分なら 1、異なれば 0 | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `query_size(root,x)` | `x` の成分の頂点数 | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `query_leader(root,x)` | `x` の成分の代表頂点。併合時は大きい成分の代表を優先し、同数なら `merge` で先に指定した頂点 `a` の側を選ぶ | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `query_component_count(root)` | 孤立頂点を含む連結成分数 | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `solve()` | 問い合わせ順の `vector<int>` を返す。問い合わせがなければ空 | $$O(q\log\min(n,q))$$ | $$O(q)$$ |

予約分を含む操作列の容量を $$C$$ とすると保持空間は $$O(C)$$ です。操作数に対して頂点数が多い場合は、頂点番号を座標圧縮するため、`solve()` の追加空間は結果を含めて $$O(q)$$ です。頂点数が 0・1 の場合は $$O(q)$$ 時間、操作数が 0・1 の場合は定数時間です。
