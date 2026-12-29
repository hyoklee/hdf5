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
 * Purpose:     Tests the functions that a VOL connector calls to reach the
 *              callbacks of the connector under it (H5VLconnector_passthru.h).
 *              The test registers a connector whose callbacks record that
 *              they were called, and calls each function with it.
 */

#include "h5test.h"

#include "H5VLconnector.h"
#include "H5VLconnector_passthru.h"

#define FILENAME "vol_callbacks.h5"

#define CB_VOL_NAME      "callback_test"
#define CB_VOL_VALUE     ((H5VL_class_value_t)503)
#define CB_VOL_CAP_FLAGS (H5VL_CAP_FLAG_FILE_BASIC | H5VL_CAP_FLAG_ASYNC)

#define EMPTY_VOL_NAME  "callback_test_empty"
#define EMPTY_VOL_VALUE ((H5VL_class_value_t)504)

/* The connector's info */
typedef struct cb_info_t {
    int value;
} cb_info_t;

/* What the callbacks record */
static const char *called_g     = NULL;  /* Name of the last callback called */
static void       *obj_g        = NULL;  /* Object or request it was given */
static void       *args_g       = NULL;  /* Arguments it was given */
static bool        fail_g       = false; /* Whether the callbacks fail */
static bool        lib_state_g  = false; /* Whether the request optional callback saves the library state */
static int         nlib_state_g = 0;     /* Number of library state functions that succeeded */

/* Records a call and returns what the callbacks return */
static herr_t
record(const char *name, void *obj, void *args)
{
    called_g = name;
    obj_g    = obj;
    args_g   = args;

    return fail_g ? FAIL : SUCCEED;
}

static herr_t
cb_initialize(hid_t H5_ATTR_UNUSED vipl_id)
{
    return record("initialize", NULL, NULL);
}

static herr_t
cb_terminate(void)
{
    return record("terminate", NULL, NULL);
}

static void *
cb_info_copy(const void *info)
{
    cb_info_t *copy = NULL;

    if (record("info copy", NULL, NULL) < 0)
        return NULL;
    if (NULL == (copy = malloc(sizeof(cb_info_t))))
        return NULL;
    *copy = *(const cb_info_t *)info;

    return copy;
}

static herr_t
cb_info_cmp(int *cmp_value, const void *info1, const void *info2)
{
    int value1 = ((const cb_info_t *)info1)->value;
    int value2 = ((const cb_info_t *)info2)->value;

    *cmp_value = (value1 > value2) - (value1 < value2);

    return SUCCEED;
}

static herr_t
cb_info_free(void *info)
{
    free(info);

    return SUCCEED;
}

static herr_t
cb_get_wrap_ctx(const void *obj, void **wrap_ctx)
{
    void *obj_copy;

    /* The context is the object */
    memcpy(&obj_copy, &obj, sizeof(void *));
    *wrap_ctx = obj_copy;

    return record("get_wrap_ctx", obj_copy, NULL);
}

static herr_t
cb_free_wrap_ctx(void *wrap_ctx)
{
    return record("free_wrap_ctx", wrap_ctx, NULL);
}

static herr_t
cb_datatype_specific(void *obj, H5VL_datatype_specific_args_t *args, hid_t H5_ATTR_UNUSED dxpl_id,
                     void H5_ATTR_UNUSED **req)
{
    return record("datatype specific", obj, args);
}

static herr_t
cb_datatype_optional(void *obj, H5VL_optional_args_t *args, hid_t H5_ATTR_UNUSED dxpl_id,
                     void H5_ATTR_UNUSED **req)
{
    return record("datatype optional", obj, args);
}

static herr_t
cb_link_optional(void *obj, const H5VL_loc_params_t H5_ATTR_UNUSED *loc_params, H5VL_optional_args_t *args,
                 hid_t H5_ATTR_UNUSED dxpl_id, void H5_ATTR_UNUSED **req)
{
    return record("link optional", obj, args);
}

static herr_t
cb_request_wait(void *req, uint64_t H5_ATTR_UNUSED timeout, H5VL_request_status_t *status)
{
    *status = H5VL_REQUEST_STATUS_SUCCEED;

    return record("request wait", req, NULL);
}

