---
title: Costas Array の構築
documentation_of: //construction/costas_array.hpp
library_category: construction
---

`costas_array(int n)` の返り値は `std::optional<std::vector<int>>` です。

整数 $$n$$ に対し、$$0$$ 以上 $$n$$ 未満の値を 1 回ずつ使う長さ $$n$$ の順列を返します。任意の $$1\le d<n$$ に対し、差 $$p_{i+d}-p_i$$ は $$0\le i<n-d$$ の範囲で相異なります。Welch 構成を使い、$$n+1$$ または $$n+2$$ が素数のときに対応します。長さ 0 なら空列、負の長さや未対応の長さでは `std::nullopt` を返します。未対応でも解が存在する場合があります。

```cpp
#include "lib/construction/costas_array.hpp"
#include <cassert>

int main() {
	const auto result = costas_array(6);
	assert(result && result->size() == 6);
}
```

使う素数を $$q$$、$$q-1$$ の異なる素因数の個数を $$f$$、原始根を見つけるまでに試す候補数を $$g$$ とすると、時間計算量は $$O(n+gf\log q)$$、返り値を含む使用空間は $$O(n)$$、追加空間は $$O(f)$$ です。
