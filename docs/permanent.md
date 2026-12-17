---
title: パーマネント
documentation_of: //math/permanent.hpp
library_category: math/linear_algebra
---

`permanent(a)` は正方行列のパーマネントを要素型 `T` で返します。行列式の展開から置換の符号を取り除いた和です。

```cpp
#include "lib/math/permanent.hpp"
#include <cassert>
#include <vector>

int main() {
	std::vector<std::vector<int>> a = { {1, 2}, {3, 4} };
	assert(permanent(a) == 10);
}
```

`a` は `Matrix<T>` または `std::vector<std::vector<T>>` で表す $$n\times n$$ 行列で、$$0\le n<64$$ とします。添字は 0 始まりです。$$0,\ldots,n-1$$ の置換全体を $$S_n$$ とすると、返り値は

$$\displaystyle \sum_{\sigma\in S_n}\prod_{i=0}^{n-1}a_{i,\sigma(i)}$$

です。空行列なら 1 を返します。等しい行や列も添字ごとに区別し、入力は変更しません。例では $$1\cdot4+2\cdot3=10$$ です。

`T` は 0 と 1 から構築でき、加減算・乗算ができる可換環の型です。除算は使いません。整数型では途中の列和や積、和の累積値も型の範囲に収まるようにします。

Ryser の公式で行の部分集合を Gray code 順に列挙します。要素の演算を定数時間として、時間 $$O(n2^n)$$、追加空間 $$O(n)$$ です。
