---
title: "畳み込みの一括入出力"
documentation_of: //fps/convolution_io.hpp
library_category: fps
---

2 つの係数列を読み込み、積の係数を $$998244353$$ で割った余りを次数の小さい順に出力します。積をさらに計算に使う場合は [形式的冪級数](https://qandori.github.io/cp-library/fps/fps.hpp.html) の `a * b` を使います。

```cpp
#include "lib/fps/convolution_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	convolution_io(input, output, 3, 2);
}
```

入力例

```text
1 2 3
4 5
```

出力例（空白を整理して表示）

```text
4 13 22 15
```

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `convolution_io(input, output, n, m)` | `FastInput&` から順に `int` 型の長さ $$n,m$$ の係数列を読み、積を `FastOutput&` に書き込む。返り値は `void` | $$O(L+s\log(s+1))$$ |

長さは呼び出し側で指定します。既定引数はありません。$$0\le n,m\le 2^{23}$$、$$n+m-1\le 2^{23}$$ とします。各係数は $$0$$ 以上 $$998244353$$ 未満の十進整数で、空白または改行で区切ります。

両方が非空なら、$$0\le k<n+m-1$$ に対する $$\displaystyle\sum_{0\le i<n,\ 0\le k-i<m} a_i b_{k-i}$$ の余りを空白区切りで 1 行に出力します。末尾の零も省略しません。どちらかが空なら、もう一方も読み取って空行を出力します。

$$L$$ を読み取るバイト数、$$s=n+m$$ として、時間計算量は $$O(L+s\log(s+1))$$、追加空間は $$O(s+1)$$ です。事前の準備は不要です。通常の FPS 乗算を使う場合はスレッドごとに変換長 $$N\le 2^{20}$$ の表と作業領域を 1 組まで保持し、その使用量は $$O(N)$$ です。
