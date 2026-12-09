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
 * Purpose:    Tests event sets.
 */
#include "h5test.h"
#include "H5srcdir.h"

#define EVENT_SET_NUM_CONNECTOR_IDS 2

static const char *FILENAME[] = {"event_set_1", NULL};

static hid_t connector_ids_g[EVENT_SET_NUM_CONNECTOR_IDS];

herr_t               fake_wait_request_wait(void *req, uint64_t timeout, H5VL_request_status_t *status);
H5_ATTR_CONST herr_t fake_wait_request_free(void *req);

/* A VOL class struct that describes a VOL class with no
 * functionality, other than a wait that returns success.
 */
static const H5VL_class_t fake_wait_vol_g = {
    H5VL_VERSION,              /* VOL class struct version */
    ((H5VL_class_value_t)501), /* value        */
    "fake_wait",               /* name         */
    0,                         /* connector version */
    0,                         /* capability flags */
    NULL,                      /* initialize   */
    NULL,                      /* terminate    */
    {
        /* info_cls */
        (size_t)0, /* size    */
        NULL,      /* copy    */
        NULL,      /* compare */
        NULL,      /* free    */
        NULL,      /* to_str  */
        NULL,      /* from_str */
    },
    {
        /* wrap_cls */
        NULL, /* get_object   */
        NULL, /* get_wrap_ctx */
        NULL, /* wrap_object  */
        NULL, /* unwrap_object */
        NULL, /* free_wrap_ctx */
    },
    {
        /* attribute_cls */
        NULL, /* create       */
        NULL, /* open         */
        NULL, /* read         */
        NULL, /* write        */
        NULL, /* get          */
        NULL, /* specific     */
        NULL, /* optional     */
        NULL  /* close        */
    },
    {
        /* dataset_cls */
        NULL, /* create       */
        NULL, /* open         */
        NULL, /* read         */
        NULL, /* write        */
        NULL, /* get          */
        NULL, /* specific     */
        NULL, /* optional     */
        NULL  /* close        */
    },
    {
        /* datatype_cls */
        NULL, /* commit       */
        NULL, /* open         */
        NULL, /* get          */
        NULL, /* specific     */
        NULL, /* optional     */
        NULL  /* close        */
    },
    {
        /* file_cls */
        NULL, /* create       */
        NULL, /* open         */
        NULL, /* get          */
        NULL, /* specific     */
        NULL, /* optional     */
        NULL  /* close        */
    },
    {
        /* group_cls */
        NULL, /* create       */
        NULL, /* open         */
        NULL, /* get          */
        NULL, /* specific     */
        NULL, /* optional     */
        NULL  /* close        */
    },
    {
        /* link_cls */
        NULL, /* create       */
        NULL, /* copy         */
        NULL, /* move         */
        NULL, /* get          */
        NULL, /* specific     */
        NULL  /* optional     */
    },
    {
        /* object_cls */
        NULL, /* open         */
        NULL, /* copy         */
        NULL, /* get          */
        NULL, /* specific     */
        NULL  /* optional     */
    },
    {
        /* introspect_cls */
        NULL, /* get_conn_cls */
        NULL, /* get_cap_flags */
        NULL, /* opt_query    */
    },
    {
        /* request_cls */
        fake_wait_request_wait, /* wait         */
        NULL,                   /* notify       */
        NULL,                   /* cancel       */
        NULL,                   /* specific     */
        NULL,                   /* optional     */
        fake_wait_request_free  /* free         */
    },
    {
        /* blob_cls */
        NULL, /* put          */
        NULL, /* get          */
        NULL, /* specific     */
        NULL  /* optional     */
    },
    {
        /* token_cls */
        NULL, /* cmp              */
        NULL, /* to_str           */
        NULL  /* from_str         */
    },
    NULL /* optional     */
};

herr_t
fake_wait_request_wait(void H5_ATTR_UNUSED *req, uint64_t H5_ATTR_UNUSED timeout,
                       H5VL_request_status_t *status)
{
    /* Set status if requested */
    if (status)
        *status = H5VL_REQUEST_STATUS_SUCCEED;

    return 0;
} /* end fake_wait_request_wait() */

herr_t
fake_wait_request_free(void H5_ATTR_UNUSED *req)
{
    return 0;
} /* end fake_wait_request_free() */

