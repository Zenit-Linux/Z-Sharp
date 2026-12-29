# Rdzeń C poza inwentarzem `PORT.md`

Eksportowane symbole `zv_*` / `zs_*` / `zi_*` z `native/zs_rt.c` (bez shimu LLVM). Funkcje `static` (m.in. alokator ZAMM `zm_*`) nie są tu liczone.

„Z#” = w trybie `z` kod generowany przez `zzc` i `zsc` woła wersję z `ops.zsharp`; wersja C nadal istnieje (szybkie ścieżki, sam runtime, tryb `c`).

- razem: 65
- z odpowiednikiem w Z#: 21 (32.3%)
- tylko C: 44 (67.7%)

## Z#
`zv_add`, `zv_bitand`, `zv_bitnot`, `zv_bitor`, `zv_bitxor`, `zv_chk`, `zv_cmp`, `zv_concat`, `zv_div`, `zv_eq`, `zv_exc_is`, `zv_exc_new`, `zv_ident`, `zv_mod`, `zv_mul`, `zv_neg`, `zv_pow`, `zv_shl`, `zv_shr`, `zv_sub`, `zv_truthy`

## Tylko C
`zi_slow_f`, `zi_slow_i`, `zi_slow_p`, `zs_array_len`, `zs_carry_slow`, `zs_carry_v`, `zs_cur_depth`, `zs_die`, `zs_echo_end`, `zs_echo_v`, `zs_eecho_end`, `zs_eecho_v`, `zs_enter`, `zs_init`, `zs_leave`, `zs_necho_v`, `zs_pop`, `zs_raise`, `zs_reraise`, `zs_shutdown`, `zs_task_register`, `zs_try_push`, `zs_x_f`, `zs_x_i`, `zs_x_rs`, `zs_x_s`, `zv_append`, `zv_arr_new`, `zv_bool`, `zv_dup`, `zv_float`, `zv_get_raw`, `zv_i`, `zv_index`, `zv_index_opt`, `zv_int`, `zv_key_at`, `zv_null`, `zv_set`, `zv_str`, `zv_strn`, `zv_tn`, `zv_wr`, `zv_wr_in`
