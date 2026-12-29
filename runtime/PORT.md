[meta]
target = "0.5"
# cel wydania 0.3 (osiągnięty): odsetek funkcji logiki runtime'u (bez prymitywów Raw) ze statusem both/z; zob. scripts/runtime_status.zsharp
goal_percent = 100
source = "runtime/native/zs_rt.c"

[area.builtins]
phase = 1
functions = [
    ["b_getmessage", "z"],
    ["b_throw_v", "z"],
    ["b_zs_obj_new", "z"],
    ["b_zs_obj_class", "z"],
    ["b_zs_obj_get", "z"],
    ["b_zs_obj_peek", "z"],
    ["b_zs_obj_take", "z"],
    ["b_zs_obj_set", "z"],
    ["b_zs_obj_put", "z"],
    ["b_zs_no_method", "z"],
    ["b_zs_mkfn", "z"],
    ["b_zs_fn_id", "z"],
    ["b_zs_fn_cap", "z"],
    ["b_is_callable", "z"],
    ["b_zs_sget", "z"],
    ["b_zs_sset", "z"],
    ["b_zs_no_class", "z"],
    ["b_count", "z"],
    ["b_strlen", "z"],
    ["b_typeof", "z"],
    ["b_is_int", "z"],
    ["b_is_float", "z"],
    ["b_is_string", "z"],
    ["b_is_bool", "z"],
    ["b_is_array", "z"],
    ["b_is_null", "z"],
    ["b_strval", "z"],
    ["b_boolval", "z"],
    ["b_intval", "z"],
    ["b_floatval", "z"],
    ["b_upper", "z"],
    ["b_lower", "z"],
    ["b_ord", "z"],
    ["b_chr", "z"],
    ["b_trim", "z"],
    ["b_contains", "z"],
    ["b_starts_with", "z"],
    ["b_ends_with", "z"],
    ["b_index_of", "z"],
    ["b_repeat", "z"],
    ["b_substr", "z"],
    ["b_join", "z"],
    ["b_in_array", "z"],
    ["b_range", "z"],
    ["b_keys", "z"],
    ["b_values", "z"],
    ["b_has_key", "z"],
    ["b_replace", "z"],
    ["b_split", "z"],
    ["b_chars", "z"],
    ["b_pad_left", "z"],
    ["b_pad_right", "z"],
    ["b_pad_left3", "z"],
    ["b_pad_right3", "z"],
    ["b_array_slice3", "z"],
    ["b_array_slice", "z"],
    ["b_reverse", "z"],
    ["b_sort", "z"],
    ["b_push", "z"],
    ["b_dump", "z"],
    ["b_is_digit", "z"],
    ["b_is_alpha", "z"],
    ["b_is_alnum", "z"],
    ["b_is_space", "z"],
    ["b_is_hex_digit", "z"],
    ["b_to_hex", "z"],
    ["b_read_line", "z"],
]

[area.ucd]
phase = 3
functions = [
    ["m_Ucd_upper", "z"],
    ["m_Ucd_lower", "z"],
    ["m_Ucd_fold", "z"],
    ["m_Ucd_normalize", "z"],
    ["m_Ucd_combining", "z"],
    ["m_Ucd_category", "z"],
    ["m_Ucd_version", "z"],
]

[area.math]
phase = 3
functions = [
    ["m_Math_sqrt", "z"],
    ["m_Math_floor", "z"],
    ["m_Math_ceil", "z"],
    ["m_Math_round", "z"],
    ["m_Math_abs", "z"],
    ["m_Math_pow", "z"],
    ["m_Math_min", "z"],
    ["m_Math_max", "z"],
]

[area.system]
phase = 2
functions = [
    ["m_System_args", "z"],
    ["m_System_env", "z"],
    ["m_System_os", "z"],
    ["m_System_architecture", "z"],
    ["m_System_time", "z"],
    ["m_System_cpuCount", "z"],
    ["m_System_version", "z"],
    ["m_System_dirname", "z"],
    ["m_System_resolveImport", "z"],
    ["m_System_setEnv", "z"],
    ["m_System_unsetEnv", "z"],
    ["m_System_environ", "z"],
    ["m_System_cwd", "z"],
    ["m_System_chdir", "z"],
    ["m_System_gc", "z"],
    ["m_System_gcStats", "z"],
    ["m_System_pid", "z"],
    ["m_System_hostname", "z"],
    ["m_System_nowNanos", "z"],
    ["m_System_monotonic", "z"],
    ["m_System_stdinRead", "z"],
    ["m_System_sleep", "z"],
    ["m_System_localOffset", "z"],
    ["m_System_bytes", "z"],
    ["m_System_fromBytes", "z"],
]