static herr_t
cb_request_notify(void *req, H5VL_request_notify_t cb, void *ctx)
{
    /* The request is complete: tell the caller */
    if (cb(ctx, H5VL_REQUEST_STATUS_SUCCEED) < 0)
        return FAIL;

    return record("request notify", req, ctx);
}

static herr_t
cb_request_cancel(void *req, H5VL_request_status_t *status)
{
    *status = H5VL_REQUEST_STATUS_CANCELED;

    return record("request cancel", req, NULL);
}

static herr_t
cb_request_specific(void *req, H5VL_request_specific_args_t *args)
{
    return record("request specific", req, args);
}

static herr_t
cb_request_optional(void *req, H5VL_optional_args_t *args)
{
    /* Save the state of the library, and use it in a new context, as a
     * connector does to run an operation later */
    if (lib_state_g) {
        void *state   = NULL;
        void *context = NULL;

        nlib_state_g = 0;
        if (H5VLretrieve_lib_state(&state) < 0)
            return FAIL;
        nlib_state_g++;
        if (H5VLopen_lib_context(&context) < 0)
            return FAIL;
        nlib_state_g++;
        if (H5VLrestore_lib_state(state) < 0)
            return FAIL;
        nlib_state_g++;
        if (H5VLclose_lib_context(context) < 0)
            return FAIL;
        nlib_state_g++;
        if (H5VLfree_lib_state(state) < 0)
            return FAIL;
        nlib_state_g++;
    }

    return record("request optional", req, args);
}

static herr_t
cb_request_free(void *req)
{
    return record("request free", req, NULL);
}

static herr_t
cb_blob_optional(void *obj, void H5_ATTR_UNUSED *blob_id, H5VL_optional_args_t *args)
{
    return record("blob optional", obj, args);
}

static herr_t
cb_optional(void *obj, H5VL_optional_args_t *args, hid_t H5_ATTR_UNUSED dxpl_id, void H5_ATTR_UNUSED **req)
{
    return record("optional", obj, args);
}

/* A connector with the callbacks above */
static const H5VL_class_t cb_vol_g = {
    .version      = H5VL_VERSION,
    .value        = CB_VOL_VALUE,
    .name         = CB_VOL_NAME,
    .conn_version = 0,
    .cap_flags    = CB_VOL_CAP_FLAGS,
    .initialize   = cb_initialize,
    .terminate    = cb_terminate,
    .info_cls     = {.size = sizeof(cb_info_t), .copy = cb_info_copy, .cmp = cb_info_cmp, .free = cb_info_free},
    .wrap_cls     = {.get_wrap_ctx = cb_get_wrap_ctx, .free_wrap_ctx = cb_free_wrap_ctx},
    .datatype_cls = {.specific = cb_datatype_specific, .optional = cb_datatype_optional},
    .link_cls     = {.optional = cb_link_optional},
    .request_cls  = {.wait     = cb_request_wait,
                     .notify   = cb_request_notify,
                     .cancel   = cb_request_cancel,
                     .specific = cb_request_specific,
                     .optional = cb_request_optional,
                     .free     = cb_request_free},
    .blob_cls     = {.optional = cb_blob_optional},
    .optional     = cb_optional,
};

/* A connector without callbacks */
static const H5VL_class_t empty_vol_g = {
    .version      = H5VL_VERSION,
    .value        = EMPTY_VOL_VALUE,
    .name         = EMPTY_VOL_NAME,
    .conn_version = 0,
    .cap_flags    = H5VL_CAP_FLAG_NONE,
};

/* The callback for H5VLrequest_notify */
static herr_t
notify_cb(void *ctx, H5VL_request_status_t status)
{
    *(H5VL_request_status_t *)ctx = status;

    return SUCCEED;
}

/* Calls a function that must succeed and call the named callback with the
 * object and the arguments, then calls it again with callbacks that fail.
 */
