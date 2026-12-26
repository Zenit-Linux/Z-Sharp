[meta]
target = "0.5"
# cel wydania 0.3 (osiągnięty): odsetek funkcji logiki runtime'u (bez prymitywów Raw) ze statusem both/z; zob. scripts/runtime_status.zsharp
goal_percent = 100
source = "runtime/native/zs_rt.c"

[area.builtins]
phase = 1
functions = [
    ["b_getmessage", "both"],
    ["b_throw_v", "both"],
    ["b_zs_obj_new", "both"],
    ["b_zs_obj_class", "both"],
    ["b_zs_obj_get", "both"],
    ["b_zs_obj_peek", "both"],
    ["b_zs_obj_take", "both"],
    ["b_zs_obj_set", "both"],
    ["b_zs_obj_put", "both"],
    ["b_zs_no_method", "both"],
    ["b_zs_mkfn", "both"],
    ["b_zs_fn_id", "both"],
    ["b_zs_fn_cap", "both"],
    ["b_is_callable", "both"],
    ["b_zs_sget", "both"],
    ["b_zs_sset", "both"],
    ["b_zs_no_class", "both"],
    ["b_count", "both"],
    ["b_strlen", "both"],
    ["b_typeof", "both"],
    ["b_is_int", "both"],
    ["b_is_float", "both"],
    ["b_is_string", "both"],
    ["b_is_bool", "both"],
    ["b_is_array", "both"],
    ["b_is_null", "both"],
    ["b_strval", "both"],
    ["b_boolval", "both"],
    ["b_intval", "both"],
    ["b_floatval", "both"],
    ["b_upper", "both"],
    ["b_lower", "both"],
    ["b_ord", "both"],
    ["b_chr", "both"],
    ["b_trim", "both"],
    ["b_contains", "both"],
    ["b_starts_with", "both"],
    ["b_ends_with", "both"],
    ["b_index_of", "both"],
    ["b_repeat", "both"],
    ["b_substr", "both"],
    ["b_join", "both"],
    ["b_in_array", "both"],
    ["b_range", "both"],
    ["b_keys", "both"],
    ["b_values", "both"],
    ["b_has_key", "both"],
    ["b_replace", "both"],
    ["b_split", "both"],
    ["b_chars", "both"],
    ["b_pad_left", "both"],
    ["b_pad_right", "both"],
    ["b_pad_left3", "both"],
    ["b_pad_right3", "both"],
    ["b_array_slice3", "both"],
    ["b_array_slice", "both"],
    ["b_reverse", "both"],
    ["b_sort", "both"],
    ["b_push", "both"],
    ["b_dump", "both"],
    ["b_is_digit", "both"],
    ["b_is_alpha", "both"],
    ["b_is_alnum", "both"],
    ["b_is_space", "both"],
    ["b_is_hex_digit", "both"],
    ["b_to_hex", "both"],
    ["b_read_line", "both"],
]

[area.ucd]
phase = 3
functions = [
    ["m_Ucd_upper", "both"],
    ["m_Ucd_lower", "both"],
    ["m_Ucd_fold", "both"],
    ["m_Ucd_normalize", "both"],
    ["m_Ucd_combining", "both"],
    ["m_Ucd_category", "both"],
    ["m_Ucd_version", "both"],
]

[area.math]
phase = 3
functions = [
    ["m_Math_sqrt", "both"],
    ["m_Math_floor", "both"],
    ["m_Math_ceil", "both"],
    ["m_Math_round", "both"],
    ["m_Math_abs", "both"],
    ["m_Math_pow", "both"],
    ["m_Math_min", "both"],
    ["m_Math_max", "both"],
]

