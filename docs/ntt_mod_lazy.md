---
title: 剰余の正規化を遅らせるブロック変換
documentation_of: //components/ntt_mod_lazy.hpp
library_category: components/convolution
---

[ブロック変換](https://qandori.github.io/cp-library/components/ntt_mod_blocked.hpp.html) の内部部品です。`ntt_mod_detail::Blocked<P,Root>::Lazy` は、変換の途中で値の範囲に余裕がある箇所の剰余の正規化を後段にまとめます。

[3 素数による畳み込みの復元](https://qandori.github.io/cp-library/components/convolution_mod_crt.hpp.html) では `multiply_lazy(left,right,out,work,factor,full)` を通して使います。変換長を $$n$$ とすると、右列は前半だけを読み、左列は `full` が真なら全体、偽なら前半だけを読みます。残りを 0 とみなし、積を `factor` 倍して `out` に書き込みます。

時間は $$O(n\log n)$$、作業領域を含む追加空間は $$O(n)$$ です。
