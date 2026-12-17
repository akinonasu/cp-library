---
title: 等比数列上の多点評価
documentation_of: //fps/multipoint_eval_geometric.hpp
library_category: fps
---

```cpp
#include "lib/fps/multipoint_eval_geometric.hpp"
#include <cassert>

int main() {
    fps f{1, 2, 3};
    auto ys = multipoint_eval_geometric(f, 1, 2, 3);
    assert(ys == std::vector<mint>({6, 17, 57}));
}
```

`multipoint_eval_geometric(f,a,r,m)` は初項 `a`、公比 `r` の等比数列の先頭 `m` 点で多項式 `f` を評価します。返り値は長さ `m` の `std::vector<T>` で、$$0\le i<m$$ に対して $$y_i=f(ar^i)$$ です。例では $$1+2x+3x^2$$ を $$1,2,4$$ で評価します。

`f` は定数項から係数を並べた `FormalPowerSeries<T>`、`a,r` は `T`、`m` は非負の `int` です。係数型は `mint` など [FPS](https://qandori.github.io/cp-library/fps/fps.hpp.html) が扱える法 998244353 の modint を使います。入力は変更しません。

点の重複を許し、同じ点の値も指定した位置ごとに返します。`r=0` では先頭の点が `a`、残りは 0 です。`a=0` では全点が 0 です。空の `f` は零多項式とし、`m=0` では空列を返します。係数数を $$n$$、点数を $$m$$ とし、$$n+m-1\le 2^{23}$$ の範囲で使います。

Chirp Z 変換を使い、時間 $$O((n+m)\log(n+m))$$、追加空間 $$O(n+m)$$ です。NTT の共有表はこれまでの最大変換長を $$L$$ として $$O(L)$$ の空間を保持します。
