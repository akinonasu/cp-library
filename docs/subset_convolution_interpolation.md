---
title: "Subset 畳み込みの補間処理"
documentation_of: //components/subset_convolution_interpolation.hpp
library_category: components/convolution
---

[Subset 畳み込み](subset_convolution.md)の内部処理です。通常は `subset_convolution(a,b)` を使います。

長い方の入力長を 2 の冪に切り上げた値を $$N$$ とします。法がコンパイル時に $$998244353$$ と定まる modint で、$$2^{13} \le N \le 2^{20}$$ かつ AVX2 を使える Linux x86_64 の GCC 環境で選ばれます。

この処理の最悪時間は $$O(N\log^2 N)$$、追加空間は $$O(N)$$ です。
