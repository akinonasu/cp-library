---
title: 辞書順最小の巡回シフト
documentation_of: //string/minimum_cyclic_rotation.hpp
library_category: string/substring
---

`minimum_cyclic_rotation(s)` は、長さ $$n$$ の列 `s` を左に巡回シフトして辞書順最小にする移動量を `int` で返します。返り値を $$i$$ とすると、移動後の列は 0 始まりの半開区間 `s[i,n)` と `s[0,i)` をこの順に結合した列です。

```cpp
#include "lib/string/minimum_cyclic_rotation.hpp"
#include <cassert>
#include <string>

int main() {
	std::string s = "baba";
	int i = minimum_cyclic_rotation(s);
	assert(i == 1);
	assert(s.substr(i) + s.substr(0, i) == "abab");
}
```

非空列では $$0\le i<n$$ の範囲から、同じ最小列を得られる最小の $$i$$ を返します。空列では 0 です。入力は変更しません。

引数に既定値はありません。`std::string_view`、`std::vector<T, Allocator>`、固定長・動的長の `std::span<T>` または `std::span<const T>` を指定でき、`vector<bool>` は対象外です。列長は `INT_MAX` 以下としてください。`char` は `unsigned char` の順で比較し、長さを指定した `string_view` では NUL も扱えます。他の要素型では `==` と `<` が整合する全順序を仮定します。

要素の比較を定数時間とすると、時間は $$O(n)$$、追加空間は $$O(1)$$ です。
