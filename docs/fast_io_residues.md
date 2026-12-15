---
title: 剰余列の一括出力
documentation_of: //components/fast_io_residues.hpp
library_category: components/util
---

`fast_io_detail::write_residues(output,values)` は `std::span<const unsigned>` の値を順に十進表記で `FastOutput` に書き込みます。返り値は `void` です。空列なら何も出力せず、非空なら末尾に改行を付けます。

[整数の一括入出力](https://qandori.github.io/cp-library/components/fast_io_bulk.hpp.html) と同様に値をまとめて処理します。桁数によっては数値の左側を空白で埋めるため、空白の個数を問わない出力形式で使います。値を法で割る処理は行いません。

要素数を $$n$$ として時間は $$O(n)$$、固定長のバッファを使うため追加空間は $$O(1)$$ です。
