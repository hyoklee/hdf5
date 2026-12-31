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

/* Purpose: Tests the metadata cache logging framework */

#include "h5test.h"

#define LOG_LOCATION "cache_logging.out"

static const char *FILENAME[] = {"cache_logging", NULL};

#define N_GROUPS 100

/*-------------------------------------------------------------------------
 * Function:    test_logging_api
 *
 * Purpose:     Tests the API calls that affect mdc logging
 *
 * Return:      Success:        0
 *              Failure:        -1
 *-------------------------------------------------------------------------
 */
static herr_t
test_logging_api(void)
{
    hid_t  fapl = H5I_INVALID_HID;
    bool   is_enabled;
    bool   is_enabled_out;
    bool   start_on_access;
    bool   start_on_access_out;
    char  *location = NULL;
    size_t size;

    hid_t fid = H5I_INVALID_HID;
    hid_t gid = H5I_INVALID_HID;
    bool  is_currently_logging;
    char  group_name[12];
    char  filename[1024];
    int   i;

    TESTING("metadata cache log api calls");

    fapl = h5_fileaccess();
    h5_fixname(FILENAME[0], fapl, filename, sizeof filename);

    /* Set up metadata cache logging */
    is_enabled      = true;
    start_on_access = false;
    if (H5Pset_mdc_log_options(fapl, is_enabled, LOG_LOCATION, start_on_access) < 0)
        TEST_ERROR;

    /* Ensure that setting the property twice doesn't cause problems
     * (addresses a previous bug).
     */
    if (H5Pset_mdc_log_options(fapl, is_enabled, LOG_LOCATION, start_on_access) < 0)
        TEST_ERROR;

    /* Check to make sure that the property list getter returns the correct
     * location string buffer size;
     */
    is_enabled_out      = false;
    start_on_access_out = true;
    location            = NULL;
    size                = 999;
    if (H5Pget_mdc_log_options(fapl, &is_enabled_out, location, &size, &start_on_access_out) < 0)
        TEST_ERROR;
    if (size != strlen(LOG_LOCATION) + 1)
        TEST_ERROR;

    /* Check to make sure that the property list getter works */
    if (NULL == (location = (char *)calloc(size, sizeof(char))))
        TEST_ERROR;
    if (H5Pget_mdc_log_options(fapl, &is_enabled_out, location, &size, &start_on_access_out) < 0)
        TEST_ERROR;
    if ((is_enabled != is_enabled_out) || (start_on_access != start_on_access_out) ||
        strcmp(LOG_LOCATION, location) != 0)
        TEST_ERROR;

    /* Create a file */
    if (H5Pset_libver_bounds(fapl, H5F_LIBVER_LATEST, H5F_LIBVER_LATEST) < 0)
        TEST_ERROR;
    if ((fid = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl)) < 0)
        TEST_ERROR;

    /* Check to see if the logging flags were set correctly */
    is_enabled           = false;
    is_currently_logging = true;
    if ((H5Fget_mdc_logging_status(fid, &is_enabled, &is_currently_logging) < 0) || (is_enabled != true) ||
        (is_currently_logging != false))
        TEST_ERROR;

    /* Turn on logging and check flags */
    if (H5Fstart_mdc_logging(fid) < 0)
        TEST_ERROR;
    is_enabled           = false;
    is_currently_logging = false;
    if ((H5Fget_mdc_logging_status(fid, &is_enabled, &is_currently_logging) < 0) || (is_enabled != true) ||
        (is_currently_logging != true))
        TEST_ERROR;

    /* Perform some manipulations */
    for (i = 0; i < N_GROUPS; i++) {
        memset(group_name, 0, sizeof(group_name));
        snprintf(group_name, sizeof(group_name), "%d", i);
        if ((gid = H5Gcreate2(fid, group_name, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Gclose(gid) < 0)
            TEST_ERROR;
    }

    /* Turn off logging and check flags */
    if (H5Fstop_mdc_logging(fid) < 0)
        TEST_ERROR;
    is_enabled           = false;
    is_currently_logging = true;
    if ((H5Fget_mdc_logging_status(fid, &is_enabled, &is_currently_logging) < 0) || (is_enabled != true) ||
        (is_currently_logging != false))
        TEST_ERROR;

    /* Clean up */
    free(location);
    if (H5Fclose(fid) < 0)
        TEST_ERROR;

    HDremove(LOG_LOCATION);
    h5_delete_all_test_files(FILENAME, fapl);
    H5Pclose(fapl);

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Pclose(fapl);
    }
    H5E_END_TRY

    return 1;
} /* test_logging_api() */

