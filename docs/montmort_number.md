---
title: Montmort 数（完全順列の個数）の列挙
documentation_of: //math/montmort_number.hpp
library_category: math/special_numbers
---

長さ $$i$$ の順列で、すべての位置で値と添字が異なるものを数えます。$$n\ge 0$$ とし、長さ $$n+1$$ の列の添字 $$0\le i\le n$$ に個数を格納します。空順列は 1 通りです。

- `montmort_number<T = mint>(int n)` は `std::vector<T>` を返します。既定は 998244353 を法とする `mint` です。整数からの構築、加算、乗算、符号反転が必要です。固定幅整数では中間値を含めて型に収まる範囲で使ってください。
- `montmort_number(int n, int mod)` は正の整数 `mod` で割った余りを `std::vector<int>` で返します。合成数にも対応し、法 1 ならすべて 0 です。

1 項だけ求める場合は [single_montmort](single_montmort.md) も使えます。

```cpp
#include "lib/math/montmort_number.hpp"
#include <cassert>

int main() {
	assert(montmort_number(5)[5] == 44);
	assert(montmort_number(5, 6)[5] == 2);
}
```

いずれも算術演算 $$O(n)$$ 回、固定幅型では時間計算量と返り値を含む使用空間は $$O(n)$$、追加空間は $$O(1)$$ です。
