---
title: "符号なし 64 bit 整数列の一括入出力"
documentation_of: //components/fast_io_u64.hpp
library_category: components/util
---

[剰余列の一括入力](https://qandori.github.io/cp-library/components/fast_io_residue_input.hpp.html) と [Fast I/O](https://qandori.github.io/cp-library/components/fast_io.hpp.html) を使い、空白で区切った符号なし 64 bit 整数列を読み書きする内部部品です。

- `fast_io_detail::read_u64(input, values)` は `fast_io_detail::ResidueInput &` から `std::span<std::uint64_t>` の全要素を順に読み取ります。返り値は `void` です。要素数分の十進整数が必要です。空の範囲なら入力を消費しません。
- `fast_io_detail::U64Output writer(out)` には `FastOutput &` を渡し、使用中は `out` を維持します。`writer.write(values, last = true)` は `std::span<const std::uint64_t>` の各要素を十進表記で出力し、`void` を返します。数字の前に空白が入ることがあります。末尾は `last` が真なら改行、偽なら空白です。空の範囲では真なら改行だけを出力し、偽なら何も出力しません。

読み書きするバイト数を $$B$$ とすると時間は $$O(B)$$、入出力先と入力のマップ領域を除く追加空間は $$O(1)$$ です。通常ファイルのマップ領域はファイルサイズを $$F$$ として $$O(F)$$ です。