/*-------------------------------------------------------------------------
 * Function:    log_contains
 *
 * Purpose:     Checks whether the log file contains the given text.
 *
 * Return:      true / false
 *-------------------------------------------------------------------------
 */
static bool
log_contains(const char *log_name, const char *text)
{
    FILE  *file  = NULL;
    char  *buf   = NULL;
    long   size  = 0;
    size_t nread = 0;
    bool   found = false;

    if (NULL == (file = fopen(log_name, "r")))
        return false;
    if (fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) > 0 &&
        NULL != (buf = (char *)malloc((size_t)size + 1))) {
        rewind(file);
        nread      = fread(buf, 1, (size_t)size, file);
        buf[nread] = '\0';
        found      = (NULL != strstr(buf, text));
    }
    free(buf);
    fclose(file);

    return found;
}

/*-------------------------------------------------------------------------
 * Function:    test_log_messages
 *
 * Purpose:     Does things to a file that make the metadata cache write
 *              every kind of log message, and checks that the log has
 *              them. The log is in the JSON style when it is set up with
 *              H5Pset_mdc_log_options(), and in the trace style when it
 *              is set up with the metadata cache configuration.
 *
 * Return:      Success:        0
 *              Failure:        1
 *-------------------------------------------------------------------------
 */
static herr_t
test_log_messages(bool json)
{
    /* The text that each kind of message has, in the JSON and in the trace style */
    static const char *const json_actions[] = {
        "\"action\":\"logging start\"", "\"action\":\"create\"",     "\"action\":\"insert\"",
        "\"action\":\"protect\"",       "\"action\":\"unprotect\"",  "\"action\":\"dirty\"",
        "\"action\":\"pin\"",           "\"action\":\"unpin\"",      "\"action\":\"resize\"",
        "\"action\":\"expunge\"",       "\"action\":\"flush\"",      "\"action\":\"set_config\"",
        "\"action\":\"evict\"",         "\"action\":\"create_fd\"",  "\"action\":\"destroy_fd\"",
        "\"action\":\"clean\"",         "\"action\":\"serialized\"", "\"action\":\"unserialized\"",
        "\"action\":\"move\"",          "\"action\":\"remove\"",     "\"action\":\"destroy\"",
    };
    static const char *const trace_actions[] = {
        "H5AC_insert_entry ",
        "H5AC_protect ",
        "H5AC_unprotect ",
        "H5AC_mark_entry_dirty ",
        "H5AC_pin_protected_entry ",
        "H5AC_unpin_entry ",
        "H5AC_resize_entry ",
        "H5AC_expunge_entry ",
        "H5AC_flush ",
        "H5AC_set_cache_auto_resize_config ",
        "H5AC_create_flush_dependency ",
        "H5AC_destroy_flush_dependency ",
        "H5AC_mark_entry_clean ",
        "H5AC_mark_entry_serialized ",
        "H5AC_mark_entry_unserialized ",
        "H5AC_move_entry ",
        "H5AC_remove_entry ",
    };
    const char *const  *actions  = json ? json_actions : trace_actions;
    size_t              nactions = json ? NELMTS(json_actions) : NELMTS(trace_actions);
    const char         *log_name = json ? "cache_logging_json.out" : "cache_logging_trace.out";
    H5AC_cache_config_t config;
    hid_t               fapl      = H5I_INVALID_HID;
    hid_t               fid       = H5I_INVALID_HID;
    hid_t               gcpl      = H5I_INVALID_HID;
    hid_t               gid       = H5I_INVALID_HID;
    hid_t               dcpl      = H5I_INVALID_HID;
    hid_t               sid       = H5I_INVALID_HID;
    hid_t               sid2      = H5I_INVALID_HID;
    hid_t               did       = H5I_INVALID_HID;
    hid_t               did2      = H5I_INVALID_HID;
    hid_t               aid       = H5I_INVALID_HID;
    hsize_t             dims[1]   = {200};
    hsize_t             max[1]    = {H5S_UNLIMITED};
    hsize_t             chunk[1]  = {2};
    hsize_t             dims2[2]  = {20, 20};
    hsize_t             max2[2]   = {H5S_UNLIMITED, H5S_UNLIMITED};
    hsize_t             chunk2[2] = {2, 2};
    int                *data      = NULL;
    char                name[64];
    char                filename[1024];
    size_t              u;
    unsigned            nmissing = 0;
    int                 i;

    TESTING_2(json ? "metadata cache log messages in the JSON style"
                   : "metadata cache log messages in the trace style");

    /* Part of the test writes to the file as a single writer with multiple
     * readers, which only some file drivers can do
     */
    if (!h5_using_default_driver(NULL)) {
        SKIPPED();
        puts("    the file driver does not support SWMR access");
        return 0;
    }

    if (NULL == (data = (int *)calloc((size_t)1600, sizeof(int))))
        TEST_ERROR;

    fapl = h5_fileaccess();
    h5_fixname(FILENAME[0], fapl, filename, sizeof filename);
    if (H5Pset_libver_bounds(fapl, H5F_LIBVER_LATEST, H5F_LIBVER_LATEST) < 0)
        TEST_ERROR;

    if (json) {
        /* Start logging when the file is created */
        if (H5Pset_mdc_log_options(fapl, true, log_name, true) < 0)
            TEST_ERROR;
    }
    else {
        config.version = H5AC__CURR_CACHE_CONFIG_VERSION;
        if (H5Pget_mdc_config(fapl, &config) < 0)
            TEST_ERROR;
        config.open_trace_file = true;
        strcpy(config.trace_file_name, log_name);
        if (H5Pset_mdc_config(fapl, &config) < 0)
            TEST_ERROR;
    }

    if ((fid = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl)) < 0)
        TEST_ERROR;

    /* A group with many links, indexed by name and by creation order */
    if ((gcpl = H5Pcreate(H5P_GROUP_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_link_creation_order(gcpl, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if ((gid = H5Gcreate2(fid, "group", H5P_DEFAULT, gcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    for (i = 0; i < 200; i++) {
        snprintf(name, sizeof(name), "a_link_with_a_long_name_%03d", i);
        if (H5Lcreate_soft("/group", gid, name, H5P_DEFAULT, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }
    if (H5Gclose(gid) < 0)
        TEST_ERROR;

    /* A group like it that is deleted, with its heap and B-trees */
    if ((gid = H5Gcreate2(fid, "deleted_group", H5P_DEFAULT, gcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    for (i = 0; i < 200; i++) {
        snprintf(name, sizeof(name), "a_link_with_a_long_name_%03d", i);
        if (H5Lcreate_soft("/group", gid, name, H5P_DEFAULT, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }
    if (H5Gclose(gid) < 0)
        TEST_ERROR;
    if (H5Ldelete(fid, "deleted_group", H5P_DEFAULT) < 0)
        TEST_ERROR;
    if (H5Pclose(gcpl) < 0)
        TEST_ERROR;

    /* Datasets whose chunks are indexed by an extensible array and by a v2 B-tree */
    if ((dcpl = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl, 1, chunk) < 0)
        TEST_ERROR;
    if ((sid = H5Screate_simple(1, dims, max)) < 0)
        TEST_ERROR;
    if ((did = H5Dcreate2(fid, "earray", H5T_NATIVE_INT, sid, H5P_DEFAULT, dcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(did, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl, 2, chunk2) < 0)
        TEST_ERROR;
    if ((sid2 = H5Screate_simple(2, dims2, max2)) < 0)
        TEST_ERROR;
    if ((did2 = H5Dcreate2(fid, "btree2", H5T_NATIVE_INT, sid2, H5P_DEFAULT, dcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(did2, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dclose(did2) < 0)
        TEST_ERROR;

    /* Attributes, which make the object header grow */
    for (i = 0; i < 20; i++) {
        snprintf(name, sizeof(name), "attribute%02d", i);
        if ((aid = H5Acreate2(did, name, H5T_NATIVE_INT, sid, H5P_DEFAULT, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Awrite(aid, H5T_NATIVE_INT, data) < 0)
            TEST_ERROR;
        if (H5Aclose(aid) < 0)
            TEST_ERROR;
    }
    if (H5Dclose(did) < 0)
        TEST_ERROR;

    /* A dataset that is deleted */
    if ((did = H5Dcreate2(fid, "deleted", H5T_NATIVE_INT, sid2, H5P_DEFAULT, dcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(did, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if (H5Ldelete(fid, "deleted", H5P_DEFAULT) < 0)
        TEST_ERROR;

    if (H5Fflush(fid, H5F_SCOPE_GLOBAL) < 0)
        TEST_ERROR;

    /* Set the configuration of the cache to what it is */
    config.version = H5AC__CURR_CACHE_CONFIG_VERSION;
    if (H5Fget_mdc_config(fid, &config) < 0)
        TEST_ERROR;
    if (H5Fset_mdc_config(fid, &config) < 0)
        TEST_ERROR;

    /* Extend the datasets as a single writer with multiple readers. The
     * chunk indexes then use flush dependencies and proxy entries, and
     * changed nodes of the B-tree are moved.
     */
    if (H5Fstart_swmr_write(fid) < 0)
        TEST_ERROR;
    if ((did = H5Dopen2(fid, "earray", H5P_DEFAULT)) < 0)
        TEST_ERROR;
    dims[0] = 1600;
    if (H5Dset_extent(did, dims) < 0)
        TEST_ERROR;
    if (H5Dwrite(did, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dflush(did) < 0)
        TEST_ERROR;
    if ((did2 = H5Dopen2(fid, "btree2", H5P_DEFAULT)) < 0)
        TEST_ERROR;
    dims2[0] = 40;
    dims2[1] = 40;
    if (H5Dset_extent(did2, dims2) < 0)
        TEST_ERROR;
    if (H5Dwrite(did2, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dflush(did2) < 0)
        TEST_ERROR;

    if (H5Dclose(did2) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;

    /* Delete a dataset, which removes the proxy entry of its chunk index from the cache */
    if (H5Ldelete(fid, "btree2", H5P_DEFAULT) < 0)
        TEST_ERROR;

    if (H5Sclose(sid2) < 0)
        TEST_ERROR;
    if (H5Sclose(sid) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl) < 0)
        TEST_ERROR;

    if (!json) {
        /* Close the log before the file is closed */
        config.version = H5AC__CURR_CACHE_CONFIG_VERSION;
        if (H5Fget_mdc_config(fid, &config) < 0)
            TEST_ERROR;
        config.close_trace_file = true;
        if (H5Fset_mdc_config(fid, &config) < 0)
            TEST_ERROR;
    }
    if (H5Fclose(fid) < 0)
        TEST_ERROR;

    for (u = 0; u < nactions; u++)
        if (!log_contains(log_name, actions[u])) {
            if (0 == nmissing)
                H5_FAILED();
            printf("    the log does not have '%s'\n", actions[u]);
            nmissing++;
        }
    if (nmissing > 0)
        goto error;

    HDremove(log_name);
    h5_delete_all_test_files(FILENAME, fapl);
    if (H5Pclose(fapl) < 0)
        TEST_ERROR;
    free(data);

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Aclose(aid);
        H5Dclose(did2);
        H5Dclose(did);
        H5Sclose(sid2);
        H5Sclose(sid);
        H5Pclose(dcpl);
        H5Gclose(gid);
        H5Pclose(gcpl);
        H5Fclose(fid);
        H5Pclose(fapl);
    }
    H5E_END_TRY
    free(data);

    return 1;
} /* test_log_messages() */

/*-------------------------------------------------------------------------
 * Function:    main
 *
 * Purpose:     Test basic cache logging operations
 *
 * Return:      Success:        zero
 *              Failure:        non-zero
 *
 *-------------------------------------------------------------------------
 */
int
main(void)
{
    int nerrors = 0;

    /* Reset library */
    h5_test_init();

    printf("Testing basic metadata cache logging functionality.\n");

    nerrors += test_logging_api();
    nerrors += test_log_messages(true);
    nerrors += test_log_messages(false);

    if (nerrors) {
        printf("***** %d Metadata cache logging TEST%s FAILED! *****\n", nerrors, nerrors > 1 ? "S" : "");
        exit(EXIT_FAILURE);
    }

    printf("All Metadata Cache Logging tests passed.\n");

    exit(EXIT_SUCCESS);
}
