/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Copyright by The HDF Group.                                               *
 * All rights reserved.                                                      *
 *                                                                           *
 * This file is part of HDF5.  The full HDF5 copyright notice, including     *
 * terms governing use, modification, and redistribution, is contained in    *
 * the LICENSE file, which can be found at the root of the source code       *
 * distribution tree, or in https://www.hdfgroup.org/licenses.               *
 * If you do not have access to either file, you may request a copy from     *
 * help@hdfgroup.org.                                                        *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/*
 * Purpose: Test the API argument formatting (H5_trace_args) and the API
 *          call tracing (H5_trace) in H5trace.c.
 */

#include "H5private.h"
#include "H5ESprivate.h"
#include "H5FDprivate.h"
#include "H5RSprivate.h"
#include "H5VLprivate.h"

#include "h5test.h"

#define TRACE_BUF_SIZE 2048

/* File that the output of H5_trace() is sent to */
#define TRACE_FILENAME "trace_args_out.txt"

/* An ID of the given type that is not registered. H5_trace_args() only looks
 * at the type bits of an ID, except for dataspaces.
 */
#define FAKE_ID(type) ((hid_t)(((uint64_t)(type) << ((sizeof(hid_t) * 8) - 8)) | 1))

/* Formats the arguments with H5_trace_args() and copies the result to buf */
static herr_t
format_args(char *buf, const char *type, ...)
{
    H5RS_str_t *rs;
    va_list     ap;
    herr_t      ret;

    buf[0] = '\0';
    /* Start with an empty string, so that there is a string when there are no arguments */
    if (NULL == (rs = H5RS_create("")))
        return FAIL;

    va_start(ap, type);
    ret = H5_trace_args(rs, type, ap);
    va_end(ap);

    strncpy(buf, H5RS_get_str(rs), TRACE_BUF_SIZE - 1);
    buf[TRACE_BUF_SIZE - 1] = '\0';

    H5RS_decr(rs);

    return ret;
}

/* Checks that the last format_args() call succeeded and gave the expected string */
#define VERIFY_FMT(ret, buf, expected)                                                                       \
    do {                                                                                                     \
        if ((ret) < 0 || strcmp((buf), (expected)) != 0) {                                                   \
            H5_FAILED();                                                                                     \
            printf("    line %d: expected '%s', got '%s' (ret = %d)\n", __LINE__, (expected), (buf),         \
                   (int)(ret));                                                                              \
            goto error;                                                                                      \
        }                                                                                                    \
    } while (0)

/* Checks that the last format_args() call failed and gave the expected string */
#define VERIFY_BAD(ret, buf, expected)                                                                       \
    do {                                                                                                     \
        if ((ret) >= 0 || strcmp((buf), (expected)) != 0) {                                                  \
            H5_FAILED();                                                                                     \
            printf("    line %d: expected failure with '%s', got '%s' (ret = %d)\n", __LINE__, (expected),   \
                   (buf), (int)(ret));                                                                       \
            goto error;                                                                                      \
        }                                                                                                    \
    } while (0)