[area.system]
phase = 2
functions = [
    ["m_System_args", "both"],
    ["m_System_env", "both"],
    ["m_System_os", "both"],
    ["m_System_architecture", "both"],
    ["m_System_time", "both"],
    ["m_System_cpuCount", "both"],
    ["m_System_version", "both"],
    ["m_System_dirname", "both"],
    ["m_System_resolveImport", "both"],
    ["m_System_setEnv", "both"],
    ["m_System_unsetEnv", "both"],
    ["m_System_environ", "both"],
    ["m_System_cwd", "both"],
    ["m_System_chdir", "both"],
    ["m_System_gc", "both"],
    ["m_System_gcStats", "both"],
    ["m_System_pid", "both"],
    ["m_System_hostname", "both"],
    ["m_System_nowNanos", "both"],
    ["m_System_monotonic", "both"],
    ["m_System_stdinRead", "both"],
    ["m_System_sleep", "both"],
    ["m_System_localOffset", "both"],
    ["m_System_bytes", "both"],
    ["m_System_fromBytes", "both"],
]

[area.file]
phase = 2
functions = [
    ["m_File_read", "both"],
    ["m_File_readBytes", "both"],
    ["m_File_writeBytes", "both"],
    ["m_File_write", "both"],
    ["m_File_append", "both"],
    ["m_File_exists", "both"],
    ["m_File_delete", "both"],
    ["m_File_stat", "both"],
    ["m_File_rename", "both"],
    ["m_File_realpath", "both"],
    ["m_File_chmod", "both"],
    ["m_File_symlink", "both"],
    ["m_File_readlink", "both"],
]

[area.directory]
phase = 2
functions = [
    ["m_Directory_exists", "both"],
    ["m_Directory_create", "both"],
    ["m_Directory_list", "both"],
    ["m_Directory_remove", "both"],
]

[area.process]
phase = 2
functions = [
    ["m_Process_exec", "both"],
    ["m_Process_run", "both"],
]

[area.socket]
phase = 3
functions = [
    ["m_Socket_tcpConnect", "both"],
    ["m_Socket_tcpListen", "both"],
    ["m_Socket_accept", "both"],
    ["m_Socket_read", "both"],
    ["m_Socket_write", "both"],
    ["m_Socket_close", "both"],
    ["m_Socket_setTimeout", "both"],
    ["m_Socket_udpBind", "both"],
    ["m_Socket_sendTo", "both"],
    ["m_Socket_recvFrom", "both"],
    ["m_Socket_resolve", "both"],
    ["m_Socket_localAddr", "both"],
    ["m_Socket_peerAddr", "both"],
    ["m_Socket_tlsConnect", "both"],
    ["m_Socket_readBytes", "both"],
    ["m_Socket_writeBytes", "both"],
]

[area.task]
phase = 3
functions = [
    ["m_Task_spawn", "both"],
    ["m_Task_await", "both"],
    ["m_Task_yield", "both"],
    ["m_Task_sleep", "both"],
    ["m_Task_id", "both"],
    ["m_Task_done", "both"],
    ["m_Task_count", "both"],
    ["m_Task_cancel", "both"],
]

[area.channel]
phase = 3
functions = [
    ["m_Channel_make", "both"],
    ["m_Channel_send", "both"],
    ["m_Channel_recv", "both"],
    ["m_Channel_tryRecv", "both"],
    ["m_Channel_close", "both"],
    ["m_Channel_len", "both"],
    ["m_Channel_isClosed", "both"],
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
    ["m_Raw_loadf", "c"],
    ["m_Raw_store8", "c"],
    ["m_Raw_store16", "both"],
    ["m_Raw_store32", "both"],
    ["m_Raw_store64", "c"],
    ["m_Raw_storef", "c"],
    ["m_Raw_bits", "c"],
    ["m_Raw_fromBits", "c"],
    ["m_Raw_copy", "both"],
    ["m_Raw_fill", "both"],
    ["m_Raw_divs", "c"],
    ["m_Raw_mods", "c"],
    ["m_Raw_addw", "c"],
    ["m_Raw_subw", "c"],
    ["m_Raw_mulw", "c"],
    ["m_Raw_shru", "c"],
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
