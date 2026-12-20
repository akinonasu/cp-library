---
title: 整数演算の共通部品
documentation_of: //components/integer_arithmetic.hpp
library_category: components/math
---

[整数除算](integer_division.md)・[等比数列の和](geometric_sum.md)・[Kruskal](kruskal.md)・[Bellman-Ford](bellman_ford.md) が使う内部部品です。通常は各ライブラリの公開 API を使ってください。

全て `integer_arithmetic_detail` 名前空間にあります。

| 型・操作 | 内容 |
| --- | --- |
| `integer<T>` | `bool` 以外の組込み整数型および `__int128_t`・`__uint128_t` なら `true` となる `bool` 定数 |
| `add(a, b)` | 同じ型 `T` の `const T&` を 2 つ受け取り、和を `T` で返す |
| `checked_add(a, b)` | `add` と同じ引数・返り値で、固定幅の多倍長整数でも加算結果の範囲を検査する |
| `multiply(a, b)` | 同じ型 `T` の `const T&` を 2 つ受け取り、積を `T` で返す |

`add`・`multiply` は `integer<T>` が `true` の場合、演算結果が `T` に収まらなければ `std::overflow_error` を送出します。それ以外の型はそれぞれ `a + b`・`a * b` を評価し、型自身の演算規則に従います。型の演算が対応していれば `constexpr` で使えます。既定引数はありません。

`checked_add` は `std::numeric_limits<T>` の `is_integer` と `is_bounded` がともに `true` なら、和が `T` の範囲外のときに `std::overflow_error` を送出します。組込み整数型以外の固定幅整数では、0 との比較・同じ型の値の比較と減算も必要です。それ以外は `add` と同じです。

組込み整数型と 128 bit 整数型では各操作が $$O(1)$$ 時間・追加空間です。他の型では、その型の比較・加減算・乗算および返り値の構築に必要な時間・空間を使います。
