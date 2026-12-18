---
title: 体の内部演算
documentation_of: //components/field_arithmetic.hpp
library_category: components/math
---

行列と線形漸化式の復元で共有する、加減乗算・0 以外での除算と連続配列の計算です。素数を法とする modint や分数が使えます。

汎用の `Field<T>` は [体の基本演算](field_base.md) と共有しています。

| 操作 | 内容 | 計算量 |
| --- | --- | --- |
| `field_detail::Field<T>` | 通常の型 `T` を使う演算 | 型の定義（実行時処理なし） |
| `field_detail::ModularField<T>` | 固定法の modint を、0 以上法未満の `uint32_t` で扱う演算 | 型の定義（実行時処理なし） |
| `Ops::add(a,b)` / `Ops::mul(a,b)` / `Ops::neg(a)` | 加算・乗算・符号反転 | `ModularField<T>` は $$O(1)$$、`Field<T>` は型 `T` の演算による |
| `Ops::inv(a)` | 逆元 | 奇数の固定法 $$p$$ を使う `ModularField<T>` は $$O(\log p)$$、それ以外は型 `T` の除算による |
| `Ops::dot(a,b,n)` | 長さ `n` の内積 | $$O(n)$$ |
| `Ops::scale(a,n,x)` | `a` の長さ `n` の領域を `x` 倍 | $$O(n)$$ |
| `Ops::axpy(a,b,n,x)` | `a` の長さ `n` の領域に `x*b` を加える | $$O(n)$$ |

`Ops::V` が配列の要素型です。`ModularField<T>` は固定法が $$2\le p<2^{31}$$ の modint 用で、`val()` と `raw()` に対応する型を使います。`inv(a)` は `a * inv(a) == 1` となる値を求める操作なので、そのような値が存在する `a` にだけ使ってください。

AVX2・AVX512 は対応する CPU でのみ使用し、非対応環境では通常の計算に切り替えます。`FIELD_DISABLE_AVX2` を定義すると両方の SIMD 経路を無効にできます。

体の演算を $$O(1)$$ として、配列の各操作は時間 $$O(n)$$、追加空間は $$O(1)$$ です。
