---
title: Bernoulli 数の第 n 項
documentation_of: //math/single_bernoulli.hpp
library_category: math/special_numbers
---

`single_bernoulli(int n)` は Bernoulli 数 $$B_n$$ を法 $$p=998244353$$ で計算し、`mint` で返します。指数型母関数は $$x/(e^x-1)$$ で、$$B_0=1$$、$$B_1=-1/2$$ の規約です。

引数の範囲は $$0\le n<p-1$$ です。$$n=p-1$$ では分母が $$p$$ の倍数になり、法 $$p$$ で値を定義できません。先頭からまとめて求める場合は [bernoulli_number](bernoulli_number.md) を使えます。

```cpp
#include "lib/math/single_bernoulli.hpp"
#include <cassert>

int main() {
	assert(2 * single_bernoulli(1) == -1);
	assert(2730 * single_bernoulli(12) == -691);
}
```

正の偶数 $$n$$ に対し、冪和多項式 $$F(x)=\displaystyle\sum_{j=1}^{x} j^n-x^n/2$$ は奇関数で、一次の係数が $$B_n$$ です。したがって $$F(x)/x$$ を $$x^2$$ の次数 $$n/2$$ の多項式とみなし、$$x=1,\ldots,n/2+1$$ での値から定数項を補間できます。

$$n<64$$ の偶数にはコンパイル時に計算した 32 項の表を使います。それ以上の偶数では奇数の冪を線形篩で列挙し、偶数の冪は $$2^n$$ の累乗と奇数の冪の積から求めます。補間の計算を区間に分け、各区間の手前までの冪和の寄与を最後に加えます。

正の偶数では時間計算量・追加空間ともに $$O(n)$$ です。$$n=0$$ または奇数なら時間・追加空間ともに $$O(1)$$ です。$$n\ge 3$$ の奇数では 0 を返します。
