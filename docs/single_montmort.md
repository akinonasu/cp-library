---
title: Montmort 数の第 n 項
documentation_of: //math/single_montmort.hpp
library_category: math/special_numbers
---

長さ $$n$$ の順列のうち、どの位置でも値と添字が一致しないものの個数を返します。$$n\ge 0$$ とし、空順列は 1 通りです。

- `single_montmort(long long n)` は 998244353 を法として `mint` で返します。
- `single_montmort(long long n, int mod)` は正の整数 `mod` で割った余りを `int` で返します。合成数も指定でき、法 1 では 0 です。

法を $$m$$、$$r=n\bmod m$$ とします。Montmort 数 $$D_i$$ に対して $$a_i=(-1)^iD_i$$ とおくと $$a_0=1,\ a_i=1-ia_{i-1}$$ です。法の倍数の位置では $$a_i\equiv 1\pmod m$$ に戻るため、$$r$$ 項分で計算できます。法 998244353 では、長い区間の更新を一次関数の合成としてまとめ、等間隔の点での多項式補間を使います。

```cpp
#include "lib/math/single_montmort.hpp"
#include <cassert>

int main() {
	assert(single_montmort(5) == 44);
	assert(single_montmort(5, 6) == 2);
}
```

まとめて求める場合は [montmort_number](montmort_number.md) を使えます。

どちらの形式でも法 998244353 なら時間計算量は $$O(\sqrt r\log r)$$、追加空間は $$O(\sqrt r)$$ です。それ以外の法では $$O(r)$$ 時間、$$O(1)$$ 追加空間です。$$r=0$$ では定数時間・定数空間です。 NTT の表と作業領域は同じ変換長で再利用し、保持量は使用した最大変換長に対して線形です。
