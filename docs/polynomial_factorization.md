---
title: 有限体上の多項式の因数分解
documentation_of: //fps/polynomial_factorization.hpp
library_category: fps
---

```cpp
#include "lib/fps/polynomial_factorization.hpp"
#include "lib/math/modint.hpp"
#include <cassert>

int main() {
    using T = StaticModint<5>;
    std::vector<T> f{2, 0, 4, 1};
    auto factors = polynomial_factorization(f);
    assert(factors.size() == 2);
    assert(factors[0].first == std::vector<T>({1, 1}) && factors[0].second == 2);
    assert(factors[1].first == std::vector<T>({2, 1}) && factors[1].second == 1);
}
```

`polynomial_factorization(f)` は素数 $$p$$ を法として、非零多項式 `f` を既約多項式の積に分解します。`f` は `std::vector<T>` で、`f[i]` が $$x^i$$ の係数です。入力は変更しません。

返り値は `std::vector<std::pair<std::vector<T>, int>>` です。各要素 `[g,e]` は最高次係数が 1 の既約因子とその重複度を表します。因子の係数も定数項から並べます。各因子は 1 回だけ現れ、次数の昇順、同じ次数では係数の `val()` の列の辞書順です。例では $$f(x)=(x+1)^2(x+2)$$ なので、`{1,1}` の重複度は 2、`{2,1}` の重複度は 1 です。

入力の末尾の 0 は無視します。最高次係数が 1 でない場合は、その係数で全体を割った多項式の因数分解を返します。定数因子は返さず、0 でない定数に対しては空列です。空列と零多項式は渡せません。

`T` は `mint`、`StaticModint<p>`、`DynamicModint<>` など、四則演算、整数からの構築、比較、`mod()`、`raw()`、`val()`、`inv()` を備える modint です。$$p$$ は 32 ビット符号なし整数に収まる素数とし、動的な法は係数の構築前に設定します。標数 2 や導関数が零多項式の場合にも対応します。

Berlekamp 法で因子を分離します。入力の係数数を $$n$$ とし、$$n$$ は `int` に収まるものとします。期待時間 $$O(n^3+n^2\log n\log p)$$、追加空間 $$O(n^2)$$ です。
