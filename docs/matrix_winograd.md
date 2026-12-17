---
title: Strassen–Winograd 法による行列積
documentation_of: //components/matrix_winograd.hpp
library_category: components/math
---

[行列積（mod 998244353）](matrix_product.md) の内部部品です。通常は `matrix_product(a, b)` を使います。

左辺を $$n\times k$$、右辺を $$k\times m$$ とします。`matrix_detail::winograd::fits(n, k, m)` はこの実装を利用できるかを `bool` で返します。利用できる場合に `Product<T> plan(n, k, m)` を作ります。引数はすべて `int` で、既定引数はありません。以下の配列は 0 始まりの行優先です。

- `T` は `mint` または `unsigned` です。`unsigned` の場合、各要素を $$0$$ 以上 $$998244353$$ 未満にします。
- `plan.left(a)` と `plan.right(b)` は `const T*` からそれぞれ $$nk$$ 個、$$km$$ 個を読み込みます。返り値は `void` です。同じ配列を両方に使えます。
- `unsigned` では `plan.buffer(true)` と `plan.buffer(false)` が左辺用と右辺用の `std::span<unsigned>` を返します。領域を共有するので、一方を埋めて読み込んでから他方を埋めます。
- 両辺の読み込み後に `plan.multiply(emit)` を 1 回呼びます。返り値は `void` です。上から順に `emit(i, row)` が呼ばれ、`i` は $$0\le i<n$$ の行番号、`row` はその呼び出し中だけ有効な長さ $$m$$ の `std::span<const unsigned>` です。`T` が `mint` なら各値は `mint::word` に渡せる内部表現、`unsigned` なら通常の剰余です。

## 計算量

$$N=\max(n,k,m)$$ とします。`fits` と `buffer` は時間・追加空間ともに $$O(1)$$ です。作業領域は $$O(N^2)$$、構築は $$O(N^2)$$ 時間以内、`left` と `right` はそれぞれ $$O(nk)$$、$$O(km)$$ 時間です。`multiply` はコールバックの処理を除き $$O(N^{\log_2 7})$$ 時間、行の取り出しを含め追加空間は $$O(N^2)$$ です。呼び出しをまたぐ共有表はありません。
