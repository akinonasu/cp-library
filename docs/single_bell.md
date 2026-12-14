---
title: Bell 数の第 n 項
documentation_of: //math/single_bell.hpp
library_category: math/special_numbers
---

`single_bell(int n)` は Bell 数 $$B_n$$ を 998244353 で割った余りを `mint` で返します。

$$0\le n<998244353$$ とします。異なる $$n$$ 個の要素を空でない部分集合に分ける方法を、部分集合どうしの順序を区別せずに数えます。空集合の分割は 1 通りです。第2種 Stirling 数の包除公式をまとめ、$$\displaystyle B_n=\sum_{i=0}^n\frac{i^n}{i!}\sum_{j=0}^{n-i}\frac{(-1)^j}{j!}$$ を計算します。$$0^0=1$$ とします。

```cpp
#include "lib/math/single_bell.hpp"
#include <cassert>

int main() {
	assert(single_bell(0) == 1);
	assert(single_bell(5) == 52);
}
```

まとめて求める場合は [bell_number](bell_number.md) を使えます。

[整数の冪の列挙](integer_power_table.md) を含め、時間計算量・追加空間はともに $$O(n)$$ です。
