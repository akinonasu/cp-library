---
title: Langford Pairing の構築
documentation_of: //construction/langford_pairing.hpp
library_category: construction
---

`langford_pairing(int n)` の返り値は `std::optional<std::vector<int>>` です。

次数 $$n$$ に対し、1 から $$n$$ までの各整数 $$x$$ が 2 回ずつ現れる長さ $$2n$$ の列を返します。2 個の $$x$$ の間にはちょうど $$x$$ 個の要素があり、添字の差は $$x+1$$ です。$$n\ge 0$$ かつ $$n\bmod 4$$ が 0 または 3 であれば構築できます。次数 0 は空列、構築できないときは `std::nullopt` です。

[Davies の構成法](https://dialectrix.com/langford/ROD-perl.html)を使います。

```cpp
#include "lib/construction/langford_pairing.hpp"
#include <cassert>

int main() {
	const auto result = langford_pairing(7);
	assert(result && result->size() == 14);
}
```

時間計算量は $$O(n)$$、返り値を含む使用空間は $$O(n)$$、返り値を除く追加空間は $$O(1)$$ です。
