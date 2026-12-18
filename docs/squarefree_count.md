---
title: 無平方数の個数
documentation_of: //math/squarefree_count.hpp
library_category: math/number_theory
---

正の整数のうち、どの素数の二乗でも割り切れないものを無平方数といいます。1 は無平方数に含めます。

```cpp
#include "lib/math/squarefree_count.hpp"
#include <cassert>

int main() {
	assert(squarefree_count(0) == 0);
	assert(squarefree_count(10) == 7); // 1, 2, 3, 5, 6, 7, 10
	assert(squarefree_count(100) == 61);
}
```

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `squarefree_count(std::uint64_t n)` | 1 以上 `n` 以下の無平方数の個数を `std::uint64_t` で返す | $$O(n^{2/5}\log\log n)$$ | $$O(n^{2/5})$$ |

`n` は符号なし 64 bit 整数の全範囲に対応します。`n = 0` なら 0 を返します。2310 と 44100 を周期とする個数の表、2310 と互いに素な剰余の表、小さい入力用の平方数とメビウス関数の表をコンパイル時に作り、読み取り専用で共有します。保持量は合計で約 98 KiB と入力によらず一定です。

## 計算量

メビウス関数を $$\mu$$、$$P=2\cdot3\cdot5\cdot7\cdot11$$ とし、$$F(x)$$ を 1 以上 $$x$$ 以下で $$P$$ のどの素因数の二乗でも割り切れない整数の個数とします。求める個数は次の和です。

$$\displaystyle \sum_{1\le d\le\sqrt n,\ \gcd(d,P)=1}\mu(d)F\!\left(\left\lfloor\frac{n}{d^2}\right\rfloor\right)$$

入力が $$10^7$$ 未満なら、前計算した表でこの和を直接計算します。それ以外では、$$d$$ が $$O(n^{2/5})$$ の範囲では、素数篩と素因数の小さい順の列挙を使います。大きな $$d$$ の寄与は、$$i$$ を $$O(n^{1/5})$$ 以下の正整数として、$$\displaystyle x_i=\left\lfloor\sqrt{n/i}\right\rfloor$$ 以下の $$P$$ と互いに素な整数に対する $$\mu$$ の累積和から求めます。各累積和は約数を $$\sqrt{x_i}$$ の前後で分け、計算済みの値を利用して $$O(\sqrt{x_i})$$ 時間で求められます。合計は $$O(n^{2/5})$$ 時間です。

素数篩を含めて時間は $$O(n^{2/5}\log\log n)$$、追加空間は $$O(n^{2/5})$$ です。