#define CHECK_CALLBACK(call, name, obj, args)                                                                \
    do {                                                                                                     \
        herr_t check_ret;                                                                                    \
                                                                                                             \
        called_g = NULL;                                                                                     \
        obj_g    = NULL;                                                                                     \
        args_g   = NULL;                                                                                     \
        if ((call) < 0)                                                                                      \
            FAIL_PUTS_ERROR(name " failed");                                                                 \
        if (NULL == called_g || strcmp(called_g, name) != 0)                                                 \
            FAIL_PUTS_ERROR("the " name " callback was not called");                                         \
        if (obj_g != (void *)(obj) || args_g != (void *)(args))                                              \
            FAIL_PUTS_ERROR("the " name " callback did not get the object and the arguments");               \
                                                                                                             \
        fail_g = true;                                                                                       \
        H5E_BEGIN_TRY                                                                                        \
        {                                                                                                    \
            check_ret = (call);                                                                              \
        }                                                                                                    \
        H5E_END_TRY                                                                                          \
        fail_g = false;                                                                                      \
        if (check_ret >= 0)                                                                                  \
            FAIL_PUTS_ERROR(name " succeeded with a callback that fails");                                   \
    } while (0)

/* Calls a function that must fail */
#define CHECK_FAILS(call, what)                                                                              \
    do {                                                                                                     \
        herr_t check_ret;                                                                                    \
                                                                                                             \
        H5E_BEGIN_TRY                                                                                        \
        {                                                                                                    \
            check_ret = (call);                                                                              \
        }                                                                                                    \
        H5E_END_TRY                                                                                          \
        if (check_ret >= 0)                                                                                  \
            FAIL_PUTS_ERROR(what " succeeded");                                                              \
    } while (0)

/*-------------------------------------------------------------------------
 * Function:    test_connector
 *
 * Purpose:     Tests the functions for the connector itself: its
 *              initialization, capability flags, value and info.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
test_connector(hid_t vol_id, hid_t empty_vol_id)
{
    uint64_t           cap_flags = 0;
    H5VL_class_value_t value     = -1;
    cb_info_t          info      = {42};
    cb_info_t          info2     = {43};
    cb_info_t         *info_copy = NULL;
    void              *no_info   = &info;
    void              *wrap_ctx  = NULL;
    int                object    = 0;
    int                cmp_value = 0;

    TESTING("functions for a connector");

    CHECK_CALLBACK(H5VLinitialize(vol_id, H5P_DEFAULT), "initialize", NULL, NULL);
    CHECK_CALLBACK(H5VLterminate(vol_id), "terminate", NULL, NULL);

    /* A connector may have no callbacks to initialize and to terminate */
    if (H5VLinitialize(empty_vol_id, H5P_DEFAULT) < 0)
        TEST_ERROR;
    if (H5VLterminate(empty_vol_id) < 0)
        TEST_ERROR;

    if (H5VLget_cap_flags(vol_id, &cap_flags) < 0)
        TEST_ERROR;
    if (cap_flags != CB_VOL_CAP_FLAGS)
        TEST_ERROR;
    if (H5VLget_cap_flags(empty_vol_id, &cap_flags) < 0)
        TEST_ERROR;
    if (cap_flags != H5VL_CAP_FLAG_NONE)
        TEST_ERROR;
    if (H5VLget_cap_flags(vol_id, NULL) < 0)
        TEST_ERROR;

    if (H5VLget_value(vol_id, &value) < 0)
        TEST_ERROR;
    if (value != CB_VOL_VALUE)
        TEST_ERROR;
    if (H5VLget_value(empty_vol_id, &value) < 0)
        TEST_ERROR;
    if (value != EMPTY_VOL_VALUE)
        TEST_ERROR;
    if (H5VLget_value(vol_id, NULL) < 0)
        TEST_ERROR;

    /* Copy the connector's info */
    called_g = NULL;
    if (H5VLcopy_connector_info(vol_id, (void **)&info_copy, &info) < 0)
        TEST_ERROR;
    if (NULL == called_g || strcmp(called_g, "info copy") != 0)
        TEST_ERROR;
    if (NULL == info_copy || info_copy == &info || info_copy->value != info.value)
        TEST_ERROR;
    if (H5VLcmp_connector_info(&cmp_value, vol_id, &info, info_copy) < 0)
        TEST_ERROR;
    if (cmp_value != 0)
        TEST_ERROR;
    if (H5VLcmp_connector_info(&cmp_value, vol_id, &info2, info_copy) < 0)
        TEST_ERROR;
    if (cmp_value <= 0)
        TEST_ERROR;
    if (H5VLfree_connector_info(vol_id, info_copy) < 0)
        TEST_ERROR;
    info_copy = NULL;

    /* No info gives no info */
    info_copy = &info;
    if (H5VLcopy_connector_info(vol_id, (void **)&info_copy, NULL) < 0)
        TEST_ERROR;
    if (info_copy != NULL)
        TEST_ERROR;

    /* A copy callback that fails, and a connector that has no info */
    fail_g = true;
    CHECK_FAILS(H5VLcopy_connector_info(vol_id, (void **)&info_copy, &info), "copying info");
    fail_g = false;
    CHECK_FAILS(H5VLcopy_connector_info(empty_vol_id, &no_info, &info), "copying info that has no size");

    /* The context to wrap objects */
    CHECK_CALLBACK(H5VLget_wrap_ctx(&object, vol_id, &wrap_ctx), "get_wrap_ctx", &object, NULL);
    if (wrap_ctx != &object)
        TEST_ERROR;
    CHECK_CALLBACK(H5VLfree_wrap_ctx(wrap_ctx, vol_id), "free_wrap_ctx", &object, NULL);
    called_g = NULL;
    if (H5VLfree_wrap_ctx(NULL, vol_id) < 0)
        TEST_ERROR;
    if (called_g != NULL)
        TEST_ERROR;

    /* A connector that does not wrap objects has no context */
    wrap_ctx = &object;
    if (H5VLget_wrap_ctx(&object, empty_vol_id, &wrap_ctx) < 0)
        TEST_ERROR;
    if (wrap_ctx != NULL)
        TEST_ERROR;

    /* IDs that are not connectors */
    CHECK_FAILS(H5VLinitialize(H5T_NATIVE_INT, H5P_DEFAULT), "H5VLinitialize without a connector");
    CHECK_FAILS(H5VLterminate(H5T_NATIVE_INT), "H5VLterminate without a connector");
    CHECK_FAILS(H5VLget_cap_flags(H5T_NATIVE_INT, &cap_flags), "H5VLget_cap_flags without a connector");
    CHECK_FAILS(H5VLget_value(H5T_NATIVE_INT, &value), "H5VLget_value without a connector");
    CHECK_FAILS(H5VLcopy_connector_info(H5T_NATIVE_INT, (void **)&info_copy, &info),
                "H5VLcopy_connector_info without a connector");
    CHECK_FAILS(H5VLfree_wrap_ctx(&object, H5T_NATIVE_INT), "H5VLfree_wrap_ctx without a connector");

    PASSED();
    return SUCCEED;

