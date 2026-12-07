# Inwentarz runtime natywnego (runtime/native/zs_rt.c) i postęp przepisywania na Z#.
# Generowany przez `zsi scripts/runtime_status.zsharp --write`; status ręcznie: "c" (tylko C), "z" (przepisane na Z#, C usunięte),
# "both" (Z# i C współistnieją, parytet testowany). Cel 0.5: wszystkie funkcje "z". Opis: docs/RUNTIME.md.

[meta]
target = "0.5"
source = "runtime/native/zs_rt.c"

[area.builtins]
phase = 1
functions = [
    ["b_getmessage", "c"],
    ["b_throw_v", "c"],
    ["b_zs_obj_new", "c"],
    ["b_zs_obj_class", "c"],
    ["b_zs_obj_get", "c"],
    ["b_zs_obj_peek", "c"],
    ["b_zs_obj_take", "c"],
    ["b_zs_obj_set", "c"],
    ["b_zs_obj_put", "c"],
    ["b_zs_no_method", "c"],
    ["b_zs_mkfn", "c"],
    ["b_zs_fn_id", "c"],
    ["b_zs_fn_cap", "c"],
    ["b_is_callable", "c"],
    ["b_zs_sget", "c"],
    ["b_zs_sset", "c"],
    ["b_zs_no_class", "c"],
    ["b_count", "c"],
    ["b_strlen", "c"],
    ["b_typeof", "c"],
    ["b_is_int", "c"],
    ["b_is_float", "c"],
    ["b_is_string", "c"],
    ["b_is_bool", "c"],
    ["b_is_array", "c"],
    ["b_is_null", "c"],
    ["b_strval", "c"],
    ["b_boolval", "c"],
    ["b_intval", "c"],
    ["b_floatval", "c"],
    ["b_upper", "c"],
    ["b_lower", "c"],
    ["b_ord", "c"],
    ["b_chr", "c"],
    ["b_trim", "c"],
    ["b_contains", "both"],
    ["b_starts_with", "both"],
    ["b_ends_with", "both"],
    ["b_index_of", "c"],
    ["b_repeat", "both"],
    ["b_substr", "c"],
    ["b_join", "c"],
    ["b_in_array", "both"],
    ["b_range", "both"],
    ["b_keys", "both"],
    ["b_values", "both"],
    ["b_has_key", "c"],
    ["b_replace", "c"],
    ["b_split", "c"],
    ["b_chars", "c"],
    ["b_pad_left", "both"],
    ["b_pad_right", "both"],
    ["b_pad_left3", "both"],
    ["b_pad_right3", "both"],
    ["b_array_slice3", "both"],
    ["b_array_slice", "both"],
    ["b_reverse", "both"],
    ["b_sort", "c"],
    ["b_push", "c"],
    ["b_dump", "c"],
    ["b_is_digit", "both"],
    ["b_is_alpha", "both"],
    ["b_is_alnum", "both"],
    ["b_is_space", "both"],
    ["b_is_hex_digit", "both"],
    ["b_to_hex", "both"],
    ["b_read_line", "c"],
]

[area.ucd]
phase = 3
functions = [
    ["m_Ucd_upper", "c"],
    ["m_Ucd_lower", "c"],
    ["m_Ucd_fold", "c"],
    ["m_Ucd_normalize", "c"],
    ["m_Ucd_combining", "c"],
    ["m_Ucd_category", "c"],
    ["m_Ucd_version", "c"],
]

[area.math]
phase = 3
functions = [
    ["m_Math_sqrt", "c"],
    ["m_Math_floor", "c"],
    ["m_Math_ceil", "c"],
    ["m_Math_round", "c"],
    ["m_Math_abs", "c"],
    ["m_Math_pow", "c"],
    ["m_Math_min", "c"],
    ["m_Math_max", "c"],
]

[area.system]
phase = 2
functions = [
    ["m_System_args", "c"],
    ["m_System_env", "c"],
    ["m_System_os", "c"],
    ["m_System_architecture", "c"],
    ["m_System_time", "c"],
    ["m_System_cpuCount", "c"],
    ["m_System_version", "c"],
    ["m_System_dirname", "c"],
    ["m_System_resolveImport", "c"],
    ["m_System_setEnv", "c"],
    ["m_System_unsetEnv", "c"],
    ["m_System_environ", "c"],
    ["m_System_cwd", "c"],
    ["m_System_chdir", "c"],
    ["m_System_gc", "c"],
    ["m_System_gcStats", "c"],
    ["m_System_pid", "c"],
    ["m_System_hostname", "c"],
    ["m_System_nowNanos", "c"],
    ["m_System_monotonic", "c"],
    ["m_System_stdinRead", "c"],
    ["m_System_sleep", "c"],
    ["m_System_localOffset", "c"],
    ["m_System_bytes", "c"],
    ["m_System_fromBytes", "c"],
]

[area.file]
phase = 2
functions = [
    ["m_File_read", "c"],
    ["m_File_readBytes", "c"],
    ["m_File_writeBytes", "c"],
    ["m_File_write", "c"],
    ["m_File_append", "c"],
    ["m_File_exists", "c"],
    ["m_File_delete", "c"],
    ["m_File_stat", "c"],
    ["m_File_rename", "c"],
    ["m_File_realpath", "c"],
    ["m_File_chmod", "c"],
    ["m_File_symlink", "c"],
    ["m_File_readlink", "c"],
]

[area.directory]
phase = 2
functions = [
    ["m_Directory_exists", "c"],
    ["m_Directory_create", "c"],
    ["m_Directory_list", "c"],
    ["m_Directory_remove", "c"],
]

[area.process]
phase = 2
functions = [
    ["m_Process_exec", "c"],
    ["m_Process_run", "c"],
]

[area.socket]
phase = 3
functions = [
    ["m_Socket_tcpConnect", "c"],
    ["m_Socket_tcpListen", "c"],
    ["m_Socket_accept", "c"],
    ["m_Socket_read", "c"],
    ["m_Socket_write", "c"],
    ["m_Socket_close", "c"],
    ["m_Socket_setTimeout", "c"],
    ["m_Socket_udpBind", "c"],
    ["m_Socket_sendTo", "c"],
    ["m_Socket_recvFrom", "c"],
    ["m_Socket_resolve", "c"],
    ["m_Socket_localAddr", "c"],
    ["m_Socket_peerAddr", "c"],
    ["m_Socket_tlsConnect", "c"],
    ["m_Socket_readBytes", "c"],
    ["m_Socket_writeBytes", "c"],
]

[area.task]
phase = 3
functions = [
    ["m_Task_spawn", "c"],
    ["m_Task_await", "c"],
    ["m_Task_yield", "c"],
    ["m_Task_sleep", "c"],
    ["m_Task_id", "c"],
    ["m_Task_done", "c"],
    ["m_Task_count", "c"],
    ["m_Task_cancel", "c"],
]

[area.channel]
phase = 3
functions = [
    ["m_Channel_make", "c"],
    ["m_Channel_send", "c"],
    ["m_Channel_recv", "c"],
    ["m_Channel_tryRecv", "c"],
    ["m_Channel_close", "c"],
    ["m_Channel_len", "c"],
    ["m_Channel_isClosed", "c"],
]