/*-------------------------------------------------------------------------
 * Function:    test_enums
 *
 * Purpose:     Formats every value of the types that are passed as an int:
 *              enums, flags, bool, herr_t and htri_t.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_enums(void)
{
    /* Type codes of the arguments that H5_trace_args() reads as an int */
    static const char *const codes[] = {
        "b",  "e",  "t",  "Da", "Dc", "DC", "Df", "DF", "Dh", "Di", "Dk", "Dl", "Dn", "Do", "Ds", "Dt",
        "Dv", "DV", "Ed", "Es", "Et", "Fd", "Ff", "Fm", "Fs", "Ft", "Fv", "Ii", "Io", "Is", "It", "Iu",
        "Ll", "Mt", "Ot", "Rt", "Sc", "Ss", "St", "Tc", "Td", "Te", "Tn", "To", "Tp", "Ts", "Tt", "Tz",
        "Va", "VA", "Vb", "VB", "Vc", "VC", "Vd", "Ve", "Vf", "Vg", "Vh", "Vi", "Vj", "Vk", "Vl", "VL",
        "Vm", "Vn", "Vo", "Vr", "Vs", "VS", "Vt", "Vu", "Vv", "Vw", "Vx", "Vy", "Vz", "Za", "Ze", "Zf",
#ifndef H5_NO_DEPRECATED_SYMBOLS
        "Go",
#endif
    };
    /* Some values with the string they are formatted as */
    static const struct {
        const char *code;
        int         value;
        const char *expected;
    } known[] = {
        {"b", true, "arg=TRUE"},
        {"b", false, "arg=FALSE"},
        {"e", 0, "arg=SUCCEED"},
        {"e", -1, "arg=FAIL"},
        {"t", 1, "arg=TRUE"},
        {"t", 0, "arg=FALSE"},
        {"t", -1, "arg=FAIL(-1)"},
        {"Is", -42, "arg=-42"},
        {"Iu", 42, "arg=42"},
        {"Da", H5D_ALLOC_TIME_EARLY, "arg=H5D_ALLOC_TIME_EARLY"},
        {"Df", H5D_FILL_TIME_NEVER, "arg=H5D_FILL_TIME_NEVER"},
        {"DF", H5D_FILL_VALUE_USER_DEFINED, "arg=H5D_FILL_VALUE_USER_DEFINED"},
        {"Dk", H5D_CHUNK_IDX_BT2, "arg=H5D_CHUNK_IDX_BT2"},
        {"Dl", H5D_VIRTUAL, "arg=H5D_VIRTUAL"},
        {"Dn", 0, "arg=<none>"},
        {"Dn", H5D_MPIO_SET_INDEPENDENT | H5D_MPIO_DATA_TRANSFORMS,
         "arg=H5D_MPIO_SET_INDEPENDENT | H5D_MPIO_DATA_TRANSFORMS"},
        {"Ds", H5D_SPACE_STATUS_ALLOCATED, "arg=H5D_SPACE_STATUS_ALLOCATED"},
        {"Dv", H5D_VDS_LAST_AVAILABLE, "arg=H5D_VDS_LAST_AVAILABLE"},
        {"Ed", H5E_WALK_DOWNWARD, "arg=H5E_WALK_DOWNWARD"},
        {"Et", H5E_MAJOR, "arg=H5E_MAJOR"},
        {"Fd", H5F_CLOSE_STRONG, "arg=H5F_CLOSE_STRONG"},
        {"Ff", H5F_FSPACE_STRATEGY_PAGE, "arg=H5F_FSPACE_STRATEGY_PAGE"},
        {"Fs", H5F_SCOPE_GLOBAL, "arg=H5F_SCOPE_GLOBAL"},
        {"Ii", H5_INDEX_CRT_ORDER, "arg=H5_INDEX_CRT_ORDER"},
        {"Io", H5_ITER_DEC, "arg=H5_ITER_DEC"},
        {"It", H5I_DATASET, "arg=H5I_DATASET"},
        {"Ll", H5L_TYPE_SOFT, "arg=H5L_TYPE_SOFT"},
        {"Mt", H5FD_MEM_DRAW, "arg=H5FD_MEM_DRAW"},
        {"Ot", H5O_TYPE_NAMED_DATATYPE, "arg=H5O_TYPE_NAMED_DATATYPE"},
        {"Rt", H5R_DATASET_REGION2, "arg=H5R_DATASET_REGION2"},
        {"Sc", H5S_SIMPLE, "arg=H5S_SIMPLE"},
        {"Ss", H5S_SELECT_XOR, "arg=H5S_SELECT_XOR"},
        {"St", H5S_SEL_HYPERSLABS, "arg=H5S_SEL_HYPERSLABS"},
        {"Tc", H5T_CSET_UTF8, "arg=H5T_CSET_UTF8"},
        {"Td", H5T_DIR_ASCEND, "arg=H5T_DIR_ASCEND"},
        {"Te", H5T_PERS_HARD, "arg=H5T_PERS_HARD"},
        {"Tn", H5T_NORM_IMPLIED, "arg=H5T_NORM_IMPLIED"},
        {"To", H5T_ORDER_BE, "arg=H5T_ORDER_BE"},
        {"Tp", H5T_PAD_ONE, "arg=H5T_PAD_ONE"},
        {"Ts", H5T_SGN_2, "arg=H5T_SGN_2"},
        {"Tt", H5T_COMPOUND, "arg=H5T_COMPOUND"},
        {"Tz", H5T_STR_SPACEPAD, "arg=H5T_STR_SPACEPAD"},
        {"Za", H5Z_SO_FLOAT_DSCALE, "arg=H5Z_SO_FLOAT_DSCALE"},
        {"Ze", H5Z_ENABLE_EDC, "arg=H5Z_ENABLE_EDC"},
        {"Zf", H5Z_FILTER_FLETCHER32, "arg=H5Z_FILTER_FLETCHER32"},
        {"Zf", 12345, "arg=12345"},
    };
    char   buf[TRACE_BUF_SIZE];
    herr_t ret;
    size_t u;
    int    value;

    TESTING("formatting of enum and flag arguments");

    /* Every value in a range that includes all the named values, and values
     * that have no name on both sides of them
     */
    for (u = 0; u < NELMTS(codes); u++)
        for (value = -3; value <= 1100; value++) {
            ret = format_args(buf, codes[u], "arg", value);
            if (ret < 0 || strncmp(buf, "arg=", 4) != 0 || '\0' == buf[4]) {
                H5_FAILED();
                printf("    type '%s', value %d: got '%s' (ret = %d)\n", codes[u], value, buf, (int)ret);
                goto error;
            }
        }

    /* The largest class values of file drivers and VOL connectors */
    ret = format_args(buf, "DV", "arg", (int)H5_VFD_MAX);
    if (ret < 0 || strncmp(buf, "arg=", 4) != 0)
        TEST_ERROR;
    ret = format_args(buf, "VC", "arg", (int)H5_VOL_MAX);
    if (ret < 0 || strncmp(buf, "arg=", 4) != 0)
        TEST_ERROR;

    for (u = 0; u < NELMTS(known); u++) {
        ret = format_args(buf, known[u].code, "arg", known[u].value);
        VERIFY_FMT(ret, buf, known[u].expected);
    }

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_callbacks
 *
 * Purpose:     Formats callback function arguments, which are shown as
 *              a pointer.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */

/* Formats a callback of the given type and checks the result */
#define VERIFY_CALLBACK(code, cb_type)                                                                       \
    do {                                                                                                     \
        cb_type cb = (cb_type)(uintptr_t)0x1234;                                                             \
                                                                                                             \
        snprintf(expected, sizeof(expected), "cb=%p", (void *)(uintptr_t)cb);                                \
        ret = format_args(buf, (code), "cb", cb);                                                            \
        VERIFY_FMT(ret, buf, expected);                                                                      \
    } while (0)

