---
title: 正方行列の入力と 2 項の線形結合
documentation_of: //components/square_matrix_view.hpp
library_category: components/math
---

[任意 mod の行列式](determinant_mod.md)・[パフィアン](pfaffian.md)・[ハフニアン](hafnian.md)・[パーマネント](permanent.md) で使う `matrix_detail` の内部部品です。

```cpp
#include "lib/components/square_matrix_view.hpp"
#include <cassert>
#include <vector>

int main() {
    std::vector<std::vector<int>> a = { {1, 2}, {3, 4} };
    assert(matrix_detail::square_order(a) == 2);
    matrix_detail::LinearCombination<int> combine(3, -1);
    assert(combine(a[0][1], a[1][1]) == 2);
}
```

- `entry_type<M>` は行列型 `M` の要素型です。`square_order(a)` は `Matrix<T>` または二次元の `std::vector` で表した正方行列の行数を `int` で返します。各行の長さを行数にそろえます。空行列なら 0 です。
- `LinearCombination<T>(x,y)` は係数を保持し、`operator()(a,b)` が `x*a+y*b` を `T` で返します。`T` には加算・乗算ができる型を使います。

行数を $$n$$ とすると、`square_order` は `Matrix` で $$O(1)$$ 時間、二次元の `std::vector` で各行の長さの確認を含めて最悪 $$O(n)$$ 時間です。要素の演算・コピーを定数時間として、線形結合の構築と評価は $$O(1)$$ 時間、各操作の追加空間は $$O(1)$$ です。
