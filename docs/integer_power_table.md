---
title: 整数の K 乗の列挙
documentation_of: //math/integer_power_table.hpp
library_category: math/special_numbers
---

`integer_power_table(int n, int k)` は $$0\le i\le n$$ ごとに $$i^k$$ を 998244353 で割った余りを添字 $$i$$ に格納した長さ $$n+1$$ の `std::vector<mint>` を返します。$$0\le n<998244353$$、$$k\ge 0$$ とし、$$0^0=1$$ とします。

1 項だけ求める場合は [single_integer_power](single_integer_power.md) も使えます。

```cpp
#include "lib/math/integer_power_table.hpp"
#include <cassert>

int main() {
	auto a = integer_power_table(5, 3);
	assert(a[0] == 0 && a[5] == 125);
}
```

$$n$$ 以下の素数の個数を $$\pi(n)$$ とすると、$$k\ge 2$$ で時間計算量は $$O(n+\pi(n)\log k)$$、$$k\le 1$$ では $$O(n)$$ です。特に $$k=n$$ では $$O(n)$$ です。返り値を含む使用空間は $$O(n)$$ です。
