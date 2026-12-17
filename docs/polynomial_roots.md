---
title: 有限体上の多項式の根
documentation_of: //fps/polynomial_roots.hpp
library_category: fps
---

```cpp
#include "lib/fps/polynomial_roots.hpp"
#include <cassert>

int main() {
    fps f{-2, 5, -4, 1};
    auto roots = polynomial_roots(f);
    assert(roots == std::vector<mint>({1, 2}));
}
```

`polynomial_roots(f)` は $$f(x)=0$$ を満たす法 998244353 の元をすべて求めます。返り値は `std::vector<T>` で、`val()` の昇順です。重根は 1 回だけ返します。例の $$f(x)=(x-1)^2(x-2)$$ の根は 1 と 2 です。根がない場合や 0 でない定数の場合は空列を返します。

`f` は定数項から係数を並べた `FormalPowerSeries<T>` で、係数型は `mint` など [FPS](https://qandori.github.io/cp-library/fps/fps.hpp.html) が扱える法 998244353 の modint を使います。入力は変更しません。末尾の 0 を除いた係数数を $$1$$ 以上 $$2^{22}$$ 以下とし、零多項式と空列は渡せません。最高次係数は 1 でなくても構いません。

重複する因子を除いてから、変数をランダムに平行移動し、Graeffe 法で根を繰り返し 2 乗します。同じ値に写った根があれば、求まった根の因子を除いて再試行します。乱数によって実行時間が変わります。

入力の係数数を $$n$$ として、期待時間 $$O(n\log^2 n)$$、追加空間 $$O(n)$$ です。NTT などの共有表はこれまでの最大変換長を $$L$$ として $$O(L)$$ の空間を保持します。
