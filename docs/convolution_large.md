---
title: "大規模な畳み込み"
documentation_of: //convolution/convolution_large.hpp
library_category: convolution
---

[通常の NTT](convolution_ntt.md) で扱える長さを超えても、指定した素数を法とする畳み込みを求められます。例えば法が 998244353 のとき、出力長が $$2^{23}$$ を超えても使えます。

```cpp
#include "lib/convolution/convolution_large.hpp"
#include "lib/math/modint.hpp"
#include <cassert>
#include <cstdint>
#include <vector>

int main() {
	std::vector<int> a{1, -1, 2}, b{1, 2};
	assert((convolution_large(a, b) == std::vector<std::uint32_t>{1, 1, 0, 4}));
	assert((convolution_large<3>(a, b) == std::vector<std::uint32_t>{1, 1, 0, 1}));

	using M = StaticModint<3>;
	std::vector<M> x(a.begin(), a.end()), y(b.begin(), b.end());
	assert((convolution_large(x, y) == std::vector<M>{1, 1, 0, 1}));
}
```

同じ型の `std::vector<T>` を 2 個、定数項から順に並べて渡します。入力は変更しません。どちらかが空なら空配列を返します。法 $$p$$ は $$3 \le p < 2^{31}$$ の素数とします。

両方が非空のとき、入力長を $$N,M$$ とします。返り値は長さ $$N+M-1$$ で、$$0\le k<N+M-1$$ に対して $$\displaystyle c_k=\left(\sum_{i+j=k} a_i b_j\right)\bmod p$$ です。

$$L=N+M$$、$$D$$ を $$p-1$$ を割り切る最大の 2 の冪、$$H=\min(L,D)$$ とします。

| 操作 | 内容・返り値 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `convolution_large<Mod>(a,b)` | 64 bit 以下の整数列（`bool` を除く）を法 `Mod` で畳み込む。既定の法は 998244353。負の入力も可。返り値は `std::vector<std::uint32_t>` | $$O(L\log H+NM/D)$$ | $$O(L)$$ |
| `convolution_large(a,b)` | 静的 modint の列をその法で畳み込む。要素型 `T` は定数式の `T::mod()`、剰余を返す `x.val()`、剰余から値を作る `T::raw(x)` を備え、`std::vector<T>` を返す | $$O(L\log H+NM/D)$$ | $$O(L)$$ |

長い列は必要に応じて長さ $$D/2$$ ごとに分け、ブロックの組ごとの積を足し合わせます。どちらの操作も時間は $$O(L\log H+NM/D)$$、追加空間は $$O(L)$$ です。$$D$$ が小さい法では、ブロックの組数が増えるため時間がかかります。変換の表は呼び出しごとに作り、共有表はありません。空入力は定数時間です。
