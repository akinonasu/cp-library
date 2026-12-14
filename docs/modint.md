---
title: 任意の法の modint
documentation_of: //math/modint.hpp
library_category: math
---

整数を正の法 `m` で割った余りとして保持し、その法で加減乗算・除算する型です。「正規化」は、法で割った余りが同じ 0 以上 `m` 未満の整数へ直すことを指します。

```cpp
#include "lib/math/modint.hpp"
#include <cassert>

int main() {
	using Mint = StaticModint<1000000007>;
	Mint a = -2;
	assert((a * a).val() == 4);
	assert(a.pow(-2) * a.pow(2) == Mint(1));
	DynamicModint<>::set_mod(12);
	DynamicModint<> b = 5;
	assert(b.inv().val() == 5);
}
```

`StaticModint<Mod>` はコンパイル時に法を固定し、`DynamicModint<Id = 0>` は実行時に法を設定します。法は `std::uint32_t` の正の値で、素数・合成数の両方に対応します。動的版の初期の法は 998244353 です。`Id` が異なる型は法を独立に保持します。

法を $$m$$、`pow` の指数を $$n$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `Mint()` / `Mint(x)` | 0／整数を法で正規化して構築。符号付き・符号なし 128 bit 整数まで対応 | $$O(1)$$ |
| `Mint::mod()` | 法を `std::uint32_t` で返す | $$O(1)$$ |
| `DynamicModint<Id>::set_mod(m)` | その `Id` の法を変更。`m >= 1` | $$O(1)$$ |
| `Mint::raw(x)` | `0 <= x < mod()` の `std::uint32_t` を正規化せず格納 | $$O(1)$$ |
| `a.val()` | `0 <= value < mod()` の `std::uint32_t` を返す | $$O(1)$$ |
| `+a` / `-a` / `a+b` / `a-b` / `a*b` / `a/b` | 同じ型の modint の演算。整数との混合演算も可能 | 加減乗算: $$O(1)$$、除算: $$O(\log m)$$ |
| `+=` / `-=` / `*=` / `/=` | 演算して自身への参照を返す | 加減乗算: $$O(1)$$、除算: $$O(\log m)$$ |
| `++a` / `--a` / `a++` / `a--` | 1 の加算・減算 | $$O(1)$$ |
| `==` / `!=` | 正規化された値を比較 | $$O(1)$$ |
| `a.pow(n)` | `std::int64_t` の指数で累乗し、同じ modint 型を返す。負の指数では `a.inv()` を指数の絶対値だけ累乗する。指数 0 なら `Mint(1)` | 正の指数は $$O(\log n)$$、負の指数は $$O(\log \lvert n\rvert + \log m)$$、指数 0 は $$O(1)$$ |
| `a.inv()` | 逆元を同じ型で返す。法と互いに素でないとき `std::domain_error` | $$O(\log m)$$ |
| `>>` / `<<` | `std::int64_t` の入力／正規化された値の出力 | 入出力文字数に比例 |

割り算は除数の逆元を掛けます。負の指数で底と法が互いに素でなければ `std::domain_error` を送出します。法 1 のときは全ての値が 0 で、逆元も 0 とします。動的版は、値を利用している間に法を変更しないでください。法の設定変更を別スレッドと同時に行うことはできません。

`StaticModint` の構築・加減乗算・比較・累乗・逆元は定数式でも利用できます。既定の高速な `mint` は [modint998244353](mint.md) を使ってください。`StaticModint` は静的 modint を受け取る畳み込みなどにも渡せます。動的版は、法をコンパイル時定数として要求する API には渡せません。

構築・加減乗算・比較・値の取得・法の設定は $$O(1)$$、逆元・除算は $$O(\log m)$$ 時間です。累乗は正の指数で $$O(\log n)$$、負の指数で $$O(\log \lvert n\rvert + \log m)$$ 時間です。指数 0 は定数時間です。各値の保持と演算の追加空間は $$O(1)$$ です。
