---
title: Lyndon 分解（Duval 法）
documentation_of: //string/lyndon_factorization.hpp
library_category: string/substring
---

空でない列が、自身より短いどの空でない接尾辞よりも辞書順で小さいとき、その列を Lyndon 語と呼びます。`lyndon_factorization(s)` は、列 `s` を辞書順で広義単調減少に並ぶ Lyndon 語に分解し、分割位置を `std::vector<int>` で返します。

```cpp
#include "lib/string/lyndon_factorization.hpp"
#include <cassert>
#include <vector>

int main() {
	auto a = lyndon_factorization("babab");
	assert((a == std::vector<int>{0, 1, 3, 5})); // "b", "ab", "ab"
}
```

列長を $$n$$、分解後の語数を $$k$$ とします。返り値 `a` は 0 から $$n$$ までの分割位置を昇順に並べた長さ $$k+1$$ の配列です。$$0\le i<k$$ に対して、0 始まりの半開区間 `s[a[i],a[i+1])` が一つの語です。等しい語が連続しても一つずつ区切ります。空列では `{0}` を返します。

引数に既定値はありません。`std::string_view`、`std::vector<T, Allocator>`、固定長・動的長の `std::span<T>` または `std::span<const T>` を指定でき、`vector<bool>` は対象外です。列長は `INT_MAX` 以下としてください。`char` は `unsigned char` の順で比較し、長さを指定した `string_view` では NUL も扱えます。他の要素型では `==` と `<` が整合する全順序を仮定します。

要素の比較を定数時間とすると、時間は $$O(n)$$、返り値の空間は $$O(k)$$、それ以外の追加空間は $$O(1)$$ です。
