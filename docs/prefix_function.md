---
title: Prefix Function（border・周期）
documentation_of: //string/prefix_function.hpp
library_category: string/pattern_matching
---

列の先頭と末尾がどの長さだけ一致するかを求めます。ここでは列自身と空列を除き、接頭辞でも接尾辞でもある列を border と呼びます。両端の出現は重なっても構いません。

```cpp
#include "lib/string/prefix_function.hpp"
#include <cassert>
#include <vector>

int main() {
	assert((prefix_function("ababa") == std::vector<int>{0, 0, 1, 2, 3}));
	assert((borders("ababa") == std::vector<int>{1, 3}));
	assert((periods("ababa") == std::vector<int>{2, 4, 5}));
	assert(minimum_period("ababa") == 2);
}
```

列 `s` の長さを $$n$$ とします。周期とは $$1\le p\le n$$ で、$$0\le i<n-p$$ のすべての $$i$$ に対して `s[i] == s[i+p]` となる $$p$$ です。末尾の繰り返しは途中で切れてもよく、非空列では $$n$$ 自身も周期です。

| 操作 | 返り値 |
| --- | --- |
| `prefix_function(s)` | 長さ $$n$$ の `std::vector<int>`。添字 `i` の値は `s[0,i+1)` の最長 border の長さ。存在しなければ 0 |
| `borders(s)` | `s` 全体のすべての border の長さを昇順に並べた `std::vector<int>`。存在しなければ空配列 |
| `periods(s)` | すべての周期を昇順に並べた `std::vector<int>` |
| `minimum_period(s)` | 最小の周期を `int` で返す。空列では 0 |

添字は 0 始まりで、区間は半開です。長さの一覧に重複はありません。空列では配列を返す関数はいずれも空配列を返します。

引数に既定値はありません。`std::string_view`、`std::vector<T, Allocator>`、固定長・動的長の `std::span<T>` または `std::span<const T>` を指定できます。`T` の `==` は同値関係とし、`vector<bool>` は対象外です。列長は `INT_MAX` 以下としてください。文字列はバイト単位で扱い、`string_view` で長さを指定すれば NUL も含められます。

要素の比較を定数時間とすると、各関数は $$O(n)$$ 時間、返り値を含め $$O(n)$$ 追加空間です。
