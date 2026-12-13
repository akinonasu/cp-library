---
title: 整数の冪和
documentation_of: //math/power_sum.hpp
library_category: math/combinatorics
---

`power_sum(long long n, int k)` は $$\displaystyle\sum_{i=1}^{n}i^k$$ を 998244353 で割った余りを `mint` で返します。$$n\ge 0$$、$$0\le k<998244352$$ が必要です。$$n=0$$ なら 0、$$k=0$$ なら $$n$$ の剰余です。

```cpp
#include "lib/math/power_sum.hpp"
#include <cassert>

int main() {
	assert(power_sum(5, 2) == 55);
	assert(power_sum(0, 0) == 0);
}
```

時間計算量・追加空間ともに $$O(k)$$ です。共有する階乗表の準備は不要です。
