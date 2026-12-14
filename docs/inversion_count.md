---
title: 転倒数
documentation_of: //sequence/inversion_count.hpp
library_category: sequence
---

数列の転倒数、すなわち $$i<j$$ かつ $$a_i>a_j$$ を満たす添字の組の個数を返します。同じ値の組は数えません。入力は変更しません。

`inversion_count(a,b)` は、隣り合う2要素を交換して `a` を `b` にする最小回数を返します。同じ値の出現は左から順に対応させ、その行き先の添字列の転倒数を数えます。

```cpp
#include "lib/sequence/inversion_count.hpp"
#include <cassert>
#include <functional>
#include <vector>

int main() {
	std::vector<int> a{3, 1, 2, 1};
	assert(inversion_count(a) == 4);
	assert(inversion_count(a, std::greater<>{}) == 1);

	std::vector<int> b{1, 1, 3, 2};
	assert(inversion_count(a, b) == 3);
	assert(inversion_count(a, std::vector<int>{1, 1, 3, 3}) == -1);
}
```

同じ長さの入力の列長を $$n$$ とします。

| 操作 | 内容・返り値 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `inversion_count(a,compare = std::less<>{})` | `i < j` かつ `compare(a[j],a[i])` の組数を `std::int64_t` で返す | $$O(n\log n)$$ | $$O(n)$$ |
| `inversion_count(a,b)` | `a` を `b` に変える隣接交換の最小回数を `std::int64_t` で返す。長さまたは各値の個数が異なれば `-1` | $$O(n\log n)$$ | $$O(n)$$ |

空列・長さ 1 の列は 0 です。比較関数は `compare(x,y)` が「指定した順序で `x` は `y` より前に来る」を返すものにします。`compare(x,x)` は `false` とし、`compare(x,y)` と `compare(y,z)` が真なら `compare(x,z)` も真にしてください。また、どちら向きの比較も `false` となる2要素を同値としたとき、`x` と `y`、`y` と `z` が同値なら `x` と `z` も同値となる必要があります。`std::greater<>{}` を指定すると、左の値が右の値より小さい組を数えます。比較関数で同値となる要素同士は、どちらの向きでも数えません。

入力は読み取り専用で、要素数の取得と添字による要素の取得ができる列とし、`vector`・`array`・`span`・`deque`・C 配列などを使えます。要素型に応じた比較関数を指定すれば、コピー不能な要素にも対応します。`vector<bool>` も扱えます。入力の長さは `INT_MAX` 以下とします。この範囲では最大の転倒数も符号付き 64 bit に収まります。

`inversion_count(a,b)` の列は、同じ 64 bit 以下の標準整数型を要素型にします。`vector<int>` と `span<const int>` のようにコンテナ型は異なっていても構いません。重複や負の値を扱えます。入力は変更しません。両方が空、または同じ列なら 0 です。

どちらの操作も時間は $$O(n\log n)$$、追加空間は $$O(n)$$ です。1 列版は単調非減少・単調非増加なら $$O(n)$$ 時間・$$O(1)$$ 追加空間です。2 列版は同じ列なら $$O(n)$$ 時間・$$O(1)$$ 追加空間、長さが異なれば $$O(1)$$ 時間・追加空間です。空列の処理も定数時間・定数空間です。比較と添字による要素取得を $$O(1)$$ とします。

1 列版では、空でない列が指定した比較順で単調非減少または狭義単調減少なら、比較関数の呼び出しは $$n-1$$ 回です。
