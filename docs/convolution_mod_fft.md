---
title: 畳み込みの係数の近似計算
documentation_of: //components/convolution_mod_fft.hpp
library_category: components/convolution
---

[FFT と NTT を併用する畳み込み](https://qandori.github.io/cp-library/components/convolution_mod_mixed.hpp.html) の内部部品です。`convolution_mod_detail::mixed::fft::approximate(a,b,out,work,n)` は中心化した長さ $$n$$ の 2 列を倍精度浮動小数点数で変換します。返り値は `void` です。

$$n$$ は $$2^{15},2^{17},2^{19}$$ のいずれかです。変換結果の配置は命令セットによって異なるため、バッファの割り当てと整数係数の復元は呼び出し元の `Product` に任せます。近似値をそのまま整数に丸めると誤差が残る場合があります。

時間は $$O(n\log n)$$、作業バッファを含む追加空間は $$O(n)$$ です。
