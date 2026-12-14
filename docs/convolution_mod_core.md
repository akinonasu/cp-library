---
title: 任意法畳み込みの共通部品
documentation_of: //components/convolution_mod_core.hpp
library_category: components/convolution
---

[任意法・整数畳み込み](convolution_mod.md)、[NTT-friendly な素数上の畳み込み](convolution_ntt.md)、[軽量版畳み込み](convolution_light.md) が共有する内部部品です。通常は公開ヘッダーを使います。

入力は 64 bit 以下の整数型です。出力長の上限は、任意法・整数畳み込みでは $$2^{24}$$、指定した素数で直接計算する畳み込みでは法から決まります。空入力では空配列を返し、入力は変更しません。

入力長の和を $$L$$ として、時間は $$O(L\log L)$$、追加空間は $$O(L)$$ です。
