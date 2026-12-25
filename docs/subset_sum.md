---
title: 部分和の判定と復元
documentation_of: //math/subset_sum.hpp
library_category: math/combinatorics
---

非負整数列から各要素を高々 1 回選んで作れる和を前計算します。同じ値が複数あれば、それぞれ別の要素として選べます。目標の和ごとに、選んだ要素の添字も復元できます。

```cpp
#include "lib/math/subset_sum.hpp"
#include <iostream>

int main() {
	SubsetSum sums({0, 3, 5, 3});
	std::cout << sums.contains(4) << ' ' << sums.first_prefix(6) << '\n';
	if (auto indices = sums.restore(6)) {
		for (int i : *indices) std::cout << i << '\n';
	}
}
```

出力

```text
0 4
1
3
```

和 4 は作れません。和 6 は先頭から 4 個の要素を使えるときに初めて作れます。添字 1 と 3 の値はどちらも 3 です。

## 使い方

入力の長さを $$n$$、総和を $$S$$、正の要素の最大公約数を $$g$$、復元する添字の個数を $$k$$ とします。正の要素がなければ $$g=1$$ とします。引数に既定値はありません。和 `s` は `int` で指定し、負数や総和を超える値は作れないものとして扱います。

| 操作 | 返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `SubsetSum(std::vector<int> a)` | 入力順に前計算する | $$O(n+S/g)$$ | $$O(n+S/g)$$ |
| `total()` | 総和を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `contains(s)` | 和を作れるかを `bool` で返す | $$O(1)$$ | $$O(1)$$ |
| `first_prefix(s)` | 先頭から何個までの要素で初めて和を作れるかを `int` で返す。作れなければ `-1` | $$O(1)$$ | $$O(1)$$ |
| `restore(s)` | その範囲から選んだ添字の一例を `std::optional<std::vector<int>>` で返す。作れなければ `std::nullopt` | $$O(k)$$ | 出力を含め $$O(k)$$ |

添字は 0 始まりの昇順で、値が 0 の要素は選びません。空入力でも和 0 は作れます。`first_prefix(0)` は 0 で、`restore(0)` は空の配列を含む値です。復元する要素がない場合は時間・追加空間ともに $$O(1)$$ です。

負の要素がある場合は `std::invalid_argument`、長さまたは総和が `INT_MAX` を超える場合は `std::length_error` を送出します。

作れる和はすべて $$g$$ の倍数なので、DP 配列の要素数は $$S/g+1$$ です。例えば `{6, 12, 18}` なら 0 から 36 までの 6 の倍数だけを保持し、配列は 7 要素です。`total()` と各操作の引数には元の値の和を使います。

構築後も入力列と DP 配列に $$O(n+S/g)$$ の空間を使います。全要素が正なら $$n\le S/g$$ なので、構築時間・空間はともに $$O(S/g)$$ です。

[Integer Subset Sum in O(S)](https://codeforces.com/blog/entry/160077)
