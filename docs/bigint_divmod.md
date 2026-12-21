---
title: "10 進文字列の多倍長整数除算"
documentation_of: //math/bigint_divmod.hpp
library_category: math
---

符号付きの 10 進整数を文字列で受け取り、商と余りを文字列で返します。途中結果を整数として使い続ける場合は [BigInt](bigint.md) の `divmod`、16 進文字列には [bigint_divmod_hex](bigint_hex.md) を使えます。

```cpp
#include "lib/math/bigint_divmod.hpp"
#include <cassert>
#include <string_view>
#include <vector>

auto [q, r] = bigint_divmod("-100000000000000000001", "+10");
assert(q == "-10000000000000000000" && r == "-1");

std::string_view pairs = "0019 5  -12 5  12 -5";
std::vector<char> buffer(2 * pairs.size());
auto results = bigint_divmod_batch(pairs, buffer, '/', ',');
assert(results == "3,4/-2,-2/-2,2/");
```

各整数は `0`〜`9` を使って 1 桁以上で表します。先頭に `+` または `-` を 1 つ付けられ、先頭の 0 も許します。結果には先頭の余分な 0 や正の符号を付けず、零は常に `0` とします。入力の書式は呼び出し側で保証してください。

被除数を $$a$$、除数を $$b$$ とします。商 $$q$$ は零に向かって丸め、余り $$r$$ は零または被除数と同符号です。$$a=qb+r$$、$$\lvert r\rvert < \lvert b\rvert$$ が成り立ちます。除数が零なら `std::domain_error` を送出します。[BigInt](bigint.md) による計算では、内部の NTT 乗算で繰り上げ前の係数列の長さが $$2^{24}$$ を超えると `std::length_error` を送出します。

## 操作

入力の合計バイト数を $$N$$、除数の桁数の最大値を $$M$$、1 組の整数の合計バイト数の最大値を $$L$$ とします。一括入力の空白も $$N$$ に含めます。単体の演算では $$L=N$$ です。

| 操作 | 内容・返り値 | 最悪時間 | 追加空間 |
| --- | --- | --- | --- |
| `bigint_divmod(a, b)` | 2 つの `std::string_view` を被除数・除数の順に指定し、商と余りを `std::pair<std::string, std::string>` で返す | $$O(N\log M)$$ | $$O(N)$$ |
| `bigint_divmod_batch(input, buffer, separator = '\n', between = ' ')` | 各組の商・`between`・余り・`separator` の順に書き込み、その範囲を `std::string_view` で返す | $$O(N\log M)$$ | $$O(L)$$ |

`std::string_view input` には空白・タブ・改行などの空白文字で区切った偶数個の整数を渡します。先頭・末尾・連続した空白を許します。先頭から 2 個ずつ被除数・除数の組にして同じ順序で処理し、同じ組の重複も許します。`separator` と `between` は `char` 型で、最後の組にも `separator` が付きます。空入力と空白だけの入力では空のビューを返します。

`std::span<char> buffer` には入力と重ならない領域を $$2N$$ バイト以上用意します。出力は `buffer` の末尾にあり、終端のヌル文字は付きません。結果より前の領域も書き換えることがあります。返り値を使う間は参照先を保持してください。例外が発生した場合も `buffer` の一部を書き換えていることがあります。

## 計算量

[ブロック除算](bigint_division.md) または [BigInt](bigint.md) の除算を使います。文字列との変換を含め、単体・一括ともに最悪 $$O(N\log M)$$ 時間です。除数が全て 1 桁なら $$O(N)$$ 時間です。整数がないときは入力を走査するだけです。追加空間は単体で返り値を含め $$O(N)$$、一括で `buffer` を除き $$O(L)$$ です。10 進 4 桁の変換表と FFT の回転因子などの共有表は固定長で、初回の準備と保持量はともに $$O(1)$$ です。
