---
title: 等比数列上の多項式補間
documentation_of: //fps/interpolate_geometric.hpp
library_category: fps
---

```cpp
#include "lib/fps/interpolate_geometric.hpp"
#include <cassert>

int main() {
    std::vector<mint> ys{6, 17, 57};
    auto f = interpolate_geometric(ys, 1, 2);
    assert(f == fps({1, 2, 3}));
}
```

`interpolate_geometric(ys,a,r)` は、初項 `a`、公比 `r` の等比数列上での値から多項式を復元します。`ys` は長さ $$n\le 2^{22}$$ の `std::vector<T>`、`a,r` は `T` です。係数型は `mint` など [FPS](https://qandori.github.io/cp-library/fps/fps.hpp.html) が扱える法 998244353 の modint を使います。入力は変更しません。

返り値は $$0\le i<n$$ で $$f(ar^i)=y_i$$ を満たす次数 $$n$$ 未満の `FormalPowerSeries<T>` です。定数項から順に、末尾の 0 を含めて $$n$$ 係数を返します。例では $$f(1)=6,f(2)=17,f(4)=57$$ から $$1+2x+3x^2$$ を復元します。

空の `ys` には空列、1 点にはその値だけの定数多項式を返します。2 点以上では評価点が法上で相異なる必要があります。すなわち $$a\ne 0$$ で、公比が 0 なら 2 点に限り、点は $$a,0$$ です。公比が 0 以外なら $$1\le i<n$$ で $$r^i\ne 1$$ とします。$$r^n=1$$ でも構いません。

時間 $$O(n\log n)$$、追加空間 $$O(n)$$ です。NTT の共有表はこれまでの最大変換長を $$L$$ として $$O(L)$$ の空間を保持します。
