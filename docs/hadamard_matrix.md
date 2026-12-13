---
title: Hadamard 行列の構築
documentation_of: //construction/hadamard_matrix.hpp
library_category: construction
---

`hadamard_matrix(int n)` の返り値は `std::optional<std::vector<std::vector<int>>>` です。

次数 $$n$$ を指定し、全成分が $$\pm 1$$ で $$HH^{\mathsf T}=nI$$ を満たす正方行列 $$H$$ を返します。添字は 0 始まりです。Sylvester 構成と Paley 構成を使い、非負整数 $$a$$ と $$p\equiv 3\pmod 4$$ を満たす素数 $$p$$ に対して $$n=2^a$$ または $$n=2^a(p+1)$$ に対応します。それ以外や非正の次数は `std::nullopt` です。未対応の次数でも行列が存在する場合があります。

```cpp
#include "lib/construction/hadamard_matrix.hpp"
#include <cassert>

int main() {
	const auto result = hadamard_matrix(12);
	assert(result && result->size() == 12);
}
```

時間計算量と返り値を含む使用空間は $$O(n^2)$$ です。