error:
    fail_g = false;
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    test_object_callbacks
 *
 * Purpose:     Tests the functions that call the datatype, link, blob
 *              and connector optional callbacks.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
test_object_callbacks(hid_t vol_id, hid_t empty_vol_id)
{
    H5VL_datatype_specific_args_t specific_args;
    H5VL_optional_args_t          optional_args;
    H5VL_loc_params_t             loc_params;
    int                           object  = 0;
    int                           blob_id = 0;

    TESTING("functions for datatype, link, blob and connector operations");

    memset(&specific_args, 0, sizeof(specific_args));
    specific_args.op_type            = H5VL_DATATYPE_FLUSH;
    specific_args.args.flush.type_id = H5I_INVALID_HID;
    memset(&optional_args, 0, sizeof(optional_args));
    optional_args.op_type = 1;
    memset(&loc_params, 0, sizeof(loc_params));
    loc_params.type     = H5VL_OBJECT_BY_SELF;
    loc_params.obj_type = H5I_GROUP;

    CHECK_CALLBACK(H5VLdatatype_specific(&object, vol_id, &specific_args, H5P_DATASET_XFER_DEFAULT, NULL),
                   "datatype specific", &object, &specific_args);
    CHECK_CALLBACK(H5VLdatatype_optional(&object, vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
                   "datatype optional", &object, &optional_args);
    CHECK_CALLBACK(
        H5VLlink_optional(&object, &loc_params, vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
        "link optional", &object, &optional_args);
    CHECK_CALLBACK(H5VLblob_optional(&object, vol_id, &blob_id, &optional_args), "blob optional", &object,
                   &optional_args);
    CHECK_CALLBACK(H5VLoptional(&object, vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL), "optional",
                   &object, &optional_args);

    /* A connector without the callbacks */
    CHECK_FAILS(
        H5VLdatatype_specific(&object, empty_vol_id, &specific_args, H5P_DATASET_XFER_DEFAULT, NULL),
        "datatype specific without a callback");
    CHECK_FAILS(
        H5VLdatatype_optional(&object, empty_vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
        "datatype optional without a callback");
    CHECK_FAILS(H5VLlink_optional(&object, &loc_params, empty_vol_id, &optional_args,
                                  H5P_DATASET_XFER_DEFAULT, NULL),
                "link optional without a callback");
    CHECK_FAILS(H5VLblob_optional(&object, empty_vol_id, &blob_id, &optional_args),
                "blob optional without a callback");
    CHECK_FAILS(H5VLoptional(&object, empty_vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
                "optional without a callback");

    /* No object */
    CHECK_FAILS(H5VLdatatype_specific(NULL, vol_id, &specific_args, H5P_DATASET_XFER_DEFAULT, NULL),
                "datatype specific without an object");
    CHECK_FAILS(H5VLdatatype_optional(NULL, vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
                "datatype optional without an object");
    CHECK_FAILS(H5VLlink_optional(NULL, &loc_params, vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
                "link optional without an object");
    CHECK_FAILS(H5VLblob_optional(NULL, vol_id, &blob_id, &optional_args), "blob optional without an object");
    CHECK_FAILS(H5VLoptional(NULL, vol_id, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
                "optional without an object");

    /* An ID that is not a connector */
    CHECK_FAILS(
        H5VLdatatype_specific(&object, H5T_NATIVE_INT, &specific_args, H5P_DATASET_XFER_DEFAULT, NULL),
        "datatype specific without a connector");
    CHECK_FAILS(
        H5VLdatatype_optional(&object, H5T_NATIVE_INT, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
        "datatype optional without a connector");
    CHECK_FAILS(H5VLlink_optional(&object, &loc_params, H5T_NATIVE_INT, &optional_args,
                                  H5P_DATASET_XFER_DEFAULT, NULL),
                "link optional without a connector");
    CHECK_FAILS(H5VLblob_optional(&object, H5T_NATIVE_INT, &blob_id, &optional_args),
                "blob optional without a connector");
    CHECK_FAILS(H5VLoptional(&object, H5T_NATIVE_INT, &optional_args, H5P_DATASET_XFER_DEFAULT, NULL),
                "optional without a connector");

    PASSED();
    return SUCCEED;

error:
    fail_g = false;
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    test_request_callbacks
 *
 * Purpose:     Tests the functions that call the callbacks for
 *              asynchronous requests, and the functions that save and
 *              restore the state of the library, which a connector calls
 *              from a callback.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
test_request_callbacks(hid_t vol_id, hid_t empty_vol_id)
{
    H5VL_request_specific_args_t specific_args;
    H5VL_optional_args_t         optional_args;
    H5VL_request_status_t        status   = H5VL_REQUEST_STATUS_IN_PROGRESS;
    H5VL_request_status_t        notified = H5VL_REQUEST_STATUS_IN_PROGRESS;
    int                          request  = 0;

    TESTING("functions for requests and for the state of the library");

    memset(&specific_args, 0, sizeof(specific_args));
    specific_args.op_type = H5VL_REQUEST_GET_ERR_STACK;
    memset(&optional_args, 0, sizeof(optional_args));
    optional_args.op_type = 1;

    CHECK_CALLBACK(H5VLrequest_wait(&request, vol_id, (uint64_t)0, &status), "request wait", &request, NULL);
    if (status != H5VL_REQUEST_STATUS_SUCCEED)
        TEST_ERROR;
    CHECK_CALLBACK(H5VLrequest_notify(&request, vol_id, notify_cb, &notified), "request notify", &request,
                   &notified);
    if (notified != H5VL_REQUEST_STATUS_SUCCEED)
        TEST_ERROR;
    CHECK_CALLBACK(H5VLrequest_cancel(&request, vol_id, &status), "request cancel", &request, NULL);
    if (status != H5VL_REQUEST_STATUS_CANCELED)
        TEST_ERROR;
    CHECK_CALLBACK(H5VLrequest_specific(&request, vol_id, &specific_args), "request specific", &request,
                   &specific_args);
    CHECK_CALLBACK(H5VLrequest_optional(&request, vol_id, &optional_args), "request optional", &request,
                   &optional_args);
    CHECK_CALLBACK(H5VLrequest_optional_op(&request, vol_id, &optional_args), "request optional", &request,
                   &optional_args);
    CHECK_CALLBACK(H5VLrequest_free(&request, vol_id), "request free", &request, NULL);

    /* The state of the library, in the callback of an API function */
    lib_state_g  = true;
    nlib_state_g = 0;
    if (H5VLrequest_optional_op(&request, vol_id, &optional_args) < 0) {
        lib_state_g = false;
        FAIL_PUTS_ERROR("the callback could not save and restore the state of the library");
    }
    lib_state_g = false;
    if (nlib_state_g != 5)
        TEST_ERROR;

    /* A connector without the callbacks */
    CHECK_FAILS(H5VLrequest_wait(&request, empty_vol_id, (uint64_t)0, &status),
                "request wait without a callback");
    CHECK_FAILS(H5VLrequest_notify(&request, empty_vol_id, notify_cb, &notified),
                "request notify without a callback");
    CHECK_FAILS(H5VLrequest_cancel(&request, empty_vol_id, &status), "request cancel without a callback");
    CHECK_FAILS(H5VLrequest_specific(&request, empty_vol_id, &specific_args),
                "request specific without a callback");
    CHECK_FAILS(H5VLrequest_optional(&request, empty_vol_id, &optional_args),
                "request optional without a callback");
    CHECK_FAILS(H5VLrequest_optional_op(&request, empty_vol_id, &optional_args),
                "request optional operation without a callback");
    CHECK_FAILS(H5VLrequest_free(&request, empty_vol_id), "request free without a callback");

    /* An ID that is not a connector */
    CHECK_FAILS(H5VLrequest_wait(&request, H5T_NATIVE_INT, (uint64_t)0, &status),
                "request wait without a connector");
    CHECK_FAILS(H5VLrequest_notify(&request, H5T_NATIVE_INT, notify_cb, &notified),
                "request notify without a connector");
    CHECK_FAILS(H5VLrequest_cancel(&request, H5T_NATIVE_INT, &status), "request cancel without a connector");
    CHECK_FAILS(H5VLrequest_specific(&request, H5T_NATIVE_INT, &specific_args),
                "request specific without a connector");
    CHECK_FAILS(H5VLrequest_optional(&request, H5T_NATIVE_INT, &optional_args),
                "request optional without a connector");
    CHECK_FAILS(H5VLrequest_optional_op(&request, H5T_NATIVE_INT, &optional_args),
                "request optional operation without a connector");
    CHECK_FAILS(H5VLrequest_free(&request, H5T_NATIVE_INT), "request free without a connector");

    /* No request and no arguments */
    CHECK_FAILS(H5VLrequest_optional_op(NULL, vol_id, &optional_args),
                "request optional operation without a request");
    CHECK_FAILS(H5VLrequest_optional_op(&request, vol_id, NULL),
                "request optional operation without arguments");

    /* The functions for the state of the library check their arguments */
    CHECK_FAILS(H5VLretrieve_lib_state(NULL), "H5VLretrieve_lib_state without a pointer");
    CHECK_FAILS(H5VLopen_lib_context(NULL), "H5VLopen_lib_context without a pointer");
    CHECK_FAILS(H5VLrestore_lib_state(NULL), "H5VLrestore_lib_state without a state");
    CHECK_FAILS(H5VLclose_lib_context(NULL), "H5VLclose_lib_context without a context");
    CHECK_FAILS(H5VLfree_lib_state(NULL), "H5VLfree_lib_state without a state");

    PASSED();
    return SUCCEED;

error:
    fail_g = false;
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    test_file_type
 *
 * Purpose:     Tests H5VLget_file_type, which gives the datatype that a
 *              file stores for a datatype in memory.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
test_file_type(void)
{
    hid_t fapl_id      = H5I_INVALID_HID;
    hid_t file_id      = H5I_INVALID_HID;
    hid_t vol_id       = H5I_INVALID_HID;
    hid_t vlen_id      = H5I_INVALID_HID;
    hid_t file_type_id = H5I_INVALID_HID;
    void *file_obj     = NULL;

    TESTING("H5VLget_file_type");

    /* A file of the native connector, whatever the default connector is */
    if ((fapl_id = H5Pcreate(H5P_FILE_ACCESS)) < 0)
        TEST_ERROR;
    if (H5Pset_vol(fapl_id, H5VL_NATIVE, NULL) < 0)
        TEST_ERROR;
    if ((file_id = H5Fcreate(FILENAME, H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) < 0)
        TEST_ERROR;
    if ((vol_id = H5VLget_connector_id(file_id)) < 0)
        TEST_ERROR;
    if (NULL == (file_obj = H5VLobject(file_id)))
        TEST_ERROR;

    /* A type that is the same in the file */
    if ((file_type_id = H5VLget_file_type(file_obj, vol_id, H5T_NATIVE_INT)) < 0)
        TEST_ERROR;
    if (H5Tequal(file_type_id, H5T_NATIVE_INT) <= 0)
        TEST_ERROR;
    if (H5Tclose(file_type_id) < 0)
        TEST_ERROR;
    file_type_id = H5I_INVALID_HID;

    /* A variable-length type, which the file stores in another form */
    if ((vlen_id = H5Tvlen_create(H5T_NATIVE_INT)) < 0)
        TEST_ERROR;
    if ((file_type_id = H5VLget_file_type(file_obj, vol_id, vlen_id)) < 0)
        TEST_ERROR;
    if (H5Tget_class(file_type_id) != H5T_VLEN)
        TEST_ERROR;
    if (H5Tequal(file_type_id, vlen_id) != 0)
        FAIL_PUTS_ERROR("the type for the file is the type for memory");
    if (H5Tclose(file_type_id) < 0)
        TEST_ERROR;
    file_type_id = H5I_INVALID_HID;

    /* Arguments that are not valid */
    H5E_BEGIN_TRY
    {
        file_type_id = H5VLget_file_type(NULL, vol_id, H5T_NATIVE_INT);
    }
    H5E_END_TRY
    if (file_type_id >= 0)
        FAIL_PUTS_ERROR("H5VLget_file_type succeeded without a file");
    H5E_BEGIN_TRY
    {
        file_type_id = H5VLget_file_type(file_obj, vol_id, fapl_id);
    }
    H5E_END_TRY
    if (file_type_id >= 0)
        FAIL_PUTS_ERROR("H5VLget_file_type succeeded without a datatype");
    H5E_BEGIN_TRY
    {
        file_type_id = H5VLget_file_type(file_obj, H5T_NATIVE_INT, H5T_NATIVE_INT);
    }
    H5E_END_TRY
    if (file_type_id >= 0)
        FAIL_PUTS_ERROR("H5VLget_file_type succeeded without a connector");

    if (H5Tclose(vlen_id) < 0)
        TEST_ERROR;
    if (H5VLclose(vol_id) < 0)
        TEST_ERROR;
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Fdelete(FILENAME, fapl_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fapl_id) < 0)
        TEST_ERROR;

    PASSED();
    return SUCCEED;

error:
    H5E_BEGIN_TRY
    {
        H5Tclose(file_type_id);
        H5Tclose(vlen_id);
        H5VLclose(vol_id);
        H5Fclose(file_id);
        H5Pclose(fapl_id);
    }
    H5E_END_TRY
    return FAIL;
}

int
main(void)
{
    hid_t vol_id       = H5I_INVALID_HID;
    hid_t empty_vol_id = H5I_INVALID_HID;
    int   nerrors      = 0;

    h5_test_init();

    puts("Testing the functions for VOL connectors");

    if ((vol_id = H5VLregister_connector(&cb_vol_g, H5P_DEFAULT)) < 0 ||
        (empty_vol_id = H5VLregister_connector(&empty_vol_g, H5P_DEFAULT)) < 0) {
        puts("Could not register the test connectors");
        exit(EXIT_FAILURE);
    }

    nerrors += test_connector(vol_id, empty_vol_id) < 0 ? 1 : 0;
    nerrors += test_object_callbacks(vol_id, empty_vol_id) < 0 ? 1 : 0;
    nerrors += test_request_callbacks(vol_id, empty_vol_id) < 0 ? 1 : 0;
    nerrors += test_file_type() < 0 ? 1 : 0;

    if (H5VLunregister_connector(vol_id) < 0 || H5VLunregister_connector(empty_vol_id) < 0) {
        puts("Could not unregister the test connectors");
        nerrors++;
    }

    if (nerrors) {
        printf("***** %d VOL connector function TEST%s FAILED! *****\n", nerrors, nerrors > 1 ? "S" : "");
        exit(EXIT_FAILURE);
    }

    puts("All VOL connector function tests passed.");

    exit(EXIT_SUCCESS);
}
