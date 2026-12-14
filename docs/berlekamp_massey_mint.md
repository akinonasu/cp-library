---
title: 線形漸化式の復元（mint 専用）
documentation_of: //fps/berlekamp_massey_mint.hpp
library_category: fps
---

[線形漸化式の復元](berlekamp_massey.md) に、法 998244353 の `mint` 用のオーバーロードを追加します。Linux x86_64 の GCC で AVX2 が使える場合、入力長と更新量に応じて多項式の半 GCD を使います。

```cpp
#include "lib/fps/berlekamp_massey_mint.hpp"

std::vector<mint> a{0, 1, 1, 2, 3, 5, 8, 13};
auto c = berlekamp_massey(a); // {1,1}
```

`berlekamp_massey(a)` は `const std::vector<mint>& a` に対して、最小位数の漸化式の係数を `std::vector<mint>` で返します。先頭から直前の項、2 項前の項の順に対応します。解が複数あればそのうち 1 つを返し、空列や全項が 0 の列には空列を返します。

入力長を $$N$$ とすると、最悪時間は高速経路で $$O(N\log^2 N)$$、一般経路で $$O(N^2)$$、追加空間は $$O(N)$$ です。
