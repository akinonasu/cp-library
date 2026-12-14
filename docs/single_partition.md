---
title: 分割数の第 n 項
documentation_of: //math/single_partition.hpp
library_category: math/special_numbers
---

`single_partition(int n)` は分割数 $$p(n)$$ を 998244353 で割った余りを `mint` で返します。

$$0\le n<2^{23}$$ とします。正整数の和で $$n$$ を表す方法を、順序を区別せずに数えます。同じ整数を何回でも使えます。空の和を数えるため $$p(0)=1$$ です。

$$E(x)=\displaystyle\prod_{j\ge 1}(1-x^j)$$ とおくと、$$E(x)E(-x)=E(x^2)\left(1+2\displaystyle\sum_{j\ge 1}(-1)^jx^{2j^2}\right)$$ です。$$1/E(x)=E(-x)/(E(x)E(-x))$$ の分母を $$x^2$$ の級数として扱い、逆数を $$\lfloor n/2\rfloor$$ 次まで求めます。

```cpp
#include "lib/math/single_partition.hpp"
#include <cassert>

int main() {
	assert(single_partition(0) == 1);
	assert(single_partition(10) == 42);
}
```

まとめて求める場合は [partition_number](partition_number.md) を使えます。

時間計算量は $$O(n\log n)$$、追加空間は $$O(n)$$ です。 NTT の表と作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。
