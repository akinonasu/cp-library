---
title: 素数計数
documentation_of: //math/prime_count.hpp
library_category: math/number_theory
redirect_from:
- /math/number_theory/prime_count.hpp.html
- /lightweight/math/number_theory/prime_count.hpp.html
---

```cpp
#include "lib/math/prime_count.hpp"

auto a = prime_count(10);             // 4: 2, 3, 5, 7
auto b = prime_count(100000000000ULL); // 4118054813
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `prime_count(n)` | `n` 以下の素数の個数を `std::uint64_t` で返す | $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$ |

`n` は非負の `std::uint64_t` です。上限自身を含み、`prime_count(0)` と `prime_count(1)` は 0、`prime_count(2)` は 1 です。[素数篩](https://qandori.github.io/cp-library/math/prime_sieve.hpp.html)の `prime_sieve(n)` は `n` 未満を列挙するため、上限の扱いが異なります。

全ての素数を列挙せずに個数を計算します。返り値は整数演算で確定するため、浮動小数点の丸めによる数え違いはありません。

呼び出し間で共有する可変状態は持たず、呼び出しごとに必要な領域を確保して終了時に解放します。64 bit 全域に対応しますが、計算時間とメモリは入力に応じて増えます。特に最大値付近では数十 GB の作業領域を必要とするため、実用上の上限は環境の資源に依存します。x86-64 環境では $$n=10^{11}$$ での主要配列の合計は約 0.3 MiB です。

時間は $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$、追加空間は $$\displaystyle O(\sqrt n)$$ です。`n < 2` では定数時間で終了します。