[area.file]
phase = 2
functions = [
    ["m_File_read", "z"],
    ["m_File_readBytes", "z"],
    ["m_File_writeBytes", "z"],
    ["m_File_write", "z"],
    ["m_File_append", "z"],
    ["m_File_exists", "z"],
    ["m_File_delete", "z"],
    ["m_File_stat", "z"],
    ["m_File_rename", "z"],
    ["m_File_realpath", "z"],
    ["m_File_chmod", "z"],
    ["m_File_symlink", "z"],
    ["m_File_readlink", "z"],
]

[area.directory]
phase = 2
functions = [
    ["m_Directory_exists", "z"],
    ["m_Directory_create", "z"],
    ["m_Directory_list", "z"],
    ["m_Directory_remove", "z"],
]

[area.process]
phase = 2
functions = [
    ["m_Process_exec", "z"],
    ["m_Process_run", "z"],
]

[area.socket]
phase = 3
functions = [
    ["m_Socket_tcpConnect", "z"],
    ["m_Socket_tcpListen", "z"],
    ["m_Socket_accept", "z"],
    ["m_Socket_read", "z"],
    ["m_Socket_write", "z"],
    ["m_Socket_close", "z"],
    ["m_Socket_setTimeout", "z"],
    ["m_Socket_udpBind", "z"],
    ["m_Socket_sendTo", "z"],
    ["m_Socket_recvFrom", "z"],
    ["m_Socket_resolve", "z"],
    ["m_Socket_localAddr", "z"],
    ["m_Socket_peerAddr", "z"],
    ["m_Socket_tlsConnect", "z"],
    ["m_Socket_readBytes", "z"],
    ["m_Socket_writeBytes", "z"],
]

[area.task]
phase = 3
functions = [
    ["m_Task_spawn", "z"],
    ["m_Task_await", "z"],
    ["m_Task_yield", "z"],
    ["m_Task_sleep", "z"],
    ["m_Task_id", "z"],
    ["m_Task_done", "z"],
    ["m_Task_count", "z"],
    ["m_Task_cancel", "z"],
]

[area.channel]
phase = 3
functions = [
    ["m_Channel_make", "z"],
    ["m_Channel_send", "z"],
    ["m_Channel_recv", "z"],
    ["m_Channel_tryRecv", "z"],
    ["m_Channel_close", "z"],
    ["m_Channel_len", "z"],
    ["m_Channel_isClosed", "z"],
]

[area.raw]
phase = 2
functions = [
    ["m_Raw_alloc", "c"],
    ["m_Raw_free", "c"],
    ["m_Raw_load8", "c"],
    ["m_Raw_load16", "both"],
    ["m_Raw_load32", "both"],
    ["m_Raw_load32s", "both"],
    ["m_Raw_load64", "c"],
    ["m_Raw_loadf", "both"],
    ["m_Raw_store8", "c"],
    ["m_Raw_store16", "both"],
    ["m_Raw_store32", "both"],
    ["m_Raw_store64", "c"],
    ["m_Raw_storef", "both"],
    ["m_Raw_bits", "c"],
    ["m_Raw_fromBits", "c"],
    ["m_Raw_copy", "both"],
    ["m_Raw_fill", "both"],
    ["m_Raw_divs", "both"],
    ["m_Raw_mods", "both"],
    ["m_Raw_addw", "both"],
    ["m_Raw_subw", "both"],
    ["m_Raw_mulw", "both"],
    ["m_Raw_shru", "both"],
    ["m_Raw_putStr", "both"],
    ["m_Raw_getStr", "both"],
    ["m_Raw_syscall", "c"],
    ["m_Raw_tag", "c"],
    ["m_Raw_payload", "c"],
    ["m_Raw_val", "c"],
    ["m_Raw_gcAlloc", "c"],
    ["m_Raw_raise", "c"],
    ["m_Raw_stat", "c"],
    ["m_Raw_pin", "c"],
    ["m_Raw_find", "c"],
    ["m_Raw_coNew", "c"],
    ["m_Raw_coResume", "c"],
    ["m_Raw_coYield", "c"],
    ["m_Raw_coCur", "c"],
    ["m_Raw_coResult", "c"],
    ["m_Raw_coExc", "c"],
    ["m_Raw_coFree", "c"],
    ["m_Raw_dlopen", "c"],
    ["m_Raw_dlsym", "c"],
    ["m_Raw_call", "c"],
    ["m_Raw_gget", "c"],
    ["m_Raw_gset", "c"],
]