static int
test_callbacks(void)
{
    char   buf[TRACE_BUF_SIZE];
    char   expected[64];
    herr_t ret;

    TESTING("formatting of callback arguments");

    VERIFY_CALLBACK("AO", H5A_operator2_t);
    VERIFY_CALLBACK("DA", H5D_append_cb_t);
    VERIFY_CALLBACK("Dg", H5D_gather_func_t);
    VERIFY_CALLBACK("DO", H5D_operator_t);
    VERIFY_CALLBACK("DS", H5D_scatter_func_t);
    VERIFY_CALLBACK("EA", H5E_auto2_t);
    VERIFY_CALLBACK("EC", H5ES_event_complete_func_t);
    VERIFY_CALLBACK("EI", H5ES_event_insert_func_t);
    VERIFY_CALLBACK("FF", H5F_flush_cb_t);
    VERIFY_CALLBACK("Hc", H5_atclose_func_t);
    VERIFY_CALLBACK("ID", H5I_future_discard_func_t);
    VERIFY_CALLBACK("If", H5I_free_t);
    VERIFY_CALLBACK("II", H5I_iterate_func_t);
    VERIFY_CALLBACK("IR", H5I_future_realize_func_t);
    VERIFY_CALLBACK("IS", H5I_search_func_t);
    VERIFY_CALLBACK("LI", H5L_iterate2_t);
    VERIFY_CALLBACK("Lt", H5L_elink_traverse_t);
    VERIFY_CALLBACK("Ma", H5MM_allocate_t);
    VERIFY_CALLBACK("Mf", H5MM_free_t);
    VERIFY_CALLBACK("OI", H5O_iterate2_t);
    VERIFY_CALLBACK("Os", H5O_mcdt_search_cb_t);
    VERIFY_CALLBACK("Pc", H5P_cls_create_func_t);
    VERIFY_CALLBACK("PC", H5P_prp_create_func_t);
    VERIFY_CALLBACK("PD", H5P_prp_delete_func_t);
    VERIFY_CALLBACK("PG", H5P_prp_get_func_t);
    VERIFY_CALLBACK("Pi", H5P_iterate_t);
    VERIFY_CALLBACK("Pl", H5P_cls_close_func_t);
    VERIFY_CALLBACK("PL", H5P_prp_close_func_t);
    VERIFY_CALLBACK("PM", H5P_prp_compare_func_t);
    VERIFY_CALLBACK("Po", H5P_cls_copy_func_t);
    VERIFY_CALLBACK("PO", H5P_prp_copy_func_t);
    VERIFY_CALLBACK("PS", H5P_prp_set_func_t);
    VERIFY_CALLBACK("TC", H5T_conv_t);
    VERIFY_CALLBACK("TE", H5T_conv_except_func_t);
    VERIFY_CALLBACK("VN", H5VL_request_notify_t);
    VERIFY_CALLBACK("ZF", H5Z_filter_func_t);
#ifndef H5_NO_DEPRECATED_SYMBOLS
    VERIFY_CALLBACK("Ao", H5A_operator1_t);
    VERIFY_CALLBACK("Ea", H5E_auto1_t);
    VERIFY_CALLBACK("Gi", H5G_iterate_t);
    VERIFY_CALLBACK("Li", H5L_iterate1_t);
    VERIFY_CALLBACK("Oi", H5O_iterate1_t);
#endif
#ifdef H5_HAVE_MAP_API
    VERIFY_CALLBACK("MI", H5M_iterate_t);
#endif

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_scalars
 *
 * Purpose:     Formats numbers, addresses, tokens and other plain values.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_scalars(void)
{
    H5O_token_t  token;
    char         buf[TRACE_BUF_SIZE];
    char         expected[128];
    herr_t       ret;
    H5Z_class2_t filter_cls;
    H5E_error2_t error_info;
    int          dummy = 0;
    int          i;

    TESTING("formatting of scalar arguments");

    ret = format_args(buf, "a", "addr", (haddr_t)2048);
    VERIFY_FMT(ret, buf, "addr=2048");
    ret = format_args(buf, "a", "addr", HADDR_UNDEF);
    VERIFY_FMT(ret, buf, "addr=UNDEF");

    ret = format_args(buf, "d", "x", 1.5);
    VERIFY_FMT(ret, buf, "x=1.5");

    ret = format_args(buf, "h", "size", (hsize_t)12);
    VERIFY_FMT(ret, buf, "size=12");
    ret = format_args(buf, "h", "size", H5S_UNLIMITED);
    VERIFY_FMT(ret, buf, "size=H5S_UNLIMITED");

    ret = format_args(buf, "Hs", "n", (hssize_t)-7);
    VERIFY_FMT(ret, buf, "n=-7");

    ret = format_args(buf, "o", "offset", (off_t)99);
    VERIFY_FMT(ret, buf, "offset=99");

    ret = format_args(buf, "Ro", "ref", (hobj_ref_t)77);
    VERIFY_FMT(ret, buf, "ref=Reference Object=77");

    ret = format_args(buf, "Ul", "n", 123456UL);
    VERIFY_FMT(ret, buf, "n=123456");
    ret = format_args(buf, "UL", "n", 123456789012ULL);
    VERIFY_FMT(ret, buf, "n=123456789012");

    ret = format_args(buf, "z", "n", (size_t)31);
    VERIFY_FMT(ret, buf, "n=31");
    ret = format_args(buf, "Zs", "n", (ssize_t)-31);
    VERIFY_FMT(ret, buf, "n=-31");

    /* Generic pointers */
    snprintf(expected, sizeof(expected), "p=%p", (void *)&dummy);
    ret = format_args(buf, "x", "p", (void *)&dummy);
    VERIFY_FMT(ret, buf, expected);
    ret = format_args(buf, "x", "p", (void *)NULL);
    VERIFY_FMT(ret, buf, "p=NULL");
    snprintf(expected, sizeof(expected), "p=%p", (void *)&filter_cls);
    ret = format_args(buf, "Zc", "p", &filter_cls);
    VERIFY_FMT(ret, buf, expected);
    snprintf(expected, sizeof(expected), "p=%p", (void *)&error_info);
    ret = format_args(buf, "Ee", "p", &error_info);
    VERIFY_FMT(ret, buf, expected);
#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        H5G_stat_t statbuf;

        snprintf(expected, sizeof(expected), "p=%p", (void *)&statbuf);
        ret = format_args(buf, "Gs", "p", &statbuf);
        VERIFY_FMT(ret, buf, expected);
    }
#endif

    /* Object token, shown as hexadecimal bytes */
    for (i = 0; i < H5O_MAX_TOKEN_SIZE; i++) {
        token.__data[i] = (uint8_t)(i + 0xa0);
        snprintf(expected + 6 + 2 * i, 3, "%02x", (unsigned)(i + 0xa0));
    }
    memcpy(expected, "token=", 6);
    ret = format_args(buf, "k", "token", token);
    VERIFY_FMT(ret, buf, expected);

    /* Placeholders for arguments of an unsupported or unknown type */
    ret = format_args(buf, "#", "arg");
    VERIFY_FMT(ret, buf, "arg=Unsupported type slipped through!");
    ret = format_args(buf, "!", "arg");
    VERIFY_FMT(ret, buf, "arg=Unknown type slipped through!");

    /* Several arguments, and a return value, which has no name */
    ret = format_args(buf, "IuIsb", "a", 1U, "b", -2, "c", true);
    VERIFY_FMT(ret, buf, "a=1, b=-2, c=TRUE");
    ret = format_args(buf, "e", (const char *)NULL, SUCCEED);
    VERIFY_FMT(ret, buf, "SUCCEED");
    ret = format_args(buf, "");
    VERIFY_FMT(ret, buf, "");

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_structs
 *
 * Purpose:     Formats the structs that are passed by value.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_structs(void)
{
    H5A_info_t                  ainfo;
    H5AC_cache_config_t         cc;
    H5AC_cache_image_config_t   cic;
    H5FD_file_image_callbacks_t ficb;
    H5FD_class_t                cls;
    H5F_info2_t                 finfo;
    char                        buf[TRACE_BUF_SIZE];
    herr_t                      ret;
    int                         mode;
    int                         cset;

    TESTING("formatting of struct arguments");

    /* Attribute info, with every character set and some that do not exist */
    memset(&ainfo, 0, sizeof(ainfo));
    ainfo.corder_valid = true;
    ainfo.corder       = 5;
    ainfo.data_size    = 16;
    for (cset = -2; cset <= 20; cset++) {
        ainfo.cset = (H5T_cset_t)cset;
        ret        = format_args(buf, "Ai", "ainfo", ainfo);
        if (ret < 0 || strncmp(buf, "ainfo={TRUE, 5, ", 16) != 0)
            TEST_ERROR;
    }
    ainfo.cset = H5T_CSET_ASCII;
    ret        = format_args(buf, "Ai", "ainfo", ainfo);
    if (ret < 0 || NULL == strstr(buf, "H5T_CSET_ASCII"))
        TEST_ERROR;

    /* Metadata cache configuration, with every resize mode and some that do not exist */
    memset(&cc, 0, sizeof(cc));
    cc.version = H5AC__CURR_CACHE_CONFIG_VERSION;
    strcpy(cc.trace_file_name, "trace_file");
    for (mode = -1; mode <= 5; mode++) {
        cc.incr_mode       = (enum H5C_cache_incr_mode)mode;
        cc.flash_incr_mode = (enum H5C_cache_flash_incr_mode)mode;
        cc.decr_mode       = (enum H5C_cache_decr_mode)mode;
        ret                = format_args(buf, "Cc", "config", cc);
        if (ret < 0 || strncmp(buf, "config={", 8) != 0 || NULL == strstr(buf, "'trace_file'"))
            TEST_ERROR;
    }
    cc.incr_mode       = H5C_incr__threshold;
    cc.flash_incr_mode = H5C_flash_incr__add_space;
    cc.decr_mode       = H5C_decr__age_out_with_threshold;
    ret                = format_args(buf, "Cc", "config", cc);
    if (ret < 0 || NULL == strstr(buf, "H5C_incr__threshold") ||
        NULL == strstr(buf, "H5C_flash_incr__add_space") ||
        NULL == strstr(buf, "H5C_decr__age_out_with_threshold"))
        TEST_ERROR;

    /* Metadata cache image configuration */
    memset(&cic, 0, sizeof(cic));
    cic.version            = 1;
    cic.generate_image     = true;
    cic.save_resize_status = false;
    cic.entry_ageout       = -1;
    ret                    = format_args(buf, "CC", "config", cic);
    VERIFY_FMT(ret, buf, "config={1, TRUE, FALSE, -1}");

    /* File image callbacks */
    memset(&ficb, 0, sizeof(ficb));
    ret = format_args(buf, "DI", "callbacks", ficb);
    if (ret < 0 || strncmp(buf, "callbacks={", 11) != 0)
        TEST_ERROR;

    /* File driver class, with every file close degree and one that does not exist */
    memset(&cls, 0, sizeof(cls));
    cls.name    = "driver";
    cls.maxaddr = 4096;
    for (mode = 0; mode <= 4; mode++) {
        cls.fc_degree = (H5F_close_degree_t)mode;
        ret           = format_args(buf, "FC", "cls", cls);
        if (ret < 0 || strncmp(buf, "cls={'driver', 4096, ", 21) != 0)
            TEST_ERROR;
    }
    cls.fc_degree = H5F_CLOSE_SEMI;
    ret           = format_args(buf, "FC", "cls", cls);
    VERIFY_FMT(ret, buf, "cls={'driver', 4096, H5F_CLOSE_SEMI, ...}");

    /* File info */
    memset(&finfo, 0, sizeof(finfo));
    finfo.super.version             = 3;
    finfo.super.super_size          = 48;
    finfo.super.super_ext_size      = 1;
    finfo.free.version              = 2;
    finfo.free.meta_size            = 4;
    finfo.free.tot_space            = 5;
    finfo.sohm.version              = 6;
    finfo.sohm.hdr_size             = 7;
    finfo.sohm.msgs_info.index_size = 8;
    finfo.sohm.msgs_info.heap_size  = 9;
    ret                             = format_args(buf, "FI", "finfo", finfo);
    VERIFY_FMT(ret, buf, "finfo={{3, 48, 1}, {2, 4, 5}, {6, 7, {8, 9}}}");

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        H5G_info_t ginfo;

        /* Group info, with every storage type and some that do not exist */
        memset(&ginfo, 0, sizeof(ginfo));
        ginfo.nlinks = 3;
        for (mode = -2; mode <= 4; mode++) {
            ginfo.storage_type = (H5G_storage_type_t)mode;
            ret                = format_args(buf, "GI", "ginfo", ginfo);
            if (ret < 0 || strncmp(buf, "ginfo={", 7) != 0)
                TEST_ERROR;
        }
        ginfo.storage_type = H5G_STORAGE_TYPE_DENSE;
        ret                = format_args(buf, "GI", "ginfo", ginfo);
        if (ret < 0 || NULL == strstr(buf, "H5G_STORAGE_TYPE_DENSE"))
            TEST_ERROR;
    }
#endif

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_arrays
 *
 * Purpose:     Formats pointer and array arguments. The values of an array
 *              are shown when another argument gives its size.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_arrays(void)
{
    hsize_t            hsizes[3]  = {1, H5S_UNLIMITED, 3};
    hssize_t           hssizes[2] = {-1, 2};
    int                ints[2]    = {-3, 4};
    unsigned           uints[2]   = {5, 6};
    unsigned long      ulongs[2]  = {7, 8};
    unsigned long long ullongs[2] = {9, 10};
    size_t             sizes[2]   = {11, 12};
    ssize_t            ssizes[2]  = {-13, 14};
    void              *ptrs[2];
    double             dbl      = 0.0;
    const char        *str      = "text";
    hid_t              space_id = H5I_INVALID_HID;
    hsize_t            dims[2]  = {4, 6};
    char               buf[TRACE_BUF_SIZE];
    char               expected[256];
    herr_t             ret;

    TESTING("formatting of pointer and array arguments");

    /* Arrays whose size is given by the first argument */
    snprintf(expected, sizeof(expected), "n=3, buf=%p {1, H5S_UNLIMITED, 3}", (void *)hsizes);
    ret = format_args(buf, "Iu*[a0]h", "n", 3U, "buf", hsizes);
    VERIFY_FMT(ret, buf, expected);

    snprintf(expected, sizeof(expected), "n=2, buf=%p {-1, 2}", (void *)hssizes);
    ret = format_args(buf, "Is*[a0]Hs", "n", 2, "buf", hssizes);
    VERIFY_FMT(ret, buf, expected);

    snprintf(expected, sizeof(expected), "n=2, buf=%p {-3, 4}", (void *)ints);
    ret = format_args(buf, "z*[a0]Is", "n", (size_t)2, "buf", ints);
    VERIFY_FMT(ret, buf, expected);

    snprintf(expected, sizeof(expected), "n=2, buf=%p {5, 6}", (void *)uints);
    ret = format_args(buf, "h*[a0]Iu", "n", (hsize_t)2, "buf", uints);
    VERIFY_FMT(ret, buf, expected);

    snprintf(expected, sizeof(expected), "n=2, buf=%p {7, 8}", (void *)ulongs);
    ret = format_args(buf, "Ul*[a0]Ul", "n", 2UL, "buf", ulongs);
    VERIFY_FMT(ret, buf, expected);

    snprintf(expected, sizeof(expected), "n=2, buf=%p {9, 10}", (void *)ullongs);
    ret = format_args(buf, "UL*[a0]UL", "n", 2ULL, "buf", ullongs);
    VERIFY_FMT(ret, buf, expected);

    snprintf(expected, sizeof(expected), "n=2, buf=%p {11, 12}", (void *)sizes);
    ret = format_args(buf, "Hs*[a0]z", "n", (hssize_t)2, "buf", sizes);
    VERIFY_FMT(ret, buf, expected);

    snprintf(expected, sizeof(expected), "n=2, buf=%p {-13, 14}", (void *)ssizes);
    ret = format_args(buf, "Zs*[a0]Zs", "n", (ssize_t)2, "buf", ssizes);
    VERIFY_FMT(ret, buf, expected);

    ptrs[0] = &dbl;
    ptrs[1] = NULL;
    snprintf(expected, sizeof(expected), "n=2, buf=%p {%p, NULL}", (void *)ptrs, (void *)&dbl);
    ret = format_args(buf, "Iu*[a0]x", "n", 2U, "buf", ptrs);
    VERIFY_FMT(ret, buf, expected);

    /* The size of the second array is given by the second argument */
    snprintf(expected, sizeof(expected), "a=%p, n=2, b=%p {5, 6}", (void *)ints, (void *)uints);
    ret = format_args(buf, "*IsIu*[a1]Iu", "a", ints, "n", 2U, "b", uints);
    VERIFY_FMT(ret, buf, expected);

    /* The rank of a simple dataspace is the size of the array */
    if ((space_id = H5Screate_simple(2, dims, NULL)) < 0)
        TEST_ERROR;
    ret = format_args(buf, "i*[a0]h", "space", space_id, "dims", dims);
    snprintf(expected, sizeof(expected), "dims=%p {4, 6}", (void *)dims);
    if (ret < 0 || NULL == strstr(buf, "(dspace), ") || NULL == strstr(buf, expected))
        TEST_ERROR;
    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    space_id = H5I_INVALID_HID;

    /* Arrays of a fixed or unknown size only show the pointer */
    snprintf(expected, sizeof(expected), "buf=%p", (void *)hsizes);
    ret = format_args(buf, "*[3]h", "buf", hsizes);
    VERIFY_FMT(ret, buf, expected);
    ret = format_args(buf, "*h", "buf", hsizes);
    VERIFY_FMT(ret, buf, expected);

    /* Pointers to types that are never shown as an array */
    snprintf(expected, sizeof(expected), "p=%p", (void *)&dbl);
    ret = format_args(buf, "*d", "p", &dbl);
    VERIFY_FMT(ret, buf, expected);
    ret = format_args(buf, "*Hc", "p", &dbl);
    VERIFY_FMT(ret, buf, expected);
    ret = format_args(buf, "*It", "p", &dbl);
    VERIFY_FMT(ret, buf, expected);
    ret = format_args(buf, "*Ux", "p", &dbl);
    VERIFY_FMT(ret, buf, expected);
    ret = format_args(buf, "*Zf", "p", &dbl);
    VERIFY_FMT(ret, buf, expected);
    ret = format_args(buf, "**x", "p", &dbl);
    VERIFY_FMT(ret, buf, expected);

    /* Strings are shown, pointers to strings are not */
    ret = format_args(buf, "*s", "name", str);
    VERIFY_FMT(ret, buf, "name=\"text\"");
    snprintf(expected, sizeof(expected), "name=%p", (void *)&str);
    ret = format_args(buf, "**s", "name", &str);
    VERIFY_FMT(ret, buf, expected);

    /* Null pointers */
    ret = format_args(buf, "*s*h*x", "a", (char *)NULL, "b", (hsize_t *)NULL, "c", (void *)NULL);
    VERIFY_FMT(ret, buf, "a=NULL, b=NULL, c=NULL");

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Sclose(space_id);
    }
    H5E_END_TRY
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_ids
 *
 * Purpose:     Formats IDs of every type, and property list classes.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */

/* Formats an ID and checks that the result ends with the given text */
#define VERIFY_ID(id, suffix)                                                                                \
    do {                                                                                                     \
        ret = format_args(buf, "i", "id", (hid_t)(id));                                                      \
        if (ret < 0 || strlen(buf) < strlen(suffix) ||                                                       \
            strcmp(buf + strlen(buf) - strlen(suffix), (suffix)) != 0) {                                     \
            H5_FAILED();                                                                                     \
            printf("    line %d: expected '...%s', got '%s' (ret = %d)\n", __LINE__, (suffix), buf,          \
                   (int)ret);                                                                                \
            goto error;                                                                                      \
        }                                                                                                    \
    } while (0)

/* Formats a predefined datatype, which is shown by name */
#define VERIFY_DTYPE(dtype)                                                                                  \
    do {                                                                                                     \
        ret = format_args(buf, "i", "id", (hid_t)(dtype));                                                   \
        VERIFY_FMT(ret, buf, "id=" #dtype);                                                                  \
    } while (0)

static int
test_ids(void)
{
    hid_t   fapl_id   = H5I_INVALID_HID;
    hid_t   file_id   = H5I_INVALID_HID;
    hid_t   group_id  = H5I_INVALID_HID;
    hid_t   space_id  = H5I_INVALID_HID;
    hid_t   dset_id   = H5I_INVALID_HID;
    hid_t   attr_id   = H5I_INVALID_HID;
    hid_t   dtype_id  = H5I_INVALID_HID;
    hid_t   estack_id = H5I_INVALID_HID;
    hid_t   iter_id   = H5I_INVALID_HID;
    hid_t   es_id     = H5I_INVALID_HID;
    hid_t   vol_id    = H5I_INVALID_HID;
    hsize_t dims[1]   = {4};
    char    buf[TRACE_BUF_SIZE];
    herr_t  ret;

    TESTING("formatting of ID arguments");

    ret = format_args(buf, "i", "id", (hid_t)H5P_DEFAULT);
    VERIFY_FMT(ret, buf, "id=H5P_DEFAULT");
    ret = format_args(buf, "i", "id", (hid_t)H5I_INVALID_HID);
    VERIFY_FMT(ret, buf, "id=FAIL");

    /* A file in memory, with one object of each type */
    if ((fapl_id = H5Pcreate(H5P_FILE_ACCESS)) < 0)
        TEST_ERROR;
    if (H5Pset_fapl_core(fapl_id, (size_t)65536, false) < 0)
        TEST_ERROR;
    if ((file_id = H5Fcreate("trace_args.h5", H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) < 0)
        TEST_ERROR;
    if ((group_id = H5Gcreate2(file_id, "group", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if ((space_id = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, "dset", H5T_NATIVE_INT, space_id, H5P_DEFAULT, H5P_DEFAULT,
                              H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if ((attr_id = H5Acreate2(dset_id, "attr", H5T_NATIVE_INT, space_id, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if ((dtype_id = H5Tcopy(H5T_NATIVE_INT)) < 0)
        TEST_ERROR;
    if ((estack_id = H5Eget_current_stack()) < 0)
        TEST_ERROR;
    if ((iter_id = H5Ssel_iter_create(space_id, (size_t)1, 0)) < 0)
        TEST_ERROR;
    if ((es_id = H5EScreate()) < 0)
        TEST_ERROR;
    if ((vol_id = H5VLget_connector_id_by_name("native")) < 0)
        TEST_ERROR;

    VERIFY_ID(file_id, " (file)");
    VERIFY_ID(group_id, " (group)");
    VERIFY_ID(space_id, " (dspace)");
    VERIFY_ID(dset_id, " (dset)");
    VERIFY_ID(attr_id, " (attr)");
    VERIFY_ID(dtype_id, " (dtype)");
    VERIFY_ID(fapl_id, " (genprop list)");
    VERIFY_ID(H5P_FILE_ACCESS, " (genprop class)");
    VERIFY_ID(H5FD_SEC2, " (file driver)");
    VERIFY_ID(vol_id, " (VOL plugin)");
    VERIFY_ID(H5E_ERR_CLS, " (err class)");
    VERIFY_ID(H5E_DATASET, " (err msg)");
    VERIFY_ID(estack_id, " (err stack)");
    VERIFY_ID(iter_id, " (dataspace selection iterator)");
    VERIFY_ID(es_id, " (event set)");

    /* IDs that are not registered */
    VERIFY_ID(FAKE_ID(H5I_MAP), " (map)");
    VERIFY_ID(FAKE_ID(0), " (unknown class)");
    VERIFY_ID(FAKE_ID(H5I_NTYPES), " (ntypes - error)");
    VERIFY_ID(FAKE_ID(H5I_NTYPES + 10), " (unknown class)");
    VERIFY_ID(FAKE_ID(H5I_DATASPACE), " (dspace)");

    /* Predefined datatypes */
    VERIFY_DTYPE(H5T_NATIVE_SCHAR);
    VERIFY_DTYPE(H5T_NATIVE_UCHAR);
    VERIFY_DTYPE(H5T_NATIVE_SHORT);
    VERIFY_DTYPE(H5T_NATIVE_USHORT);
    VERIFY_DTYPE(H5T_NATIVE_INT);
    VERIFY_DTYPE(H5T_NATIVE_UINT);
    VERIFY_DTYPE(H5T_NATIVE_LONG);
    VERIFY_DTYPE(H5T_NATIVE_ULONG);
    VERIFY_DTYPE(H5T_NATIVE_LLONG);
    VERIFY_DTYPE(H5T_NATIVE_ULLONG);
#ifdef H5_HAVE__FLOAT16
    VERIFY_DTYPE(H5T_NATIVE_FLOAT16);
#endif
    VERIFY_DTYPE(H5T_NATIVE_FLOAT);
    VERIFY_DTYPE(H5T_NATIVE_DOUBLE);
    VERIFY_DTYPE(H5T_NATIVE_LDOUBLE);
#ifdef H5_HAVE_COMPLEX_NUMBERS
    VERIFY_DTYPE(H5T_NATIVE_FLOAT_COMPLEX);
    VERIFY_DTYPE(H5T_NATIVE_DOUBLE_COMPLEX);
    VERIFY_DTYPE(H5T_NATIVE_LDOUBLE_COMPLEX);
#endif
    VERIFY_DTYPE(H5T_IEEE_F16BE);
    VERIFY_DTYPE(H5T_IEEE_F16LE);
    VERIFY_DTYPE(H5T_IEEE_F32BE);
    VERIFY_DTYPE(H5T_IEEE_F32LE);
    VERIFY_DTYPE(H5T_IEEE_F64BE);
    VERIFY_DTYPE(H5T_IEEE_F64LE);
    VERIFY_DTYPE(H5T_FLOAT_BFLOAT16BE);
    VERIFY_DTYPE(H5T_FLOAT_BFLOAT16LE);
    VERIFY_DTYPE(H5T_FLOAT_F8E4M3);
    VERIFY_DTYPE(H5T_FLOAT_F8E5M2);
    VERIFY_DTYPE(H5T_FLOAT_F6E2M3);
    VERIFY_DTYPE(H5T_FLOAT_F6E3M2);
    VERIFY_DTYPE(H5T_FLOAT_F4E2M1);
    VERIFY_DTYPE(H5T_COMPLEX_IEEE_F16BE);
    VERIFY_DTYPE(H5T_COMPLEX_IEEE_F16LE);
    VERIFY_DTYPE(H5T_COMPLEX_IEEE_F32BE);
    VERIFY_DTYPE(H5T_COMPLEX_IEEE_F32LE);
    VERIFY_DTYPE(H5T_COMPLEX_IEEE_F64BE);
    VERIFY_DTYPE(H5T_COMPLEX_IEEE_F64LE);
    VERIFY_DTYPE(H5T_STD_I8BE);
    VERIFY_DTYPE(H5T_STD_I8LE);
    VERIFY_DTYPE(H5T_STD_I16BE);
    VERIFY_DTYPE(H5T_STD_I16LE);
    VERIFY_DTYPE(H5T_STD_I32BE);
    VERIFY_DTYPE(H5T_STD_I32LE);
    VERIFY_DTYPE(H5T_STD_I64BE);
    VERIFY_DTYPE(H5T_STD_I64LE);
    VERIFY_DTYPE(H5T_STD_U8BE);
    VERIFY_DTYPE(H5T_STD_U8LE);
    VERIFY_DTYPE(H5T_STD_U16BE);
    VERIFY_DTYPE(H5T_STD_U16LE);
    VERIFY_DTYPE(H5T_STD_U32BE);
    VERIFY_DTYPE(H5T_STD_U32LE);
    VERIFY_DTYPE(H5T_STD_U64BE);
    VERIFY_DTYPE(H5T_STD_U64LE);
    VERIFY_DTYPE(H5T_STD_B8BE);
    VERIFY_DTYPE(H5T_STD_B8LE);
    VERIFY_DTYPE(H5T_STD_B16BE);
    VERIFY_DTYPE(H5T_STD_B16LE);
    VERIFY_DTYPE(H5T_STD_B32BE);
    VERIFY_DTYPE(H5T_STD_B32LE);
    VERIFY_DTYPE(H5T_STD_B64BE);
    VERIFY_DTYPE(H5T_STD_B64LE);
    VERIFY_DTYPE(H5T_C_S1);
    VERIFY_DTYPE(H5T_FORTRAN_S1);

    /* Property list classes are shown by name, or as a number if there is no such class */
    ret = format_args(buf, "p", "cls", H5P_FILE_ACCESS);
    VERIFY_FMT(ret, buf, "cls=file access");
    H5E_BEGIN_TRY
    {
        ret = format_args(buf, "p", "cls", FAKE_ID(H5I_NTYPES));
    }
    H5E_END_TRY
    if (ret < 0 || strncmp(buf, "cls=", 4) != 0 || !isdigit((unsigned char)buf[4]))
        TEST_ERROR;

    if (H5VLclose(vol_id) < 0)
        TEST_ERROR;
    if (H5ESclose(es_id) < 0)
        TEST_ERROR;
    if (H5Ssel_iter_close(iter_id) < 0)
        TEST_ERROR;
    if (H5Eclose_stack(estack_id) < 0)
        TEST_ERROR;
    if (H5Tclose(dtype_id) < 0)
        TEST_ERROR;
    if (H5Aclose(attr_id) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    if (H5Gclose(group_id) < 0)
        TEST_ERROR;
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fapl_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5VLclose(vol_id);
        H5ESclose(es_id);
        H5Ssel_iter_close(iter_id);
        H5Eclose_stack(estack_id);
        H5Tclose(dtype_id);
        H5Aclose(attr_id);
        H5Dclose(dset_id);
        H5Sclose(space_id);
        H5Gclose(group_id);
        H5Fclose(file_id);
        H5Pclose(fapl_id);
    }
    H5E_END_TRY
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_bad_types
 *
 * Purpose:     Checks that formatting fails for type codes that do not
 *              exist and for types that cannot be passed by value.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_bad_types(void)
{
    /* The first letters of the two-letter type codes */
    static const char groups[] = "ACDEFHILMOPRSTUVZ";
    char              buf[TRACE_BUF_SIZE];
    char              type[3];
    herr_t            ret;
    size_t            u;

    TESTING("formatting of arguments with a bad type");

    /* No two-letter type code ends with '?' */
    type[1] = '?';
    type[2] = '\0';
    for (u = 0; u < strlen(groups); u++) {
        type[0] = groups[u];
        ret     = format_args(buf, type, "arg", 0);
        if (ret >= 0 || strncmp(buf, "arg=", 4) != 0) {
            H5_FAILED();
            printf("    type '%s': got '%s' (ret = %d)\n", type, buf, (int)ret);
            goto error;
        }
    }

    ret = format_args(buf, "A?", "arg", 0);
    VERIFY_BAD(ret, buf, "arg=BADTYPE(A?)");
    ret = format_args(buf, "Q?", "arg", 0);
    VERIFY_BAD(ret, buf, "arg=BADTYPE(Q?)");
    ret = format_args(buf, "q", "arg", 0);
    VERIFY_BAD(ret, buf, "arg=BADTYPE(q)");

    /* Strings are always passed as a pointer */
    ret = format_args(buf, "s", "arg", "text");
    VERIFY_BAD(ret, buf, "arg=BADTYPE(s)");

    /* References are arrays or opaque, so they are never passed by value */
    ret = format_args(buf, "Rd", "ref");
    VERIFY_BAD(ret, buf, "ref=Reference Region");
    ret = format_args(buf, "Rr", "ref");
    VERIFY_BAD(ret, buf, "ref=Reference Opaque");

    /* The arguments before the bad one are still formatted */
    ret = format_args(buf, "Iuq", "n", 8U, "arg", 0);
    VERIFY_BAD(ret, buf, "n=8, arg=BADTYPE(q)");

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    trace_calls
 *
 * Purpose:     Restarts the library with tracing set by the HDF5_DEBUG
 *              environment variable, traces a call to a function that
 *              calls another function, and reads the trace output into buf.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
trace_calls(const char *debug_flags, char *buf)
{
    char   env_value[64];
    FILE  *file = NULL;
    double start_outer, start_inner;
    size_t nread;
    int    fd = -1;

    /* The library reads HDF5_DEBUG when it starts, and closes the file when it shuts down */
    if (H5close() < 0)
        TEST_ERROR;
    if ((fd = HDopen(TRACE_FILENAME, O_WRONLY | O_CREAT | O_TRUNC, H5_POSIX_CREATE_MODE_RW)) < 0)
        TEST_ERROR;
    snprintf(env_value, sizeof(env_value), "%d %s", fd, debug_flags);
    if (HDsetenv("HDF5_DEBUG", env_value, 1) < 0)
        TEST_ERROR;
    if (H5open() < 0)
        TEST_ERROR;

    start_outer = H5_trace(NULL, "outer_func", "Iu*s", "n", 3U, "name", "abc");
    start_inner = H5_trace(NULL, "inner_func", "");
    H5_trace(&start_inner, "inner_func", "e", (const char *)NULL, SUCCEED);
    H5_trace(&start_outer, "outer_func", "t", (const char *)NULL, true);

    /* A function that does not call another function */
    start_outer = H5_trace(NULL, "leaf_func", "b", "flag", false);
    H5_trace(&start_outer, "leaf_func", "Is", (const char *)NULL, 7);

    if (HDsetenv("HDF5_DEBUG", "", 1) < 0)
        TEST_ERROR;
    if (H5close() < 0)
        TEST_ERROR;
    fd = -1;

    if (NULL == (file = fopen(TRACE_FILENAME, "r")))
        TEST_ERROR;
    nread      = fread(buf, 1, TRACE_BUF_SIZE - 1, file);
    buf[nread] = '\0';
    if (fclose(file) < 0)
        TEST_ERROR;
    HDremove(TRACE_FILENAME);

    if (H5open() < 0)
        TEST_ERROR;

    return SUCCEED;

error:
    if (fd >= 0)
        HDclose(fd);
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    test_trace
 *
 * Purpose:     Checks the output of H5_trace() for nested calls, with
 *              and without the options to show only the top-level calls
 *              and to show times.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_trace(void)
{
    char buf[TRACE_BUF_SIZE];

    TESTING("tracing of API calls");

    /* Without HDF5_DEBUG, tracing is off */
    if (H5_trace(NULL, "untraced_func", "") > 0.0)
        TEST_ERROR;

#ifdef H5_DEBUG_API
    /* The library traces its own API calls, which end up in the same output */
    SKIPPED();
    puts("    the library was built with API tracing");
    (void)buf;
#else
    /* All calls */
    if (trace_calls("trace", buf) < 0)
        TEST_ERROR;
    if (strcmp(buf, "outer_func(n=3, name=\"abc\") = <delayed>\n"
                    "+  inner_func() = SUCCEED;\n"
                    "outer_func = TRUE;\n"
                    "leaf_func(flag=FALSE) = 7;\n") != 0) {
        H5_FAILED();
        printf("    unexpected trace output:\n%s\n", buf);
        goto error;
    }

    /* Top-level calls only */
    if (trace_calls("ttop", buf) < 0)
        TEST_ERROR;
    if (strcmp(buf, "outer_func(n=3, name=\"abc\") = TRUE;\n"
                    "leaf_func(flag=FALSE) = 7;\n") != 0) {
        H5_FAILED();
        printf("    unexpected trace output with ttop:\n%s\n", buf);
        goto error;
    }

    /* With times, which differ from run to run */
    if (trace_calls("ttimes", buf) < 0)
        TEST_ERROR;
    if (buf[0] != '@' || NULL == strstr(buf, " outer_func(n=3, name=\"abc\") = <delayed>\n@") ||
        NULL == strstr(buf, " +  inner_func() = SUCCEED @") || NULL == strstr(buf, "outer_func = TRUE @") ||
        NULL == strstr(buf, " leaf_func(flag=FALSE) = 7 @") || NULL == strstr(buf, " [dt=")) {
        H5_FAILED();
        printf("    unexpected trace output with ttimes:\n%s\n", buf);
        goto error;
    }

    PASSED();
#endif

    return 0;

error:
    return 1;
}

int
main(void)
{
    int nerrors = 0;

    h5_test_init();

    nerrors += test_enums();
    nerrors += test_callbacks();
    nerrors += test_scalars();
    nerrors += test_structs();
    nerrors += test_arrays();
    nerrors += test_ids();
    nerrors += test_bad_types();

    /* This test restarts the library, so it is the last one */
    nerrors += test_trace();

    if (nerrors) {
        printf("***** %d FAILURE%s! *****\n", nerrors, 1 == nerrors ? "" : "S");
        exit(EXIT_FAILURE);
    }

    puts("All API tracing tests passed.");

    exit(EXIT_SUCCESS);
}
