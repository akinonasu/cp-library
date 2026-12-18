---
title: 行列累乗・特性多項式の内部演算
documentation_of: //components/matrix_power.hpp
library_category: components/math
---

固定法の modint 用の行列累乗・特性多項式です。通常は [行列](matrix.md) の `Matrix<T>::pow(k)`・`characteristic_polynomial()` を使います。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `matrix_detail::FrobeniusPower<T>::functional(a,n,k)` | 各行に非零要素が高々 1 個なら累乗を行優先の `optional<vector<T>>` で返す。それ以外は `nullopt` | $$O(n^2+n\log k)$$ |
| `matrix_detail::FrobeniusPower<T>(a,n).run(k)` | 行優先の正方行列の累乗を `optional<vector<T>>` で返す。分解を確認できなければ `nullopt` | $$O(n^3+n^2\log k)$$ |
| `matrix_detail::FrobeniusPower<T>(a,n).characteristic()` | 特性多項式を定数項から順に返す。別の手法を選ぶ場合や分解に失敗した場合は `nullopt` | $$O(n^3)$$ |

`a` は `std::span<const T>` で、要素数は `n*n` とし、各行を左から右へ、上の行から順に並べます。`T` は `mod()` がコンパイル時定数で $$2\le\mathrm{mod}<2^{31}$$、`val()`・`raw()` と四則演算に対応する modint です。

`n` は行列の次数、`k` は `std::uint64_t` の指数です。0 乗は単位行列です。分解を使う `run` と `characteristic` は分解を所定の回数で確認できない場合に `nullopt` を返します。

`run(k, consume = false)` は、既定では同じオブジェクトに対して再度呼び出せます。最後の呼び出しに限り `run(k, true)` とすると、内部に保存した行列の領域を作業用に再利用します。どちらの場合も元の配列 `a` は変更しません。

`functional` では合成数の法も使えます。結果を除いた追加空間は $$O(n)$$ です。その他の操作は素数法専用で、追加空間は $$O(n^2)$$ です。この部品が `nullopt` を返しても、公開側の `Matrix<T>::pow`・`pow_sum`・`characteristic_polynomial()` は別の方法で結果を計算します。

Krylov 基底を作る際に、元のベクトルと消去係数、消去後のベクトルを同じ配列に置きます。先頭から列番号と一致するピボットの部分は、処理中のブロックに必要な分を残し、それより前の領域を消去係数に再利用します。

`run` では、基底を作るときにまとめて消去したブロックを、元と同じ境界で逆順にたどります。ブロック内の逆代入は、そのブロックの前進代入が終わった直後に、消去済みの係数で先頭の行から行います。こうすると後続の行を更新前の状態で参照でき、逆順にたどる際にはブロック間の寄与だけを加えれば済みます。

[行列](matrix.md) の `pow_sum(k)` では、`run<power_sum>(k, true)` で単位行列から $$k-1$$ 乗までの和を求めます。指数が 0 のときの和は零行列です。時間・追加空間は `run(k)` と同じです。

`power_sum(r, k)` は、長さ $$d>0$$ の係数列 `r` が表す多項式 $$x^d-\displaystyle\sum_{i=0}^{d-1}r_i x^i$$ を法とする $$\sum_{i=0}^{k-1}x^i$$ の剰余を、定数項から順に長さ $$d$$ の `std::vector<std::uint32_t>` で返します。時間は $$O(d^2\log k)$$、追加空間は $$O(d)$$ です。
