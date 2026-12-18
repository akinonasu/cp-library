---
title: "形式的冪級数の合成冪"
documentation_of: //fps/compositional_power.hpp
library_category: fps
---

定数項が 0 の形式的冪級数 $$f$$ を $$k$$ 回合成した $$f^{\langle k\rangle}$$ を求めます。0 回なら $$x$$、1 回なら $$f$$、2 回なら $$f(f(x))$$ です。

```cpp
#include "lib/fps/compositional_power.hpp"
#include <cassert>

fps f{0, 1, 1};
auto h = compositional_power(f, 2);
assert(h == fps({0, 1, 2}));
auto [row, column] = compositional_power_with_column(f, 2);
assert(row == h);
assert(column == fps({2, 3, 4}));
```

例では $$f(x)=x+x^2$$ です。$$f(f(x))=x+2x^2+2x^3+x^4$$ のうち、入力の長さに合わせて 2 次まで返します。2 回、3 回、4 回合成したときの 2 次係数はそれぞれ 2、3、4 です。

引数は順に `const fps &f` と `std::uint64_t k` で、省略できません。法は 998244353、$$n=\texttt{f.size()}$$ として $$2\le n\le 2^{21}$$、$$f_0=0$$ が必要です。一次係数は 0 でも使えます。空列は渡せません。入力は変更しません。精度を増やすには、呼び出す前に `f.resize(n)` で高次の係数を補います。

| 操作 | 返り値 | 時間 | 追加空間 |
| --- | --- | --- | --- |
| `compositional_power(f, k)` | `fps`。$$f^{\langle k\rangle}\bmod x^n$$ の係数を定数項から順に $$n$$ 個 | $$O(n\log^2 n)$$ | $$O(n\log n)$$ |
| `compositional_power_with_column(f, k)` | `std::pair<fps, fps>`。第 1 要素は上と同じ。第 2 要素は $$[x^{n-1}]f^{\langle k+i\rangle}$$ を $$0\le i<n$$ の順に並べた長さ $$n$$ の列 | $$O(n\log^2 n)$$ | $$O(n\log n)$$ |

合成回数は 64 bit 符号なし整数の全範囲で指定できます。$$k+i$$ は数学的な和として扱います。どちらも事前準備は不要です。上表は初回の計算を含み、共有する逆元表などはこれまでの最大の $$n$$ に対して $$O(n)$$ 領域を保持します。

参考文献　[noya2「形式的冪級数の合成羃」](https://noya2ruler.github.io/cp-editorials/yukicoder-3885/)
