---
title: Sequence Span
documentation_of: //components/sequence_span.hpp
library_category: components/string
---

文字列と配列を同じ手順で走査するための内部部品です。以下は `sequence_span_detail` 名前空間の関数で、引数に既定値はありません。

```cpp
#include "lib/components/sequence_span.hpp"
#include <cassert>

int main() {
    auto s = sequence_span_detail::view("abc");
    assert(s.size() == 3);
    assert(sequence_span_detail::less(s[0], s[1]));
}
```

- `view(s)` は `std::string_view`、`std::vector<T, Allocator>`、固定長・動的長の `std::span<T>` または `std::span<const T>` から、同じ範囲を参照する `std::span<const T>` を返します。文字列では `T` は `char` です。要素数は `INT_MAX` 以下とし、`vector<bool>` は対象外です。空列も扱えます。重複や NUL を含め、要素は変換しません。参照先の破棄・再確保後は使えません。
- `less(x,y)` は同じ型の 2 要素について `x` が `y` より小さいかを `bool` で返します。`char` は `unsigned char` に変換して比較し、他の型では `x < y` を使います。等しい場合は `false` です。

各操作は $$O(1)$$ 時間・追加空間です。要素の比較は定数時間とします。長さを指定せずに C 文字列を `string_view` に変換する場合、別途、最初の NUL までの長さに比例する時間がかかります。
