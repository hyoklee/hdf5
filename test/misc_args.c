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
 * Purpose:     Tests that the error (H5E*), identifier (H5I*), filter (H5Z*),
 *              plugin (H5PL*), event set (H5ES*), VOL connector (H5VL*) and
 *              file driver (H5FD*) functions reject invalid arguments:
 *              identifiers of the wrong type, null pointers and values that
 *              are out of range.
 */

#include "h5test.h"

#include "H5FDdevelop.h"
#include "H5VLconnector.h"

static int nerrors_g = 0;

/* The identifier that the calls inside BAD_ID use */
static hid_t id = H5I_INVALID_HID;

/* An identifier that none of the functions tested with BAD_ID accepts */
static hid_t wrong_g = H5I_INVALID_HID;

/* The call must fail with a negative value */
#define BAD(call)                                                                                            \
    do {                                                                                                     \
        long long r_;                                                                                        \
        H5E_BEGIN_TRY                                                                                        \
        {                                                                                                    \
            r_ = (call);                                                                                     \
        }                                                                                                    \
        H5E_END_TRY                                                                                          \
        if (r_ >= 0) {                                                                                       \
            if (0 == nerrors_g)                                                                              \
                H5_FAILED();                                                                                 \
            printf("    line %d: %s did not fail\n", __LINE__, #call);                                       \
            nerrors_g++;                                                                                     \
        }                                                                                                    \
    } while (0)

/* The call must fail with a null pointer */
#define BAD_PTR(call)                                                                                        \
    do {                                                                                                     \
        const void *p_;                                                                                      \
        H5E_BEGIN_TRY                                                                                        \
        {                                                                                                    \
            p_ = (call);                                                                                     \
        }                                                                                                    \
        H5E_END_TRY                                                                                          \
        if (p_ != NULL) {                                                                                    \
            if (0 == nerrors_g)                                                                              \
                H5_FAILED();                                                                                 \
            printf("    line %d: %s did not fail\n", __LINE__, #call);                                       \
            nerrors_g++;                                                                                     \
        }                                                                                                    \
    } while (0)

/* The call must fail with zero */
#define BAD_ZERO(call)                                                                                       \
    do {                                                                                                     \
        size_t z_;                                                                                           \
        H5E_BEGIN_TRY                                                                                        \
        {                                                                                                    \
            z_ = (call);                                                                                     \
        }                                                                                                    \
        H5E_END_TRY                                                                                          \
        if (z_ != 0) {                                                                                       \
            if (0 == nerrors_g)                                                                              \
                H5_FAILED();                                                                                 \
            printf("    line %d: %s did not fail\n", __LINE__, #call);                                       \
            nerrors_g++;                                                                                     \
        }                                                                                                    \
    } while (0)

/* The call, which uses `id`, must fail for an invalid identifier */
#define BAD_HID(call)                                                                                        \
    do {                                                                                                     \
        id = H5I_INVALID_HID;                                                                                \
        BAD(call);                                                                                           \
    } while (0)

/* The call, which uses `id`, must fail for an invalid identifier and for a
 * identifier of the wrong type
 */
#define BAD_ID(call)                                                                                         \
    do {                                                                                                     \
        id = H5I_INVALID_HID;                                                                                \
        BAD(call);                                                                                           \
        id = wrong_g;                                                                                        \
        BAD(call);                                                                                           \
    } while (0)

#define START(what)                                                                                          \
    int start_errors_ = nerrors_g;                                                                           \
    TESTING(what)

#define END()                                                                                                \
    do {                                                                                                     \
        if (nerrors_g == start_errors_)                                                                      \
            PASSED();                                                                                        \
    } while (0)

#define FILENAME "misc_args.h5"

static hid_t space_g = H5I_INVALID_HID;
static hid_t fapl_g  = H5I_INVALID_HID;
static hid_t dcpl_g  = H5I_INVALID_HID;

static herr_t
walk_cb(unsigned H5_ATTR_UNUSED n, const H5E_error2_t H5_ATTR_UNUSED *err_desc,
        void H5_ATTR_UNUSED *client_data)
{
    return 0;
}

static herr_t
auto_cb(hid_t H5_ATTR_UNUSED estack, void H5_ATTR_UNUSED *client_data)
{
    return 0;
}

static herr_t
id_iter_cb(hid_t H5_ATTR_UNUSED obj_id, void H5_ATTR_UNUSED *udata)
{
    return 0;
}

static int
id_search_cb(void H5_ATTR_UNUSED *obj, hid_t H5_ATTR_UNUSED obj_id, void H5_ATTR_UNUSED *key)
{
    return 0;
}

static size_t
filter_func(unsigned int H5_ATTR_UNUSED flags, size_t H5_ATTR_UNUSED cd_nelmts,
            const unsigned int H5_ATTR_UNUSED cd_values[], size_t H5_ATTR_UNUSED nbytes,
            size_t H5_ATTR_UNUSED *buf_size, void H5_ATTR_UNUSED **buf)
{
    return 0;
}

static int
es_insert_cb(const H5ES_op_info_t H5_ATTR_UNUSED *op_info, void H5_ATTR_UNUSED *ctx)
{
    return 0;
}

static int
es_complete_cb(const H5ES_op_info_t H5_ATTR_UNUSED *op_info, H5ES_status_t H5_ATTR_UNUSED status,
               hid_t H5_ATTR_UNUSED err_stack, void H5_ATTR_UNUSED *ctx)
{
    return 0;
}

/*-------------------------------------------------------------------------
 * Function:    test_error
 *
 * Purpose:     Error functions
 *-------------------------------------------------------------------------
 */
static void
test_error(void)
{
    hid_t       class_id = H5I_INVALID_HID;
    hid_t       major_id = H5I_INVALID_HID;
    hid_t       minor_id = H5I_INVALID_HID;
    hid_t       stack_id = H5I_INVALID_HID;
    H5E_auto2_t func     = NULL;
    void       *data     = NULL;
    H5E_type_t  type     = H5E_MAJOR;
    unsigned    is_v2    = 0;
    hbool_t     paused   = false;
    char        buf[32];

    START("error functions");

    wrong_g  = space_g;
    class_id = H5Eregister_class("misc_args class", "misc_args", "1.0");
    major_id = H5Ecreate_msg(class_id, H5E_MAJOR, "major");
    minor_id = H5Ecreate_msg(class_id, H5E_MINOR, "minor");
    stack_id = H5Ecreate_stack();

    BAD(H5Eregister_class(NULL, "misc_args", "1.0"));
    BAD(H5Eregister_class("class", NULL, "1.0"));
    BAD(H5Eregister_class("class", "misc_args", NULL));
    BAD_ID(H5Eunregister_class(id));
    BAD_ID(H5Eget_class_name(id, buf, sizeof(buf)));
    BAD_ID(H5Eclose_msg(id));
    BAD_ID(H5Ecreate_msg(id, H5E_MAJOR, "message"));
    BAD(H5Ecreate_msg(class_id, (H5E_type_t)7, "message"));
    BAD(H5Ecreate_msg(class_id, H5E_MAJOR, NULL));
    BAD_ID(H5Eget_msg(id, &type, buf, sizeof(buf)));
    BAD_ID(H5Eset_current_stack(id));
    BAD_ID(H5Eclose_stack(id));
    BAD_ID(H5Eget_num(id));
    BAD_ID(H5Epop(id, 1));
    BAD_ID(H5Epush2(id, __FILE__, __func__, __LINE__, class_id, major_id, minor_id, "message"));
    BAD_ID(H5Eclear2(id));
    BAD_ID(H5Eprint2(id, stdout));
    BAD_ID(H5Ewalk2(id, H5E_WALK_UPWARD, walk_cb, NULL));
    BAD_ID(H5Eget_auto2(id, &func, &data));
    BAD_ID(H5Eset_auto2(id, auto_cb, NULL));
    BAD_ID(H5Eauto_is_v2(id, &is_v2));
    BAD_ID(H5Eappend_stack(id, stack_id, false));
    BAD_ID(H5Eappend_stack(stack_id, id, false));
    BAD_ID(H5Eis_paused(id, &paused));
    BAD(H5Eis_paused(stack_id, NULL));
    BAD_ID(H5Epause_stack(id));
    BAD_ID(H5Eresume_stack(id));
    BAD(H5Eresume_stack(stack_id));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    BAD_PTR(H5Eget_major(H5I_INVALID_HID));
    BAD_PTR(H5Eget_major(space_g));
    BAD_PTR(H5Eget_major(minor_id));
    BAD_PTR(H5Eget_minor(H5I_INVALID_HID));
    BAD_PTR(H5Eget_minor(space_g));
    BAD_PTR(H5Eget_minor(major_id));
#endif

    H5Eclose_stack(stack_id);
    H5Eclose_msg(minor_id);
    H5Eclose_msg(major_id);
    H5Eunregister_class(class_id);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_identifier
 *
 * Purpose:     Identifier functions
 *-------------------------------------------------------------------------
 */
static void
test_identifier(void)
{
    hsize_t num = 0;
    char    buf[32];
    int     object = 0;

    START("identifier functions");

    BAD(H5Iregister(H5I_BADID, &object));
    BAD(H5Iregister(H5I_DATASPACE, &object));
    BAD(H5Iregister((H5I_type_t)1000, &object));
    BAD_PTR(H5Iobject_verify(H5I_INVALID_HID, H5I_DATASPACE));
    BAD_PTR(H5Iobject_verify(space_g, H5I_DATASPACE));
    BAD_PTR(H5Iobject_verify(space_g, (H5I_type_t)1000));
    BAD_PTR(H5Iremove_verify(H5I_INVALID_HID, H5I_DATASPACE));
    BAD_PTR(H5Iremove_verify(space_g, H5I_DATASPACE));
    BAD(H5Iget_type(H5I_INVALID_HID));
    BAD(H5Iget_file_id(H5I_INVALID_HID));
    BAD(H5Iget_file_id(space_g));
    BAD(H5Iget_name(H5I_INVALID_HID, buf, sizeof(buf)));
    BAD(H5Iget_name(space_g, buf, sizeof(buf)));
    BAD(H5Iinc_ref(H5I_INVALID_HID));
    BAD(H5Idec_ref(H5I_INVALID_HID));
    BAD(H5Iget_ref(H5I_INVALID_HID));
    BAD(H5Iclear_type(H5I_DATASPACE, false));
    BAD(H5Iclear_type((H5I_type_t)1000, false));
    BAD(H5Idestroy_type(H5I_DATASPACE));
    BAD(H5Idestroy_type((H5I_type_t)1000));
    BAD(H5Iinc_type_ref(H5I_BADID));
    BAD(H5Iinc_type_ref(H5I_DATASPACE));
    BAD(H5Iinc_type_ref((H5I_type_t)1000));
    BAD(H5Idec_type_ref(H5I_DATASPACE));
    BAD(H5Idec_type_ref((H5I_type_t)1000));
    BAD(H5Iget_type_ref(H5I_BADID));
    BAD(H5Iget_type_ref(H5I_DATASPACE));
    BAD(H5Iget_type_ref((H5I_type_t)1000));
    BAD_PTR(H5Isearch(H5I_DATASPACE, id_search_cb, NULL));
    BAD_PTR(H5Isearch((H5I_type_t)1000, id_search_cb, NULL));
    BAD(H5Iiterate((H5I_type_t)1000, id_iter_cb, NULL));
    BAD(H5Inmembers(H5I_BADID, &num));
    BAD(H5Inmembers(H5I_DATASPACE, &num));
    BAD(H5Inmembers((H5I_type_t)1000, &num));
    BAD(H5Itype_exists(H5I_BADID));
    BAD(H5Itype_exists(H5I_DATASPACE));
    BAD(H5Itype_exists((H5I_type_t)1000) > 0 ? 0 : -1);
    BAD(H5Iis_valid(H5I_INVALID_HID) > 0 ? 0 : -1);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_filter_plugin
 *
 * Purpose:     Filter and plugin functions
 *-------------------------------------------------------------------------
 */
static void
test_filter_plugin(void)
{
    H5Z_class2_t filter_class;
    unsigned     flags = 0;
    unsigned     num   = 0;
    char         buf[4];

    START("filter and plugin functions");

    memset(&filter_class, 0, sizeof(filter_class));
    filter_class.version = H5Z_CLASS_T_VERS;
    filter_class.name    = "misc_args filter";

    BAD(H5Zregister(NULL));
    filter_class.id     = -1;
    filter_class.filter = filter_func;
    BAD(H5Zregister(&filter_class));
    filter_class.id = H5Z_FILTER_MAX + 1;
    BAD(H5Zregister(&filter_class));
    filter_class.id = H5Z_FILTER_RESERVED - 1;
    BAD(H5Zregister(&filter_class));
    filter_class.id     = H5Z_FILTER_RESERVED + 100;
    filter_class.filter = NULL;
    BAD(H5Zregister(&filter_class));
    BAD(H5Zunregister(-1));
    BAD(H5Zunregister(H5Z_FILTER_MAX + 1));
    BAD(H5Zunregister(H5Z_FILTER_DEFLATE));
    BAD(H5Zunregister(H5Z_FILTER_RESERVED + 100));
    BAD(H5Zfilter_avail(-1));
    BAD(H5Zfilter_avail(H5Z_FILTER_MAX + 1));
    BAD(H5Zget_filter_info(H5Z_FILTER_RESERVED + 100, &flags));

    BAD(H5PLget_loading_state(NULL));
    BAD(H5PLappend(NULL));
    BAD(H5PLappend(""));
    BAD(H5PLprepend(NULL));
    BAD(H5PLprepend(""));
    BAD(H5PLreplace(NULL, 0));
    BAD(H5PLreplace("", 0));
    BAD(H5PLreplace("misc_args_path", 1000));
    BAD(H5PLinsert(NULL, 0));
    BAD(H5PLinsert("", 0));
    BAD(H5PLinsert("misc_args_path", 1000));
    BAD(H5PLremove(1000));
    BAD(H5PLget(1000, buf, sizeof(buf)));
    BAD(H5PLsize(NULL));
    if (H5PLsize(&num) >= 0 && num > 0) {
        /* The buffer is too small for the path, which is truncated */
        if (H5PLget(0, buf, sizeof(buf)) < 0) {
            H5_FAILED();
            printf("    H5PLget failed with a small buffer\n");
            nerrors_g++;
        }
    }

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_event_set
 *
 * Purpose:     Event set functions
 *-------------------------------------------------------------------------
 */
static void
test_event_set(void)
{
    hid_t           es_id   = H5I_INVALID_HID;
    size_t          count   = 0;
    uint64_t        counter = 0;
    hbool_t         failed  = false;
    hid_t           connector_ids[2];
    void           *requests[2];
    H5ES_err_info_t err_info[2];
    int             request = 0;

    START("event set functions");

    wrong_g = space_g;
    es_id   = H5EScreate();
    memset(err_info, 0, sizeof(err_info));

    BAD_ID(H5ESinsert_request(id, H5VL_NATIVE, &request));
    BAD(H5ESinsert_request(es_id, H5VL_NATIVE, NULL));
    BAD(H5ESinsert_request(es_id, space_g, &request));
    BAD_ID(H5ESget_count(id, &count));
    BAD_ID(H5ESget_op_counter(id, &counter));
    BAD_ID(H5ESget_requests(id, H5_ITER_INC, connector_ids, requests, 2, &count));
    BAD(H5ESget_requests(es_id, H5_ITER_UNKNOWN, connector_ids, requests, 2, &count));
    BAD(H5ESget_requests(es_id, H5_ITER_N, connector_ids, requests, 2, &count));
    BAD_ID(H5ESwait(id, 0, &count, &failed));
    BAD(H5ESwait(es_id, 0, NULL, &failed));
    BAD(H5ESwait(es_id, 0, &count, NULL));
    BAD_ID(H5EScancel(id, &count, &failed));
    BAD(H5EScancel(es_id, NULL, &failed));
    BAD(H5EScancel(es_id, &count, NULL));
    BAD_ID(H5ESget_err_status(id, &failed));
    BAD_ID(H5ESget_err_count(id, &count));
    BAD_ID(H5ESget_err_info(id, 2, err_info, &count));
    BAD(H5ESget_err_info(es_id, 0, err_info, &count));
    BAD(H5ESget_err_info(es_id, 2, NULL, &count));
    BAD(H5ESget_err_info(es_id, 2, err_info, NULL));
    BAD(H5ESfree_err_info(0, err_info));
    BAD(H5ESfree_err_info(2, NULL));
    BAD_ID(H5ESregister_insert_func(id, es_insert_cb, NULL));
    BAD(H5ESregister_insert_func(es_id, NULL, NULL));
    BAD_ID(H5ESregister_complete_func(id, es_complete_cb, NULL));
    BAD(H5ESregister_complete_func(es_id, NULL, NULL));
    BAD_ID(H5ESclose(id));

    /* Functions that do nothing for H5ES_NONE or for an event set without operations */
    if (H5ESget_count(H5ES_NONE, &count) < 0 || H5ESget_op_counter(H5ES_NONE, &counter) < 0 ||
        H5ESget_err_status(H5ES_NONE, &failed) < 0 || H5ESget_err_count(H5ES_NONE, &count) < 0 ||
        H5ESwait(H5ES_NONE, 0, &count, &failed) < 0 || H5EScancel(H5ES_NONE, &count, &failed) < 0 ||
        H5ESget_err_info(H5ES_NONE, 2, err_info, &count) < 0 ||
        H5ESregister_insert_func(H5ES_NONE, es_insert_cb, NULL) < 0 ||
        H5ESregister_complete_func(H5ES_NONE, es_complete_cb, NULL) < 0 || H5ESclose(H5ES_NONE) < 0 ||
        H5ESget_requests(es_id, H5_ITER_INC, connector_ids, requests, 2, &count) < 0 ||
        H5ESwait(es_id, 0, &count, &failed) < 0 || H5EScancel(es_id, &count, &failed) < 0 ||
        H5ESget_err_count(es_id, &count) < 0 || H5ESget_err_info(es_id, 2, err_info, &count) < 0 ||
        H5ESregister_insert_func(es_id, es_insert_cb, NULL) < 0 ||
        H5ESregister_complete_func(es_id, es_complete_cb, NULL) < 0) {
        H5_FAILED();
        printf("    a function failed for H5ES_NONE or for an empty event set\n");
        nerrors_g++;
    }

    H5ESclose(es_id);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_vol
 *
 * Purpose:     VOL connector functions
 *-------------------------------------------------------------------------
 */
static void
test_vol(void)
{
    int      cmp    = 0;
    int      op_val = 0;
    hbool_t  native = false;
    uint64_t flags  = 0;
    char     buf[32];

    START("VOL connector functions");

    wrong_g = space_g;

    BAD(H5VLregister_connector_by_name(NULL, H5P_DEFAULT));
    BAD(H5VLregister_connector_by_name("", H5P_DEFAULT));
    BAD(H5VLregister_connector_by_name("misc_args_no_such_connector", H5P_DEFAULT));
    BAD(H5VLregister_connector_by_name("native", fapl_g));
    BAD(H5VLregister_connector_by_value((H5VL_class_value_t)-2, H5P_DEFAULT));
    BAD(H5VLregister_connector_by_value((H5VL_class_value_t)12345, H5P_DEFAULT));
    BAD(H5VLregister_connector_by_value(H5VL_NATIVE_VALUE, fapl_g));
    BAD(H5VLis_connector_registered_by_name(NULL));
    BAD_ID(H5VLget_connector_id(id));
    BAD(H5VLget_connector_id_by_name(NULL));
    BAD(H5VLget_connector_id_by_name("misc_args_no_such_connector"));
    BAD(H5VLget_connector_id_by_value((H5VL_class_value_t)-2));
    BAD(H5VLget_connector_id_by_value((H5VL_class_value_t)12345));
    BAD_ID(H5VLget_connector_name(id, buf, sizeof(buf)));
    BAD_ID(H5VLclose(id));
    BAD_ID(H5VLunregister_connector(id));
    BAD(H5VLunregister_connector(H5VL_NATIVE));
    BAD_ID(H5VLcmp_connector_cls(&cmp, id, H5VL_NATIVE));
    BAD_ID(H5VLcmp_connector_cls(&cmp, H5VL_NATIVE, id));
    BAD(H5VLwrap_register(NULL, H5I_GROUP));
    BAD(H5VLwrap_register(&cmp, H5I_DATASPACE));
    BAD(H5VLwrap_register(&cmp, H5I_NTYPES));
    BAD_PTR(H5VLobject(H5I_INVALID_HID));
    BAD_ID(H5VLobject_is_native(id, &native));
    BAD(H5VLobject_is_native(space_g, NULL));
    BAD_ID(H5VLquery_optional(id, H5VL_SUBCLS_DATASET, 0, &flags));
    BAD(H5VLquery_optional(space_g, H5VL_SUBCLS_DATASET, 0, NULL));
    BAD(H5VLregister_opt_operation(H5VL_SUBCLS_DATASET, "name", NULL));
    BAD(H5VLregister_opt_operation(H5VL_SUBCLS_DATASET, NULL, &op_val));
    BAD(H5VLregister_opt_operation(H5VL_SUBCLS_DATASET, "", &op_val));
    BAD(H5VLregister_opt_operation(H5VL_SUBCLS_NONE, "name", &op_val));
    BAD(H5VLfind_opt_operation(H5VL_SUBCLS_DATASET, "name", NULL));
    BAD(H5VLfind_opt_operation(H5VL_SUBCLS_DATASET, NULL, &op_val));
    BAD(H5VLfind_opt_operation(H5VL_SUBCLS_DATASET, "", &op_val));
    BAD(H5VLfind_opt_operation(H5VL_SUBCLS_DATASET, "misc_args no such operation", &op_val));
    BAD(H5VLunregister_opt_operation(H5VL_SUBCLS_DATASET, NULL));
    BAD(H5VLunregister_opt_operation(H5VL_SUBCLS_DATASET, ""));
    BAD(H5VLunregister_opt_operation(H5VL_SUBCLS_DATASET, "misc_args no such operation"));

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_file_driver
 *
 * Purpose:     File driver functions
 *-------------------------------------------------------------------------
 */
static void
test_file_driver(void)
{
    H5FD_t       *file = NULL;
    H5FD_t        no_class;
    H5FD_class_t  driver_class;
    unsigned long flags  = 0;
    void         *handle = NULL;
    char          buf[16];
    H5FD_mem_t    types[1]      = {H5FD_MEM_DRAW};
    haddr_t       addrs[1]      = {0};
    size_t        sizes[1]      = {4};
    size_t        zero_sizes[1] = {0};
    void         *bufs[1];
    const void   *cbufs[1];
    H5FD_mem_t    no_types[1] = {H5FD_MEM_NOLIST};

    START("file driver functions");

    memset(&no_class, 0, sizeof(no_class));
    memset(&driver_class, 0, sizeof(driver_class));
    memset(buf, 0, sizeof(buf));
    bufs[0]  = buf;
    cbufs[0] = buf;

    /* A driver class without its required callbacks */
    BAD(H5FDregister(NULL));
    BAD(H5FDregister(&driver_class));
    driver_class.version = H5FD_CLASS_VERSION;
    BAD(H5FDregister(&driver_class));
    BAD(H5FDunregister(H5I_INVALID_HID));
    BAD(H5FDunregister(space_g));
    BAD(H5FDis_driver_registered_by_name(NULL));
    BAD(H5FDis_driver_registered_by_name("misc_args_no_such_driver") > 0 ? 0 : -1);
    BAD(H5FDis_driver_registered_by_value((H5FD_class_value_t)250) > 0 ? 0 : -1);
    if (H5FDis_driver_registered_by_name("sec2") <= 0 ||
        H5FDis_driver_registered_by_value(H5_VFD_SEC2) <= 0) {
        H5_FAILED();
        printf("    the sec2 driver is not registered\n");
        nerrors_g++;
    }
    BAD(H5FDdriver_query(H5FD_SEC2, NULL));
    BAD(H5FDdriver_query(space_g, &flags));
    BAD(H5FDdelete(NULL, fapl_g));
    BAD(H5FDdelete("", fapl_g));
    BAD(H5FDdelete(FILENAME, dcpl_g));

    BAD_PTR(H5FDopen(NULL, H5F_ACC_RDWR, fapl_g, HADDR_UNDEF));
    BAD_PTR(H5FDopen("", H5F_ACC_RDWR, fapl_g, HADDR_UNDEF));
    BAD_PTR(H5FDopen(FILENAME, H5F_ACC_RDWR, dcpl_g, HADDR_UNDEF));
    BAD_PTR(H5FDopen(FILENAME, H5F_ACC_RDWR, fapl_g, 0));
    BAD_PTR(H5FDopen("misc_args_no_such_file.h5", H5F_ACC_RDWR, fapl_g, HADDR_UNDEF));

    if (NULL ==
        (file = H5FDopen(FILENAME, H5F_ACC_RDWR | H5F_ACC_CREAT | H5F_ACC_TRUNC, fapl_g, HADDR_UNDEF))) {
        H5_FAILED();
        printf("    H5FDopen failed\n");
        nerrors_g++;
    }
    else {
        BAD(H5FDclose(NULL));
        BAD(H5FDclose(&no_class));
        BAD(H5FDcmp(NULL, NULL) == 0 ? -1 : 0);
        BAD(H5FDquery(NULL, &flags));
        BAD(H5FDquery(&no_class, &flags));
        BAD(H5FDquery(file, NULL));
        BAD(H5FDalloc(NULL, H5FD_MEM_DRAW, H5P_DEFAULT, 16) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDalloc(&no_class, H5FD_MEM_DRAW, H5P_DEFAULT, 16) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDalloc(file, H5FD_MEM_NTYPES, H5P_DEFAULT, 16) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDalloc(file, H5FD_MEM_DRAW, H5P_DEFAULT, 0) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDalloc(file, H5FD_MEM_DRAW, fapl_g, 16) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDfree(NULL, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 16));
        BAD(H5FDfree(&no_class, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 16));
        BAD(H5FDfree(file, H5FD_MEM_NTYPES, H5P_DEFAULT, 0, 16));
        BAD(H5FDfree(file, H5FD_MEM_DRAW, fapl_g, 0, 16));
        BAD(H5FDget_eoa(NULL, H5FD_MEM_DRAW) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDget_eoa(&no_class, H5FD_MEM_DRAW) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDget_eoa(file, H5FD_MEM_NTYPES) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDset_eoa(NULL, H5FD_MEM_DRAW, 64));
        BAD(H5FDset_eoa(&no_class, H5FD_MEM_DRAW, 64));
        BAD(H5FDset_eoa(file, H5FD_MEM_NTYPES, 64));
        BAD(H5FDset_eoa(file, H5FD_MEM_DRAW, HADDR_UNDEF));
        BAD(H5FDget_eof(NULL, H5FD_MEM_DRAW) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDget_eof(&no_class, H5FD_MEM_DRAW) == HADDR_UNDEF ? -1 : 0);
        BAD(H5FDget_vfd_handle(NULL, fapl_g, &handle));
        BAD(H5FDget_vfd_handle(&no_class, fapl_g, &handle));
        BAD(H5FDget_vfd_handle(file, dcpl_g, &handle));
        BAD(H5FDget_vfd_handle(file, fapl_g, NULL));
        BAD(H5FDread(NULL, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 4, buf));
        BAD(H5FDread(&no_class, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 4, buf));
        BAD(H5FDread(file, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 4, NULL));
        BAD(H5FDread(file, H5FD_MEM_DRAW, fapl_g, 0, 4, buf));
        BAD(H5FDwrite(NULL, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 4, buf));
        BAD(H5FDwrite(&no_class, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 4, buf));
        BAD(H5FDwrite(file, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 4, NULL));
        BAD(H5FDwrite(file, H5FD_MEM_DRAW, fapl_g, 0, 4, buf));
        BAD(H5FDwrite(file, H5FD_MEM_DRAW, H5P_DEFAULT, 0, 4, buf));
        BAD(H5FDread_vector(NULL, H5P_DEFAULT, 1, types, addrs, sizes, bufs));
        BAD(H5FDread_vector(&no_class, H5P_DEFAULT, 1, types, addrs, sizes, bufs));
        BAD(H5FDread_vector(file, H5P_DEFAULT, 1, NULL, addrs, sizes, bufs));
        BAD(H5FDread_vector(file, H5P_DEFAULT, 1, types, NULL, sizes, bufs));
        BAD(H5FDread_vector(file, H5P_DEFAULT, 1, types, addrs, NULL, bufs));
        BAD(H5FDread_vector(file, H5P_DEFAULT, 1, types, addrs, sizes, NULL));
        BAD(H5FDread_vector(file, H5P_DEFAULT, 1, types, addrs, zero_sizes, bufs));
        BAD(H5FDread_vector(file, H5P_DEFAULT, 1, no_types, addrs, sizes, bufs));
        BAD(H5FDread_vector(file, fapl_g, 1, types, addrs, sizes, bufs));
        BAD(H5FDwrite_vector(NULL, H5P_DEFAULT, 1, types, addrs, sizes, cbufs));
        BAD(H5FDwrite_vector(&no_class, H5P_DEFAULT, 1, types, addrs, sizes, cbufs));
        BAD(H5FDwrite_vector(file, H5P_DEFAULT, 1, NULL, addrs, sizes, cbufs));
        BAD(H5FDwrite_vector(file, H5P_DEFAULT, 1, types, NULL, sizes, cbufs));
        BAD(H5FDwrite_vector(file, H5P_DEFAULT, 1, types, addrs, NULL, cbufs));
        BAD(H5FDwrite_vector(file, H5P_DEFAULT, 1, types, addrs, sizes, NULL));
        BAD(H5FDwrite_vector(file, H5P_DEFAULT, 1, types, addrs, zero_sizes, cbufs));
        BAD(H5FDwrite_vector(file, H5P_DEFAULT, 1, no_types, addrs, sizes, cbufs));
        BAD(H5FDwrite_vector(file, fapl_g, 1, types, addrs, sizes, cbufs));
        BAD(H5FDflush(NULL, H5P_DEFAULT, false));
        BAD(H5FDflush(&no_class, H5P_DEFAULT, false));
        BAD(H5FDflush(file, fapl_g, false));
        BAD(H5FDtruncate(NULL, H5P_DEFAULT, false));
        BAD(H5FDtruncate(&no_class, H5P_DEFAULT, false));
        BAD(H5FDtruncate(file, fapl_g, false));
        BAD(H5FDlock(NULL, true));
        BAD(H5FDlock(&no_class, true));
        BAD(H5FDunlock(NULL));
        BAD(H5FDunlock(&no_class));
        BAD(H5FDctl(NULL, H5FD_CTL_TEST_OPCODE, 0, NULL, NULL));
        BAD(H5FDctl(&no_class, H5FD_CTL_TEST_OPCODE, 0, NULL, NULL));
        BAD(H5FDctl(file, H5FD_CTL_TEST_OPCODE, H5FD_CTL_FAIL_IF_UNKNOWN_FLAG, NULL, NULL));

        if (H5FDclose(file) < 0) {
            H5_FAILED();
            printf("    H5FDclose failed\n");
            nerrors_g++;
        }
    }
    HDremove(FILENAME);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    main
 *-------------------------------------------------------------------------
 */
int
main(void)
{
    h5_test_init();

    space_g = H5Screate(H5S_SCALAR);
    fapl_g  = H5Pcreate(H5P_FILE_ACCESS);
    dcpl_g  = H5Pcreate(H5P_DATASET_CREATE);

    test_error();
    test_identifier();
    test_filter_plugin();
    test_event_set();
    test_vol();
    test_file_driver();

    H5Pclose(dcpl_g);
    H5Pclose(fapl_g);
    H5Sclose(space_g);

    if (nerrors_g) {
        printf("***** %d ARGUMENT TEST%s FAILED! *****\n", nerrors_g, nerrors_g > 1 ? "S" : "");
        exit(EXIT_FAILURE);
    }

    printf("All error, identifier, filter, plugin, event set, VOL and file driver argument tests passed.\n");

    exit(EXIT_SUCCESS);
}