/*-------------------------------------------------------------------------
 * Function:    test_es_create
 *
 * Purpose:     Tests creating event sets.
 *
 * Return:      Success:    0
 *              Failure:    number of errors
 *
 *-------------------------------------------------------------------------
 */
static int
test_es_create(void)
{
    hid_t    es_id;        /* Event set ID */
    size_t   count;        /* # of events in set */
    size_t   num_errs;     /* # of failed events in set */
    uint64_t num_ops;      /* # of events inserted into set */
    bool     err_occurred; /* Whether an error has occurred */

    TESTING("event set creation");

    /* Create an event set */
    if ((es_id = H5EScreate()) < 0)
        TEST_ERROR;

    /* Query the # of events in empty event set */
    count = 0;
    if (H5ESget_count(es_id, &count) < 0)
        TEST_ERROR;
    if (count > 0)
        FAIL_PUTS_ERROR("should be empty event set");

    /* Check for errors */
    err_occurred = false;
    if (H5ESget_err_status(es_id, &err_occurred) < 0)
        TEST_ERROR;
    if (err_occurred)
        FAIL_PUTS_ERROR("should not be an error for the event set");

    /* Check errors count */
    num_errs = 0;
    if (H5ESget_err_count(es_id, &num_errs) < 0)
        TEST_ERROR;
    if (num_errs)
        FAIL_PUTS_ERROR("should not be any errors for the event set");

    /* Check errors count */
    num_ops = 0;
    if (H5ESget_op_counter(es_id, &num_ops) < 0)
        TEST_ERROR;
    if (num_ops)
        FAIL_PUTS_ERROR("should not be any operations for the event set yet");

    /* Close the event set */
    if (H5ESclose(es_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5ESclose(es_id);
    }
    H5E_END_TRY
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_es_none
 *
 * Purpose:     Tests for passing H5ES_NONE to H5ES routines
 *
 * Return:      Success:    0
 *              Failure:    number of errors
 *
 *-------------------------------------------------------------------------
 */
static int
test_es_none(void)
{
    TESTING("event set H5ES_NONE");

    /* Wait */
    if (H5ESwait(H5ES_NONE, 0, NULL, NULL) < 0)
        TEST_ERROR;

    /* Cancel */
    if (H5EScancel(H5ES_NONE, NULL, NULL) < 0)
        TEST_ERROR;

    /* Get count */
    if (H5ESget_count(H5ES_NONE, NULL) < 0)
        TEST_ERROR;

    /* Get op counter */
    if (H5ESget_op_counter(H5ES_NONE, NULL) < 0)
        TEST_ERROR;

    /* Get error status */
    if (H5ESget_err_status(H5ES_NONE, NULL) < 0)
        TEST_ERROR;

    /* Get error count */
    if (H5ESget_err_count(H5ES_NONE, NULL) < 0)
        TEST_ERROR;

    /* Get error info */
    if (H5ESget_err_info(H5ES_NONE, 0, NULL, NULL) < 0)
        TEST_ERROR;

    /* Register insert function */
    if (H5ESregister_insert_func(H5ES_NONE, NULL, NULL) < 0)
        TEST_ERROR;

    /* Register complete function */
    if (H5ESregister_complete_func(H5ES_NONE, NULL, NULL) < 0)
        TEST_ERROR;

    /* Close */
    if (H5ESclose(H5ES_NONE) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_es_get_requests
 *
 * Purpose:     Tests getting requests from event set.
 *
 * Return:      Success:    0
 *              Failure:    number of errors
 *
 *-------------------------------------------------------------------------
 */
static int
test_es_get_requests(void)
{
    hid_t  es_id;            /* Event set ID */
    hid_t  connector_ids[2]; /* Connector IDs */
    void  *requests[2];      /* Requests */
    int    req_targets[2];   /* Dummy targets for void * requests */
    size_t count;            /* # of events in set */
    int    cmp_value;        /* Comparison value */
    bool   op_failed;        /* Whether an operation failed (unused) */

    TESTING("event set get requests");

    /* Create an event set */
    if ((es_id = H5EScreate()) < 0)
        TEST_ERROR;

    /* Get number of requests in event set */
    count = 3;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, NULL, NULL, 0, &count) < 0)
        TEST_ERROR;
    if (count != 0)
        TEST_ERROR;

    /* Get only connector IDs */
    count            = 3;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, connector_ids, NULL, 2, &count) < 0)
        TEST_ERROR;
    if (count != 0)
        TEST_ERROR;
    if (connector_ids[0] != H5I_INVALID_HID)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;

    /* Get only requests */
    count       = 3;
    requests[0] = NULL;
    requests[1] = NULL;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, NULL, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 0)
        TEST_ERROR;
    if (requests[0] != NULL)
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Get both */
    count            = 3;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    requests[0]      = NULL;
    requests[1]      = NULL;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, connector_ids, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 0)
        TEST_ERROR;
    if (connector_ids[0] != H5I_INVALID_HID)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;
    if (requests[0] != NULL)
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Insert event into event set */
    if (H5ESinsert_request(es_id, connector_ids_g[0], &req_targets[0]) < 0)
        TEST_ERROR;

    /* Get number of requests in event set */
    count = 0;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, NULL, NULL, 0, &count) < 0)
        TEST_ERROR;
    if (count != 1)
        TEST_ERROR;

    /* Get only connector IDs */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, connector_ids, NULL, 2, &count) < 0)
        TEST_ERROR;
    if (count != 1)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;

    /* Get only requests */
    count       = 0;
    requests[0] = NULL;
    requests[1] = NULL;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, NULL, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 1)
        TEST_ERROR;
    if (requests[0] != &req_targets[0])
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Get both */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    requests[0]      = NULL;
    requests[1]      = NULL;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, connector_ids, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 1)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;
    if (requests[0] != &req_targets[0])
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Insert second event into event set */
    if (H5ESinsert_request(es_id, connector_ids_g[1], &req_targets[1]) < 0)
        TEST_ERROR;

    /* Get number of requests in event set */
    count = 0;
    if (H5ESget_requests(es_id, H5_ITER_NATIVE, NULL, NULL, 0, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;

    /* Get only connector IDs */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    if (H5ESget_requests(es_id, H5_ITER_INC, connector_ids, NULL, 2, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[1], connector_ids_g[1]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[1]) < 0)
        TEST_ERROR;

    /* Try with H5_ITER_DEC */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    if (H5ESget_requests(es_id, H5_ITER_DEC, connector_ids, NULL, 2, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[1]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[1], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[1]) < 0)
        TEST_ERROR;

    /* Get only requests */
    count       = 0;
    requests[0] = NULL;
    requests[1] = NULL;
    if (H5ESget_requests(es_id, H5_ITER_INC, NULL, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    if (requests[0] != &req_targets[0])
        TEST_ERROR;
    if (requests[1] != &req_targets[1])
        TEST_ERROR;

    /* Try with H5_ITER_DEC */
    count       = 0;
    requests[0] = NULL;
    requests[1] = NULL;
    if (H5ESget_requests(es_id, H5_ITER_DEC, NULL, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    if (requests[0] != &req_targets[1])
        TEST_ERROR;
    if (requests[1] != &req_targets[0])
        TEST_ERROR;

    /* Get both */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    requests[0]      = NULL;
    requests[1]      = NULL;
    if (H5ESget_requests(es_id, H5_ITER_INC, connector_ids, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[1], connector_ids_g[1]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[1]) < 0)
        TEST_ERROR;
    if (requests[0] != &req_targets[0])
        TEST_ERROR;
    if (requests[1] != &req_targets[1])
        TEST_ERROR;

    /* Try with H5_ITER_DEC */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    requests[0]      = NULL;
    requests[1]      = NULL;
    if (H5ESget_requests(es_id, H5_ITER_DEC, connector_ids, requests, 2, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[1]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[1], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[1]) < 0)
        TEST_ERROR;
    if (requests[0] != &req_targets[1])
        TEST_ERROR;
    if (requests[1] != &req_targets[0])
        TEST_ERROR;

    /* Get only first connector ID */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    if (H5ESget_requests(es_id, H5_ITER_INC, connector_ids, NULL, 1, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;

    /* Try with H5_ITER_DEC */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    if (H5ESget_requests(es_id, H5_ITER_DEC, connector_ids, NULL, 1, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[1]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;

    /* Get only first request */
    count       = 0;
    requests[0] = NULL;
    requests[1] = NULL;
    if (H5ESget_requests(es_id, H5_ITER_INC, NULL, requests, 1, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    if (requests[0] != &req_targets[0])
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Try with H5_ITER_DEC */
    count       = 0;
    requests[0] = NULL;
    requests[1] = NULL;
    if (H5ESget_requests(es_id, H5_ITER_DEC, NULL, requests, 1, &count) < 0)
        TEST_ERROR;
    if (count != 2)
        TEST_ERROR;
    if (requests[0] != &req_targets[1])
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Get only first of both */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    requests[0]      = NULL;
    requests[1]      = NULL;
    if (H5ESget_requests(es_id, H5_ITER_INC, connector_ids, requests, 1, &count) < 0)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[0]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;
    if (requests[0] != &req_targets[0])
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Try with H5_ITER_DEC */
    count            = 0;
    connector_ids[0] = H5I_INVALID_HID;
    connector_ids[1] = H5I_INVALID_HID;
    requests[0]      = NULL;
    requests[1]      = NULL;
    if (H5ESget_requests(es_id, H5_ITER_DEC, connector_ids, requests, 1, &count) < 0)
        TEST_ERROR;
    cmp_value = 0;
    if (H5VLcmp_connector_cls(&cmp_value, connector_ids[0], connector_ids_g[1]) < 0)
        TEST_ERROR;
    if (cmp_value)
        TEST_ERROR;
    if (H5Idec_ref(connector_ids[0]) < 0)
        TEST_ERROR;
    if (connector_ids[1] != H5I_INVALID_HID)
        TEST_ERROR;
    if (requests[0] != &req_targets[1])
        TEST_ERROR;
    if (requests[1] != NULL)
        TEST_ERROR;

    /* Close the event set */
    if (H5ESwait(es_id, 10000000, &count, &op_failed) < 0)
        TEST_ERROR;
    if (H5ESclose(es_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5ESclose(es_id);
    }
    H5E_END_TRY
    return 1;
}

/* Link iteration callback for test_es_native_async() */
static herr_t
count_links_cb(hid_t H5_ATTR_UNUSED group, const char H5_ATTR_UNUSED *name,
               const H5L_info2_t H5_ATTR_UNUSED *info, void *op_data)
{
    (*(int *)op_data)++;
    return H5_ITER_CONT;
}

/*-------------------------------------------------------------------------
 * Function:    test_es_native_async
 *
 * Purpose:     Call every asynchronous ("_async") API routine with an
 *              event set. The native VOL connector completes each
 *              operation before returning, so the results can be checked
 *              right away and the event set stays empty.
 *
 * Return:      Success: 0
 *              Failure: 1
 *
 *-------------------------------------------------------------------------
 */
static int
test_es_native_async(hid_t fapl_id)
{
    char        filename[1024];
    hid_t       es_id = H5I_INVALID_HID;
    hid_t       fid = H5I_INVALID_HID, fid2 = H5I_INVALID_HID;
    hid_t       gid = H5I_INVALID_HID, gid2 = H5I_INVALID_HID;
    hid_t       sid = H5I_INVALID_HID, sid2 = H5I_INVALID_HID;
    hid_t       did = H5I_INVALID_HID, did2 = H5I_INVALID_HID, dcpl = H5I_INVALID_HID;
    hid_t       aid = H5I_INVALID_HID, tid = H5I_INVALID_HID, oid = H5I_INVALID_HID;
    hsize_t     dims[1] = {4}, max_dims[1] = {H5S_UNLIMITED}, chunk_dims[1] = {2}, new_dims[1] = {6};
    int         wbuf[6]  = {1, 2, 3, 4, 5, 6}, rbuf[6], rbuf2[6];
    int         attr_val = 7, attr_rval = 0;
    bool        exists = false;
    H5G_info_t  ginfo;
    H5O_info2_t oinfo;
    H5R_ref_t   obj_ref, reg_ref, attr_ref;
    hsize_t     idx    = 0;
    int         nlinks = 0;
    size_t      count;
    bool        op_failed;
    hid_t       multi_dids[2], multi_types[2], multi_spaces[2];
    void       *multi_bufs[2];
    const void *multi_cbufs[2];

    TESTING("async API routines with the native connector");

    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));

    if ((es_id = H5EScreate()) < 0)
        TEST_ERROR;

    /* Files */
    if ((fid = H5Fcreate_async(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id, es_id)) < 0)
        TEST_ERROR;

    /* Groups */
    if ((gid = H5Gcreate_async(fid, "grp", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Gclose_async(gid, es_id) < 0)
        TEST_ERROR;
    if ((gid = H5Gopen_async(fid, "grp", H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;

    /* Datasets */
    if ((sid = H5Screate_simple(1, dims, max_dims)) < 0)
        TEST_ERROR;
    if ((dcpl = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl, 1, chunk_dims) < 0)
        TEST_ERROR;
    if ((did = H5Dcreate_async(gid, "dset", H5T_NATIVE_INT, sid, H5P_DEFAULT, dcpl, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if ((did2 = H5Dcreate_async(gid, "dset2", H5T_NATIVE_INT, sid, H5P_DEFAULT, dcpl, H5P_DEFAULT, es_id)) <
        0)
        TEST_ERROR;
    if (H5Dwrite_async(did, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, wbuf, es_id) < 0)
        TEST_ERROR;
    if (H5Dset_extent_async(did, new_dims, es_id) < 0)
        TEST_ERROR;
    if ((sid2 = H5Dget_space_async(did, es_id)) < 0)
        TEST_ERROR;
    if (H5Sget_simple_extent_npoints(sid2) != 6)
        TEST_ERROR;
    if (H5Sclose(sid2) < 0)
        TEST_ERROR;
    sid2 = H5I_INVALID_HID;
    if (H5Dclose_async(did, es_id) < 0)
        TEST_ERROR;
    if ((did = H5Dopen_async(gid, "dset", H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    memset(rbuf, 0, sizeof(rbuf));
    if (H5Dread_async(did, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, rbuf, es_id) < 0)
        TEST_ERROR;
    if (rbuf[3] != 4)
        TEST_ERROR;

    /* Multi-dataset I/O, with both datasets the same size */
    if (H5Dset_extent_async(did2, new_dims, es_id) < 0)
        TEST_ERROR;
    multi_dids[0]   = did;
    multi_dids[1]   = did2;
    multi_types[0]  = H5T_NATIVE_INT;
    multi_types[1]  = H5T_NATIVE_INT;
    multi_spaces[0] = H5S_ALL;
    multi_spaces[1] = H5S_ALL;
    multi_cbufs[0]  = wbuf;
    multi_cbufs[1]  = wbuf;
    if (H5Dwrite_multi_async(2, multi_dids, multi_types, multi_spaces, multi_spaces, H5P_DEFAULT, multi_cbufs,
                             es_id) < 0)
        TEST_ERROR;
    memset(rbuf, 0, sizeof(rbuf));
    memset(rbuf2, 0, sizeof(rbuf2));
    multi_bufs[0] = rbuf;
    multi_bufs[1] = rbuf2;
    if (H5Dread_multi_async(2, multi_dids, multi_types, multi_spaces, multi_spaces, H5P_DEFAULT, multi_bufs,
                            es_id) < 0)
        TEST_ERROR;
    if (rbuf[5] != 6 || rbuf2[5] != 6)
        TEST_ERROR;

    /* Attributes */
    if (H5Sclose(sid) < 0)
        TEST_ERROR;
    if ((sid = H5Screate(H5S_SCALAR)) < 0)
        TEST_ERROR;
    if ((aid = H5Acreate_async(did, "attr", H5T_NATIVE_INT, sid, H5P_DEFAULT, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Awrite_async(aid, H5T_NATIVE_INT, &attr_val, es_id) < 0)
        TEST_ERROR;
    if (H5Aclose_async(aid, es_id) < 0)
        TEST_ERROR;
    if ((aid = H5Acreate_by_name_async(gid, "dset", "attr2", H5T_NATIVE_INT, sid, H5P_DEFAULT, H5P_DEFAULT,
                                       H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Aclose_async(aid, es_id) < 0)
        TEST_ERROR;
    if (H5Aexists_async(did, "attr", &exists, es_id) < 0 || !exists)
        TEST_ERROR;
    exists = false;
    if (H5Aexists_by_name_async(gid, "dset", "attr2", &exists, H5P_DEFAULT, es_id) < 0 || !exists)
        TEST_ERROR;
    if ((aid = H5Aopen_async(did, "attr", H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Aread_async(aid, H5T_NATIVE_INT, &attr_rval, es_id) < 0)
        TEST_ERROR;
    if (attr_rval != attr_val)
        TEST_ERROR;
    if (H5Aclose_async(aid, es_id) < 0)
        TEST_ERROR;
    if ((aid = H5Aopen_by_name_async(gid, "dset", "attr", H5P_DEFAULT, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Aclose_async(aid, es_id) < 0)
        TEST_ERROR;
    if ((aid = H5Aopen_by_idx_async(gid, "dset", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5P_DEFAULT,
                                    es_id)) < 0)
        TEST_ERROR;
    if (H5Aclose_async(aid, es_id) < 0)
        TEST_ERROR;
    aid = H5I_INVALID_HID;
    if (H5Arename_async(did, "attr", "attr_renamed", es_id) < 0)
        TEST_ERROR;
    if (H5Arename_by_name_async(gid, "dset", "attr2", "attr2_renamed", H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;

    /* Committed datatypes */
    if ((tid = H5Tcopy(H5T_NATIVE_INT)) < 0)
        TEST_ERROR;
    if (H5Tcommit_async(gid, "dtype", tid, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    if (H5Tclose_async(tid, es_id) < 0)
        TEST_ERROR;
    if ((tid = H5Topen_async(gid, "dtype", H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Tclose_async(tid, es_id) < 0)
        TEST_ERROR;
    tid = H5I_INVALID_HID;

    /* Links */
    if (H5Lcreate_hard_async(gid, "dset", gid, "hard", H5P_DEFAULT, H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    if (H5Lcreate_soft_async("/grp/dset", gid, "soft", H5P_DEFAULT, H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    exists = false;
    if (H5Lexists_async(gid, "soft", &exists, H5P_DEFAULT, es_id) < 0 || !exists)
        TEST_ERROR;
    if (H5Literate_async(gid, H5_INDEX_NAME, H5_ITER_INC, &idx, count_links_cb, &nlinks, es_id) < 0)
        TEST_ERROR;
    if (nlinks != 5) /* dset, dset2, dtype, hard, soft */
        TEST_ERROR;
    if (H5Ldelete_async(gid, "soft", H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    if (H5Ldelete_by_idx_async(fid, "grp", H5_INDEX_NAME, H5_ITER_INC, 3, H5P_DEFAULT, es_id) < 0) /* hard */
        TEST_ERROR;

    /* Group information */
    if (H5Gget_info_async(gid, &ginfo, es_id) < 0)
        TEST_ERROR;
    if (ginfo.nlinks != 3)
        TEST_ERROR;
    if (H5Gget_info_by_name_async(fid, "grp", &ginfo, H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    if (H5Gget_info_by_idx_async(fid, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ginfo, H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    if (ginfo.nlinks != 3)
        TEST_ERROR;

    /* Objects */
    if ((oid = H5Oopen_async(gid, "dset", H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Oflush_async(oid, es_id) < 0)
        TEST_ERROR;
    if (H5Orefresh_async(oid, es_id) < 0)
        TEST_ERROR;
    if (H5Oclose_async(oid, es_id) < 0)
        TEST_ERROR;
    if ((oid = H5Oopen_by_idx_async(fid, "grp", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Oclose_async(oid, es_id) < 0)
        TEST_ERROR;
    oid = H5I_INVALID_HID;
    if (H5Ocopy_async(gid, "dset", fid, "dset_copy", H5P_DEFAULT, H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    if (H5Oget_info_by_name_async(fid, "dset_copy", &oinfo, H5O_INFO_BASIC, H5P_DEFAULT, es_id) < 0)
        TEST_ERROR;
    if (oinfo.type != H5O_TYPE_DATASET)
        TEST_ERROR;

    /* References */
    if (H5Rcreate_object(gid, "dset", H5P_DEFAULT, &obj_ref) < 0)
        TEST_ERROR;
    if ((sid2 = H5Dget_space(did)) < 0)
        TEST_ERROR;
    if (H5Sselect_all(sid2) < 0)
        TEST_ERROR;
    if (H5Rcreate_region(gid, "dset", sid2, H5P_DEFAULT, &reg_ref) < 0)
        TEST_ERROR;
    if (H5Sclose(sid2) < 0)
        TEST_ERROR;
    sid2 = H5I_INVALID_HID;
    if (H5Rcreate_attr(gid, "dset", "attr_renamed", H5P_DEFAULT, &attr_ref) < 0)
        TEST_ERROR;
    if ((oid = H5Ropen_object_async(&obj_ref, H5P_DEFAULT, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Oclose(oid) < 0)
        TEST_ERROR;
    if ((sid2 = H5Ropen_region_async(&reg_ref, H5P_DEFAULT, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Sclose(sid2) < 0)
        TEST_ERROR;
    sid2 = H5I_INVALID_HID;
    if ((aid = H5Ropen_attr_async(&attr_ref, H5P_DEFAULT, H5P_DEFAULT, es_id)) < 0)
        TEST_ERROR;
    if (H5Aclose(aid) < 0)
        TEST_ERROR;
    aid = H5I_INVALID_HID;
    oid = H5I_INVALID_HID;
    if (H5Rdestroy(&obj_ref) < 0 || H5Rdestroy(&reg_ref) < 0 || H5Rdestroy(&attr_ref) < 0)
        TEST_ERROR;

    /* Close, then flush, reopen and close the file */
    if (H5Dclose_async(did, es_id) < 0)
        TEST_ERROR;
    if (H5Dclose_async(did2, es_id) < 0)
        TEST_ERROR;
    did = did2 = H5I_INVALID_HID;
    if (H5Gclose_async(gid, es_id) < 0)
        TEST_ERROR;
    gid = H5I_INVALID_HID;
    if (H5Fflush_async(fid, H5F_SCOPE_GLOBAL, es_id) < 0)
        TEST_ERROR;
    if ((fid2 = H5Freopen_async(fid, es_id)) < 0)
        TEST_ERROR;
    if (H5Fclose_async(fid2, es_id) < 0)
        TEST_ERROR;
    if (H5Fclose_async(fid, es_id) < 0)
        TEST_ERROR;
    fid = fid2 = H5I_INVALID_HID;
    if ((fid = H5Fopen_async(filename, H5F_ACC_RDONLY, fapl_id, es_id)) < 0)
        TEST_ERROR;
    if ((gid2 = H5Gopen2(fid, "grp", H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Gclose(gid2) < 0)
        TEST_ERROR;
    gid2 = H5I_INVALID_HID;
    if (H5Fclose_async(fid, es_id) < 0)
        TEST_ERROR;
    fid = H5I_INVALID_HID;

    /* The native connector finished each operation, so nothing is pending */
    if (H5ESwait(es_id, H5ES_WAIT_FOREVER, &count, &op_failed) < 0)
        TEST_ERROR;
    if (count != 0 || op_failed)
        TEST_ERROR;
    if (H5ESclose(es_id) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl) < 0)
        TEST_ERROR;
    if (H5Sclose(sid) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Aclose(aid);
        H5Tclose(tid);
        H5Oclose(oid);
        H5Dclose(did);
        H5Dclose(did2);
        H5Gclose(gid);
        H5Gclose(gid2);
        H5Sclose(sid);
        H5Sclose(sid2);
        H5Pclose(dcpl);
        H5Fclose(fid);
        H5Fclose(fid2);
        H5ESclose(es_id);
    }
    H5E_END_TRY
    return 1;
} /* end test_es_native_async() */

/*-------------------------------------------------------------------------
 * Function:    main
 *
 * Purpose:     Tests event sets
 *
 * Return:      Success: EXIT_SUCCESS
 *              Failure: EXIT_FAILURE
 *
 *-------------------------------------------------------------------------
 */
int
main(void)
{
    hid_t fapl_id = H5I_INVALID_HID; /* File access property list */
    int   i;                         /* Local index variable */
    int   nerrors = 0;               /* Error count */

    /* Setup */
    h5_test_init();
    fapl_id = h5_fileaccess();

    /* Register dummy connector IDs */
    for (i = 0; i < EVENT_SET_NUM_CONNECTOR_IDS; i++)
        if ((connector_ids_g[i] = H5VLregister_connector(&fake_wait_vol_g, H5P_DEFAULT)) < 0)
            TEST_ERROR;

    /* Tests */
    nerrors += test_es_create();
    nerrors += test_es_none();
    nerrors += test_es_get_requests();
    nerrors += test_es_native_async(fapl_id);

    /* Unregister dummy connectors */
    for (i = 0; i < EVENT_SET_NUM_CONNECTOR_IDS; i++)
        if (H5VLunregister_connector(connector_ids_g[i]) < 0)
            TEST_ERROR;

    /* Cleanup */
    h5_cleanup(FILENAME, fapl_id);

    /* Check for any errors */
    if (nerrors)
        goto error;

    /* Report status */
    puts("All event set tests passed.");

    exit(EXIT_SUCCESS);

error:
    puts("***** EVENT SET TESTS FAILED *****");
    exit(EXIT_FAILURE);
} /* end main() */
