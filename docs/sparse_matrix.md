---
title: 疎行列（CSR）
documentation_of: //math/sparse_matrix.hpp
library_category: math/linear_algebra
---

`SparseMatrix<T>` は非零成分だけを行ごとにまとめて保存します。行・列・値の 3 つ組から構築し、行列とベクトルの積や転置に使えます。

```cpp
#include "lib/math/sparse_matrix.hpp"
#include <cassert>
#include <vector>

int main() {
	SparseMatrix<int> a(2, 3, { {1, 1, 4}, {0, 2, 5}, {0, 2, -2} });
	assert(a.nnz() == 2 && a(0, 2) == 3 && a(1, 2) == 0);
	std::vector<int> x{1, 2, 3}, y{2, 1};
	assert((a * x == std::vector<int>{9, 8}));
	assert((a.multiply_transpose(y) == std::vector<int>{0, 4, 6}));
	assert(a.transpose() * y == a.multiply_transpose(y));
}
```

行数を $$n$$、列数を $$m$$、入力の 3 つ組の個数を $$k$$、構築後の非零成分数を $$s$$ とします。いずれも非負の `int` です。行・列の添字は $$0\le i<n$$、$$0\le j<m$$ とします。`values` は `std::vector<SparseMatrix<T>::Triplet>` で、`Triplet` は `std::tuple<int,int,T>` の別名です。各要素は `(i,j,値)` の順に指定し、入力の並び順は自由です。

同じ位置の値は入力順に加算し、合計が 0 の位置は保存しません。指定のない位置は 0 です。行や列の数が 0 のときは `values` を空にします。構築後は成分を変更できません。

第 $$i$$ 行の非零成分数を $$d$$ とします。空間には返り値と構築した行列を含みます。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `SparseMatrix<T>()` | 0 行 0 列の行列 | $$O(1)$$ | $$O(1)$$ |
| `SparseMatrix<T>(n)` | $$n$$ 次の零行列 | $$O(n)$$ | $$O(n)$$ |
| `SparseMatrix<T>(n,m,values = { })` | $$n\times m$$ の行列を構築 | $$O(n+m+k)$$ | $$O(n+m+k)$$ |
| `rows()` / `cols()` / `nnz()` | 行数・列数・非零成分数を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `empty()` | 行数または列数が 0 かを `bool` で返す | $$O(1)$$ | $$O(1)$$ |
| `a[i]` | 第 $$i$$ 行の非零成分を列番号の昇順に参照する `std::span<const std::pair<int,T>>` | $$O(1)$$ | $$O(1)$$ |
| `a(i,j)` | 指定した成分を `T` で返す | $$O(\log d)$$ | $$O(1)$$ |
| `transpose()` | 転置行列を `SparseMatrix<T>` で返す | $$O(n+m+s)$$ | $$O(m+s)$$ |
| `a * x` | 長さ $$m$$ の `std::vector<T>` に対し $$Ax$$ を長さ $$n$$ の `std::vector<T>` で返す | $$O(n+s)$$ | $$O(n)$$ |
| `multiply_transpose(x)` | 長さ $$n$$ の `std::vector<T>` に対し $$A^\mathsf{T}x$$ を長さ $$m$$ の `std::vector<T>` で返す | $$O(n+m+s)$$ | $$O(m)$$ |

`a[i]` の各要素は列番号と値の組で、その行に非零成分がなければ空です。元の行列を破棄・代入した後は参照を使えません。`a(i,j)` は $$d\le 1$$ なら定数時間です。行数・列数とも正なら零行列でも `empty()` は `false` です。転置も積も元の行列を変更しません。

`T` にはデフォルト構築・0 からの構築・等値比較・加算ができる型を使います。積にはさらに乗算が必要で、0 を掛けた結果は 0 とします。整数型では途中の値も型の範囲に収めてください。

要素の演算を定数時間として、保持空間は $$O(n+s)$$ です。`values` が空なら構築時間・空間は $$O(n)$$、空でなければ $$O(n+m+k)$$ です。行の非零成分の列挙は $$O(d)$$ 時間、通常の積は $$O(n+s)$$ 時間、転置および転置行列との積は $$O(n+m+s)$$ 時間です。
