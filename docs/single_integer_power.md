---
title: 整数の K 乗の単項計算
documentation_of: //math/single_integer_power.hpp
library_category: math/special_numbers
---

`single_integer_power(long long n, long long k)` は $$n^k$$ を 998244353 で割った余りを `mint` で返します。

底 $$n$$ は負でも構いません。指数は $$k\ge 0$$ とし、$$0^0=1$$ とします。`mint(n).pow(k)` と同じ演算です。

```cpp
#include "lib/math/single_integer_power.hpp"
#include <cassert>

int main() {
	assert(single_integer_power(-3, 3) == -27);
	assert(single_integer_power(0, 0) == 1);
}
```

まとめて求める場合は [integer_power_table](integer_power_table.md) を使えます。

時間計算量は $$O(\log k)$$、追加空間は $$O(1)$$ です。指数 0 なら定数時間です。
