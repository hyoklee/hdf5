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
 * Purpose:     Tests that the property list functions (H5P*) reject invalid
 *              arguments: an identifier that is not a property list, a
 *              property list of the wrong class, and values that are out of
 *              range.
 */

#include "h5test.h"

static int nerrors_g = 0;

/* The identifier that the calls inside BAD_ID use */
static hid_t id = H5I_INVALID_HID;

/* A property list of a class that none of the functions tested with BAD_ID accepts */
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
 * property list of the wrong class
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

/* Callbacks that are never called */
static herr_t
flush_cb(hid_t H5_ATTR_UNUSED obj_id, void H5_ATTR_UNUSED *udata)
{
    return SUCCEED;
}

static H5Z_cb_return_t
filter_cb(H5Z_filter_t H5_ATTR_UNUSED filter, void H5_ATTR_UNUSED *buf, size_t H5_ATTR_UNUSED buf_size,
          void H5_ATTR_UNUSED *op_data)
{
    return H5Z_CB_FAIL;
}

static H5T_conv_ret_t
conv_cb(H5T_conv_except_t H5_ATTR_UNUSED except_type, hid_t H5_ATTR_UNUSED src_id,
        hid_t H5_ATTR_UNUSED dst_id, void H5_ATTR_UNUSED *src_buf, void H5_ATTR_UNUSED *dst_buf,
        void H5_ATTR_UNUSED *op_data)
{
    return H5T_CONV_ABORT;
}

static herr_t
elink_cb(const char H5_ATTR_UNUSED *parent_file_name, const char H5_ATTR_UNUSED *parent_group_name,
         const char H5_ATTR_UNUSED *child_file_name, const char H5_ATTR_UNUSED *child_object_name,
         unsigned H5_ATTR_UNUSED *acc_flags, hid_t H5_ATTR_UNUSED fapl_id, void H5_ATTR_UNUSED *op_data)
{
    return SUCCEED;
}

static H5O_mcdt_search_ret_t
mcdt_cb(void H5_ATTR_UNUSED *op_data)
{
    return H5O_MCDT_SEARCH_CONT;
}

static herr_t
append_cb(hid_t H5_ATTR_UNUSED dset_id, hsize_t H5_ATTR_UNUSED *cur_dims, void H5_ATTR_UNUSED *op_data)
{
    return SUCCEED;
}

static herr_t
iter_cb(hid_t H5_ATTR_UNUSED plist_id, const char H5_ATTR_UNUSED *name, void H5_ATTR_UNUSED *op_data)
{
    return SUCCEED;
}

/*-------------------------------------------------------------------------
 * Function:    test_fapl
 *
 * Purpose:     File access property lists
 *-------------------------------------------------------------------------
 */
static void
test_fapl(void)
{
    hid_t                       fapl_id = H5I_INVALID_HID;
    hsize_t                     hs1 = 0, hs2 = 0;
    size_t                      sz1 = 0, sz2 = 0;
    int                         i1 = 0;
    unsigned                    u1 = 0, u2 = 0;
    double                      d1 = 0;
    bool                        b1 = false, b2 = false;
    hbool_t                     hb1 = false, hb2 = false;
    uint64_t                    flags    = 0;
    H5FD_mem_t                  mem_type = H5FD_MEM_DEFAULT;
    H5F_close_degree_t          degree   = H5F_CLOSE_DEFAULT;
    H5F_libver_t                low = H5F_LIBVER_EARLIEST, high = H5F_LIBVER_LATEST;
    H5AC_cache_config_t         mdc_config;
    H5AC_cache_image_config_t   image_config;
    H5FD_file_image_callbacks_t callbacks;
    H5F_flush_cb_t              flush_func = NULL;
    void                       *udata      = NULL;
    void                       *buf        = NULL;
    char                        str[64];
    char                        image[8] = {0};
    hid_t                       vol_id   = H5I_INVALID_HID;
    void                       *vol_info = NULL;

    START("file access property list functions");

    fapl_id = H5Pcreate(H5P_FILE_ACCESS);
    wrong_g = H5Pcreate(H5P_DATASET_CREATE);
    memset(&mdc_config, 0, sizeof(mdc_config));
    memset(&image_config, 0, sizeof(image_config));
    memset(&callbacks, 0, sizeof(callbacks));

    BAD_ID(H5Pset_alignment(id, 1, 1));
    BAD(H5Pset_alignment(fapl_id, 1, 0));
    BAD_ID(H5Pget_alignment(id, &hs1, &hs2));

    BAD_HID(H5Pset_driver(id, H5FD_SEC2, NULL));
    BAD(H5Pset_driver(fapl_id, H5I_INVALID_HID, NULL));
    BAD(H5Pset_driver(wrong_g, H5FD_SEC2, NULL));
    BAD_HID(H5Pset_driver_by_name(id, "sec2", NULL));
    BAD(H5Pset_driver_by_name(fapl_id, NULL, NULL));
    BAD(H5Pset_driver_by_name(fapl_id, "", NULL));
    BAD(H5Pset_driver_by_name(fapl_id, "no_such_driver", NULL));
    BAD_HID(H5Pset_driver_by_value(id, H5_VFD_SEC2, NULL));
    BAD(H5Pset_driver_by_value(fapl_id, (H5FD_class_value_t)-2, NULL));
    BAD(H5Pset_driver_by_value(fapl_id, (H5FD_class_value_t)250, NULL));
    BAD_HID(H5Pget_driver(id));
    BAD(H5Pget_driver(wrong_g));
    id = H5I_INVALID_HID;
    BAD_PTR(H5Pget_driver_info(id));
    BAD_ID(H5Pget_driver_config_str(id, str, sizeof(str)));
    BAD(H5Pget_driver_config_str(fapl_id, NULL, sizeof(str)));

    BAD_ID(H5Pset_family_offset(id, 0));
    BAD(H5Pset_family_offset(H5P_DEFAULT, 0));
    BAD_ID(H5Pget_family_offset(id, &hs1));
    BAD(H5Pget_family_offset(H5P_DEFAULT, &hs1));
    BAD_ID(H5Pset_multi_type(id, H5FD_MEM_SUPER));
    BAD(H5Pset_multi_type(H5P_DEFAULT, H5FD_MEM_SUPER));
    BAD_ID(H5Pget_multi_type(id, &mem_type));
    BAD(H5Pget_multi_type(H5P_DEFAULT, &mem_type));

    BAD_ID(H5Pset_cache(id, 0, 521, 1024, 0.5));
    BAD(H5Pset_cache(fapl_id, 0, 521, 1024, -0.5));
    BAD(H5Pset_cache(fapl_id, 0, 521, 1024, 1.5));
    BAD_ID(H5Pget_cache(id, &i1, &sz1, &sz2, &d1));

    BAD_ID(H5Pset_mdc_config(id, &mdc_config));
    BAD(H5Pset_mdc_config(fapl_id, &mdc_config));
    BAD(H5Pset_mdc_config(fapl_id, NULL));
    BAD_ID(H5Pget_mdc_config(id, &mdc_config));
    BAD(H5Pget_mdc_config(fapl_id, NULL));
    BAD(H5Pget_mdc_config(fapl_id, &mdc_config));
    BAD_ID(H5Pset_mdc_image_config(id, &image_config));
    BAD(H5Pset_mdc_image_config(fapl_id, &image_config));
    BAD(H5Pset_mdc_image_config(fapl_id, NULL));
    BAD_ID(H5Pget_mdc_image_config(id, &image_config));
    BAD(H5Pget_mdc_image_config(fapl_id, NULL));
    BAD(H5Pget_mdc_image_config(fapl_id, &image_config));

    BAD_ID(H5Pset_gc_references(id, 1));
    BAD_ID(H5Pget_gc_references(id, &u1));
    BAD_ID(H5Pset_fclose_degree(id, H5F_CLOSE_WEAK));
    BAD_ID(H5Pget_fclose_degree(id, &degree));
    BAD_ID(H5Pset_meta_block_size(id, 1024));
    BAD_ID(H5Pget_meta_block_size(id, &hs1));
    BAD_ID(H5Pset_sieve_buf_size(id, 1024));
    BAD_ID(H5Pget_sieve_buf_size(id, &sz1));
    BAD_ID(H5Pset_small_data_block_size(id, 1024));
    BAD_ID(H5Pget_small_data_block_size(id, &hs1));

    BAD_ID(H5Pset_libver_bounds(id, H5F_LIBVER_EARLIEST, H5F_LIBVER_LATEST));
    BAD(H5Pset_libver_bounds(fapl_id, (H5F_libver_t)-1, H5F_LIBVER_LATEST));
    BAD(H5Pset_libver_bounds(fapl_id, H5F_LIBVER_EARLIEST, H5F_LIBVER_NBOUNDS));
    BAD(H5Pset_libver_bounds(fapl_id, H5F_LIBVER_LATEST, H5F_LIBVER_EARLIEST));
    BAD_ID(H5Pget_libver_bounds(id, &low, &high));

    BAD_ID(H5Pset_elink_file_cache_size(id, 4));
    BAD_ID(H5Pget_elink_file_cache_size(id, &u1));

    BAD_ID(H5Pset_file_image(id, image, sizeof(image)));
    BAD(H5Pset_file_image(fapl_id, NULL, sizeof(image)));
    BAD(H5Pset_file_image(fapl_id, image, 0));
    BAD_ID(H5Pget_file_image(id, &buf, &sz1));
    BAD_ID(H5Pset_file_image_callbacks(id, &callbacks));
    BAD(H5Pset_file_image_callbacks(fapl_id, NULL));
    BAD_ID(H5Pget_file_image_callbacks(id, &callbacks));
    BAD(H5Pget_file_image_callbacks(fapl_id, NULL));

    BAD_ID(H5Pset_metadata_read_attempts(id, 2));
    BAD(H5Pset_metadata_read_attempts(fapl_id, 0));
    BAD_ID(H5Pget_metadata_read_attempts(id, &u1));
    BAD_ID(H5Pset_object_flush_cb(id, flush_cb, NULL));
    BAD(H5Pset_object_flush_cb(fapl_id, NULL, &u1));
    BAD_ID(H5Pget_object_flush_cb(id, &flush_func, &udata));

    BAD_ID(H5Pset_mdc_log_options(id, true, "log.txt", false));
    BAD(H5Pset_mdc_log_options(H5P_DEFAULT, true, "log.txt", false));
    BAD(H5Pset_mdc_log_options(fapl_id, true, NULL, false));
    BAD_ID(H5Pget_mdc_log_options(id, &hb1, str, &sz1, &hb2));

    BAD_ID(H5Pset_evict_on_close(id, true));
    BAD_ID(H5Pget_evict_on_close(id, &hb1));
    BAD_ID(H5Pset_file_locking(id, true, true));
    BAD_ID(H5Pget_file_locking(id, &hb1, &hb2));

    BAD_ID(H5Pset_page_buffer_size(id, 4096, 0, 0));
    BAD(H5Pset_page_buffer_size(fapl_id, 4096, 101, 0));
    BAD(H5Pset_page_buffer_size(fapl_id, 4096, 0, 101));
    BAD(H5Pset_page_buffer_size(fapl_id, 4096, 60, 60));
    BAD_ID(H5Pget_page_buffer_size(id, &sz1, &u1, &u2));

    BAD_ID(H5Pset_vol(id, H5VL_NATIVE, NULL));
    BAD(H5Pset_vol(fapl_id, H5I_INVALID_HID, NULL));
    BAD_ID(H5Pget_vol_id(id, &vol_id));
    BAD_ID(H5Pget_vol_info(id, &vol_info));
    BAD_ID(H5Pget_vol_cap_flags(id, &flags));

    BAD_ID(H5Pset_relax_file_integrity_checks(id, H5F_RFIC_ALL));
    BAD(H5Pset_relax_file_integrity_checks(H5P_DEFAULT, H5F_RFIC_ALL));
    BAD(H5Pset_relax_file_integrity_checks(fapl_id, ~(uint64_t)0));
    BAD_ID(H5Pget_relax_file_integrity_checks(id, &flags));

#ifdef H5_HAVE_PARALLEL
    BAD_ID(H5Pset_coll_metadata_write(id, true));
    BAD_ID(H5Pget_coll_metadata_write(id, &b1));
    BAD_ID(H5Pset_all_coll_metadata_ops(id, true));
    BAD_ID(H5Pget_all_coll_metadata_ops(id, &b2));
#else
    (void)b1;
    (void)b2;
#endif

    /* Drivers */
    {
        hbool_t                     backing   = false;
        hid_t                       memb_fapl = H5I_INVALID_HID;
        H5FD_mem_t                  memb_map[H5FD_MEM_NTYPES];
        hid_t                       memb_fapls[H5FD_MEM_NTYPES];
        char                       *memb_names[H5FD_MEM_NTYPES];
        haddr_t                     memb_addrs[H5FD_MEM_NTYPES];
        H5FD_splitter_vfd_config_t *splitter_config = NULL;
        H5FD_onion_fapl_info_t      onion_info;
        uint64_t                    revisions = 0;

        memset(&onion_info, 0, sizeof(onion_info));

        BAD_ID(H5Pset_fapl_core(id, 1024, false));
        BAD(H5Pget_fapl_core(H5I_INVALID_HID, &sz1, &backing));
        BAD(H5Pget_fapl_core(wrong_g, &sz1, &backing));
        BAD(H5Pget_fapl_core(fapl_id, &sz1, &backing));
        BAD_ID(H5Pset_core_write_tracking(id, true, 512));
        BAD(H5Pset_core_write_tracking(H5P_DEFAULT, true, 512));
        BAD(H5Pset_core_write_tracking(fapl_id, true, 0));
        BAD_ID(H5Pget_core_write_tracking(id, &hb1, &sz1));

        BAD_ID(H5Pset_fapl_family(id, 1024, H5P_DEFAULT));
        BAD(H5Pset_fapl_family(fapl_id, 1024, wrong_g));
        BAD(H5Pset_fapl_family(fapl_id, 1024, H5I_INVALID_HID));
        BAD_ID(H5Pget_fapl_family(id, &hs1, &memb_fapl));
        BAD(H5Pget_fapl_family(fapl_id, &hs1, &memb_fapl));

        BAD_ID(H5Pset_fapl_multi(id, NULL, NULL, NULL, NULL, true));
        BAD_ID(H5Pget_fapl_multi(id, memb_map, memb_fapls, memb_names, memb_addrs, &hb1));
        BAD(H5Pget_fapl_multi(fapl_id, memb_map, memb_fapls, memb_names, memb_addrs, &hb1));
        BAD_ID(H5Pset_fapl_split(id, "-m.h5", H5P_DEFAULT, "-r.h5", H5P_DEFAULT));

        splitter_config = (H5FD_splitter_vfd_config_t *)calloc(1, sizeof(H5FD_splitter_vfd_config_t));
        if (splitter_config) {
            BAD_ID(H5Pget_fapl_splitter(id, splitter_config));
            BAD(H5Pget_fapl_splitter(fapl_id, NULL));
            BAD(H5Pget_fapl_splitter(fapl_id, splitter_config));
            splitter_config->magic          = H5FD_SPLITTER_MAGIC;
            splitter_config->version        = H5FD_CURR_SPLITTER_VFD_CONFIG_VERSION;
            splitter_config->rw_fapl_id     = H5P_DEFAULT;
            splitter_config->wo_fapl_id     = H5P_DEFAULT;
            splitter_config->ignore_wo_errs = false;
            BAD(H5Pget_fapl_splitter(fapl_id, splitter_config));
            BAD_ID(H5Pset_fapl_splitter(id, splitter_config));
            BAD(H5Pset_fapl_splitter(fapl_id, NULL));
            splitter_config->wo_fapl_id = wrong_g;
            BAD(H5Pset_fapl_splitter(fapl_id, splitter_config));
            splitter_config->wo_fapl_id = H5P_DEFAULT;
            splitter_config->version    = H5FD_CURR_SPLITTER_VFD_CONFIG_VERSION + 1;
            BAD(H5Pset_fapl_splitter(fapl_id, splitter_config));
            splitter_config->version = H5FD_CURR_SPLITTER_VFD_CONFIG_VERSION;
            splitter_config->magic   = 0;
            BAD(H5Pset_fapl_splitter(fapl_id, splitter_config));
            free(splitter_config);
        }

        BAD_ID(H5Pset_fapl_onion(id, &onion_info));
        BAD(H5Pset_fapl_onion(fapl_id, NULL));
        BAD(H5Pset_fapl_onion(fapl_id, &onion_info));
        BAD_ID(H5Pget_fapl_onion(id, &onion_info));
        BAD(H5Pget_fapl_onion(fapl_id, NULL));
        BAD(H5Pget_fapl_onion(fapl_id, &onion_info));
        BAD(H5FDonion_get_revision_count(NULL, fapl_id, &revisions));
        BAD(H5FDonion_get_revision_count("", fapl_id, &revisions));
        BAD(H5FDonion_get_revision_count("plist_args_no_such_file.h5", fapl_id, NULL));
        BAD(H5FDonion_get_revision_count("plist_args_no_such_file.h5", wrong_g, &revisions));

        BAD_ID(H5Pset_fapl_sec2(id));
        BAD_ID(H5Pset_fapl_stdio(id));
        BAD_ID(H5Pset_fapl_log(id, NULL, 0, 0));
#ifdef H5_HAVE_DIRECT
        BAD_ID(H5Pset_fapl_direct(id, 0, 0, 0));
#endif
    }

    H5Pclose(fapl_id);
    H5Pclose(wrong_g);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_fcpl
 *
 * Purpose:     File creation property lists
 *-------------------------------------------------------------------------
 */
static void
test_fcpl(void)
{
    hid_t                 fcpl_id = H5I_INVALID_HID;
    hsize_t               hs1     = 0;
    size_t                sz1 = 0, sz2 = 0;
    unsigned              u1 = 0, u2 = 0;
    hbool_t               hb1      = false;
    H5F_fspace_strategy_t strategy = H5F_FSPACE_STRATEGY_FSM_AGGR;

    START("file creation property list functions");

    fcpl_id = H5Pcreate(H5P_FILE_CREATE);
    wrong_g = H5Pcreate(H5P_DATASET_CREATE);

    BAD_ID(H5Pset_userblock(id, 512));
    BAD(H5Pset_userblock(fcpl_id, 100));
    BAD(H5Pset_userblock(fcpl_id, 768));
    BAD_ID(H5Pget_userblock(id, &hs1));

    BAD_ID(H5Pset_sizes(id, 8, 8));
    BAD(H5Pset_sizes(fcpl_id, 3, 8));
    BAD(H5Pset_sizes(fcpl_id, 8, 3));
    BAD_ID(H5Pget_sizes(id, &sz1, &sz2));

    BAD_ID(H5Pset_sym_k(id, 16, 4));
    BAD_ID(H5Pget_sym_k(id, &u1, &u2));
    BAD_ID(H5Pset_istore_k(id, 32));
    BAD(H5Pset_istore_k(fcpl_id, 0));
    BAD_ID(H5Pget_istore_k(id, &u1));

    BAD_ID(H5Pset_shared_mesg_nindexes(id, 1));
    BAD(H5Pset_shared_mesg_nindexes(fcpl_id, H5O_SHMESG_MAX_NINDEXES + 1));
    BAD_ID(H5Pget_shared_mesg_nindexes(id, &u1));
    BAD_ID(H5Pset_shared_mesg_index(id, 0, H5O_SHMESG_DTYPE_FLAG, 16));
    BAD(H5Pset_shared_mesg_index(fcpl_id, 0, H5O_SHMESG_ALL_FLAG + 1, 16));
    BAD(H5Pset_shared_mesg_index(fcpl_id, 0, H5O_SHMESG_DTYPE_FLAG, 16));
    BAD_ID(H5Pget_shared_mesg_index(id, 0, &u1, &u2));
    BAD(H5Pget_shared_mesg_index(fcpl_id, 0, &u1, &u2));
    BAD_ID(H5Pset_shared_mesg_phase_change(id, 50, 40));
    BAD(H5Pset_shared_mesg_phase_change(fcpl_id, 40, 50));
    BAD(H5Pset_shared_mesg_phase_change(fcpl_id, H5O_SHMESG_MAX_LIST_SIZE + 1, 40));
    BAD_ID(H5Pget_shared_mesg_phase_change(id, &u1, &u2));

    BAD_ID(H5Pset_file_space_strategy(id, H5F_FSPACE_STRATEGY_PAGE, false, 1));
    BAD(H5Pset_file_space_strategy(fcpl_id, H5F_FSPACE_STRATEGY_NTYPES, false, 1));
    BAD_ID(H5Pget_file_space_strategy(id, &strategy, &hb1, &hs1));
    BAD_ID(H5Pset_file_space_page_size(id, 4096));
    BAD(H5Pset_file_space_page_size(fcpl_id, 1));
    BAD_ID(H5Pget_file_space_page_size(id, &hs1));

    H5Pclose(fcpl_id);
    H5Pclose(wrong_g);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_dcpl
 *
 * Purpose:     Dataset creation and object creation property lists
 *-------------------------------------------------------------------------
 */
static void
test_dcpl(void)
{
    hid_t            dcpl_id  = H5I_INVALID_HID;
    hid_t            space_id = H5I_INVALID_HID;
    hsize_t          dims[1]  = {4};
    hsize_t          chunk[H5S_MAX_RANK + 1];
    hsize_t          hs1 = 0;
    size_t           sz1 = 0;
    unsigned         u1 = 0, u2 = 0;
    int              fill   = 0;
    off_t            offset = 0;
    char             name[32];
    unsigned         cd_values[4] = {0, 0, 0, 0};
    size_t           big_nelmts   = 300;
    size_t           nelmts       = 4;
    H5Z_filter_t     filter       = H5Z_FILTER_NONE;
    H5D_fill_value_t fill_status  = H5D_FILL_VALUE_ERROR;
    H5D_alloc_time_t alloc_time   = H5D_ALLOC_TIME_DEFAULT;
    H5D_fill_time_t  fill_time    = H5D_FILL_TIME_ERROR;
    hbool_t          hb1          = false;

    START("dataset and object creation property list functions");

    dcpl_id  = H5Pcreate(H5P_DATASET_CREATE);
    wrong_g  = H5Pcreate(H5P_FILE_ACCESS);
    space_id = H5Screate_simple(1, dims, NULL);
    for (size_t i = 0; i < NELMTS(chunk); i++)
        chunk[i] = 1;

    BAD_ID(H5Pset_layout(id, H5D_CHUNKED));
    BAD(H5Pset_layout(dcpl_id, (H5D_layout_t)-1));
    BAD(H5Pset_layout(dcpl_id, H5D_NLAYOUTS));
    BAD_ID(H5Pget_layout(id));

    BAD_ID(H5Pset_chunk(id, 1, chunk));
    BAD(H5Pset_chunk(dcpl_id, 0, chunk));
    BAD(H5Pset_chunk(dcpl_id, H5S_MAX_RANK + 1, chunk));
    BAD(H5Pset_chunk(dcpl_id, 1, NULL));
    chunk[0] = 0;
    BAD(H5Pset_chunk(dcpl_id, 1, chunk));
    chunk[0] = 1;
    BAD_ID(H5Pget_chunk(id, 1, chunk));
    BAD(H5Pget_chunk(dcpl_id, 1, chunk));
    BAD_ID(H5Pset_chunk_opts(id, 0));
    BAD(H5Pset_chunk_opts(dcpl_id, 0));
    BAD(H5Pset_chunk_opts(dcpl_id, 0x100));
    BAD_ID(H5Pget_chunk_opts(id, &u1));
    BAD(H5Pget_chunk_opts(dcpl_id, &u1));

    BAD_ID(H5Pset_virtual(id, space_id, "file.h5", "dset", space_id));
    BAD(H5Pset_virtual(dcpl_id, space_id, NULL, "dset", space_id));
    BAD(H5Pset_virtual(dcpl_id, space_id, "file.h5", NULL, space_id));
    BAD(H5Pset_virtual(dcpl_id, H5I_INVALID_HID, "file.h5", "dset", space_id));
    BAD(H5Pset_virtual(dcpl_id, space_id, "file.h5", "dset", H5I_INVALID_HID));
    BAD_ID(H5Pget_virtual_count(id, &sz1));
    BAD(H5Pget_virtual_count(dcpl_id, &sz1));
    BAD_ID(H5Pget_virtual_vspace(id, 0));
    BAD(H5Pget_virtual_vspace(dcpl_id, 0));
    BAD_ID(H5Pget_virtual_srcspace(id, 0));
    BAD(H5Pget_virtual_srcspace(dcpl_id, 0));
    BAD_ID(H5Pget_virtual_filename(id, 0, name, sizeof(name)));
    BAD(H5Pget_virtual_filename(dcpl_id, 0, name, sizeof(name)));
    BAD_ID(H5Pget_virtual_dsetname(id, 0, name, sizeof(name)));
    BAD(H5Pget_virtual_dsetname(dcpl_id, 0, name, sizeof(name)));

    BAD_ID(H5Pset_external(id, "ext.data", 0, 100));
    BAD(H5Pset_external(dcpl_id, NULL, 0, 100));
    BAD(H5Pset_external(dcpl_id, "", 0, 100));
    BAD(H5Pset_external(dcpl_id, "ext.data", (off_t)-1, 100));
    BAD_ID(H5Pget_external_count(id));
    BAD_ID(H5Pget_external(id, 0, sizeof(name), name, &offset, &hs1));
    BAD(H5Pget_external(dcpl_id, 0, sizeof(name), name, &offset, &hs1));

    BAD_ID(H5Pset_shuffle(id));
    BAD_ID(H5Pset_nbit(id));
    BAD_ID(H5Pset_scaleoffset(id, H5Z_SO_INT, 0));
    BAD(H5Pset_scaleoffset(dcpl_id, H5Z_SO_INT, -2));
    BAD(H5Pset_scaleoffset(dcpl_id, (H5Z_SO_scale_type_t)7, 0));
    BAD_ID(H5Pset_szip(id, H5_SZIP_NN_OPTION_MASK, 8));
    BAD(H5Pset_szip(dcpl_id, H5_SZIP_NN_OPTION_MASK, 7));
    BAD(H5Pset_szip(dcpl_id, H5_SZIP_NN_OPTION_MASK, 0));
    BAD(H5Pset_szip(dcpl_id, H5_SZIP_NN_OPTION_MASK, H5_SZIP_MAX_PIXELS_PER_BLOCK + 2));

    BAD_ID(H5Pset_fill_value(id, H5T_NATIVE_INT, &fill));
    BAD(H5Pset_fill_value(dcpl_id, H5I_INVALID_HID, &fill));
    BAD_ID(H5Pget_fill_value(id, H5T_NATIVE_INT, &fill));
    BAD(H5Pget_fill_value(dcpl_id, H5I_INVALID_HID, &fill));
    BAD(H5Pget_fill_value(dcpl_id, H5T_NATIVE_INT, NULL));
    BAD_ID(H5Pfill_value_defined(id, &fill_status));
    BAD_ID(H5Pset_alloc_time(id, H5D_ALLOC_TIME_EARLY));
    BAD(H5Pset_alloc_time(dcpl_id, (H5D_alloc_time_t)-2));
    BAD(H5Pset_alloc_time(dcpl_id, (H5D_alloc_time_t)7));
    BAD_ID(H5Pget_alloc_time(id, &alloc_time));
    BAD_ID(H5Pset_fill_time(id, H5D_FILL_TIME_NEVER));
    BAD(H5Pset_fill_time(dcpl_id, (H5D_fill_time_t)-2));
    BAD(H5Pset_fill_time(dcpl_id, (H5D_fill_time_t)7));
    BAD_ID(H5Pget_fill_time(id, &fill_time));
    BAD_ID(H5Pset_dset_no_attrs_hint(id, true));
    BAD_ID(H5Pget_dset_no_attrs_hint(id, &hb1));
    BAD(H5Pget_dset_no_attrs_hint(dcpl_id, NULL));

    /* Object creation properties */
    BAD_ID(H5Pset_attr_phase_change(id, 8, 6));
    BAD(H5Pset_attr_phase_change(dcpl_id, 6, 8));
    BAD(H5Pset_attr_phase_change(dcpl_id, 70000, 6));
    BAD(H5Pset_attr_phase_change(dcpl_id, 70001, 70000));
    BAD_ID(H5Pget_attr_phase_change(id, &u1, &u2));
    BAD_ID(H5Pset_attr_creation_order(id, H5P_CRT_ORDER_TRACKED));
    BAD(H5Pset_attr_creation_order(dcpl_id, H5P_CRT_ORDER_INDEXED));
    BAD_ID(H5Pget_attr_creation_order(id, &u1));
    BAD_ID(H5Pset_obj_track_times(id, true));
    BAD_ID(H5Pget_obj_track_times(id, &hb1));

    BAD_ID(H5Pset_filter(id, H5Z_FILTER_SHUFFLE, 0, 0, NULL));
    BAD(H5Pset_filter(dcpl_id, -1, 0, 0, NULL));
    BAD(H5Pset_filter(dcpl_id, H5Z_FILTER_MAX + 1, 0, 0, NULL));
    BAD(H5Pset_filter(dcpl_id, H5Z_FILTER_SHUFFLE, 0x8000, 0, NULL));
    BAD(H5Pset_filter(dcpl_id, H5Z_FILTER_SHUFFLE, 0, 2, NULL));
    BAD_ID(H5Pmodify_filter(id, H5Z_FILTER_SHUFFLE, 0, 0, NULL));
    BAD(H5Pmodify_filter(dcpl_id, -1, 0, 0, NULL));
    BAD(H5Pmodify_filter(dcpl_id, H5Z_FILTER_MAX + 1, 0, 0, NULL));
    BAD(H5Pmodify_filter(dcpl_id, H5Z_FILTER_SHUFFLE, 0x8000, 0, NULL));
    BAD(H5Pmodify_filter(dcpl_id, H5Z_FILTER_SHUFFLE, 0, 2, NULL));
    BAD(H5Pmodify_filter(dcpl_id, H5Z_FILTER_SHUFFLE, 0, 0, NULL));
    BAD_ID(H5Pget_nfilters(id));
    BAD_ID(H5Pget_filter2(id, 0, &u1, &nelmts, cd_values, sizeof(name), name, &u2));
    BAD(H5Pget_filter2(dcpl_id, 0, &u1, &big_nelmts, cd_values, sizeof(name), name, &u2));
    BAD(H5Pget_filter2(dcpl_id, 0, &u1, &nelmts, NULL, sizeof(name), name, &u2));
    BAD(H5Pget_filter2(dcpl_id, 0, &u1, &nelmts, cd_values, sizeof(name), name, &u2));
    BAD_ID(H5Pget_filter_by_id2(id, H5Z_FILTER_SHUFFLE, &u1, &nelmts, cd_values, sizeof(name), name, &u2));
    BAD(H5Pget_filter_by_id2(dcpl_id, H5Z_FILTER_SHUFFLE, &u1, &big_nelmts, cd_values, sizeof(name), name,
                             &u2));
    BAD(H5Pget_filter_by_id2(dcpl_id, H5Z_FILTER_SHUFFLE, &u1, &nelmts, NULL, sizeof(name), name, &u2));
    BAD(H5Pget_filter_by_id2(dcpl_id, H5Z_FILTER_SHUFFLE, &u1, &nelmts, cd_values, sizeof(name), name, &u2));
    BAD_ID(H5Pall_filters_avail(id));
    BAD_ID(H5Premove_filter(id, H5Z_FILTER_ALL));
    BAD_ID(H5Pset_deflate(id, 6));
    BAD(H5Pset_deflate(dcpl_id, 10));
    BAD_ID(H5Pset_fletcher32(id));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    BAD_ID(H5Pget_filter1(id, 0, &u1, &nelmts, cd_values, sizeof(name), name));
    BAD(H5Pget_filter1(dcpl_id, 0, &u1, &big_nelmts, cd_values, sizeof(name), name));
    BAD(H5Pget_filter1(dcpl_id, 0, &u1, &nelmts, NULL, sizeof(name), name));
    BAD(H5Pget_filter1(dcpl_id, 0, &u1, &nelmts, cd_values, sizeof(name), name));
    BAD_ID(H5Pget_filter_by_id1(id, H5Z_FILTER_SHUFFLE, &u1, &nelmts, cd_values, sizeof(name), name));
    BAD(H5Pget_filter_by_id1(dcpl_id, H5Z_FILTER_SHUFFLE, &u1, &big_nelmts, cd_values, sizeof(name), name));
    BAD(H5Pget_filter_by_id1(dcpl_id, H5Z_FILTER_SHUFFLE, &u1, &nelmts, NULL, sizeof(name), name));
    BAD(H5Pget_filter_by_id1(dcpl_id, H5Z_FILTER_SHUFFLE, &u1, &nelmts, cd_values, sizeof(name), name));
#endif

    (void)filter;

    H5Sclose(space_id);
    H5Pclose(dcpl_id);
    H5Pclose(wrong_g);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_dapl_dxpl
 *
 * Purpose:     Dataset access and dataset transfer property lists
 *-------------------------------------------------------------------------
 */
static void
test_dapl_dxpl(void)
{
    hid_t                   dapl_id     = H5I_INVALID_HID;
    hid_t                   dxpl_id     = H5I_INVALID_HID;
    hid_t                   space_id    = H5I_INVALID_HID;
    hsize_t                 dims[1]     = {4};
    hsize_t                 start[1]    = {0};
    hsize_t                 count[1]    = {1};
    hsize_t                 boundary[1] = {2};
    hsize_t                 hs1         = 0;
    size_t                  sz1 = 0, sz2 = 0;
    double                  d1 = 0, d2 = 0, d3 = 0;
    char                    str[32];
    hbool_t                 hb1 = false;
    unsigned                u1  = 0;
    uint32_t                u32 = 0;
    void                   *p1 = NULL, *p2 = NULL;
    H5D_vds_view_t          view        = H5D_VDS_ERROR;
    H5D_append_cb_t         append_func = NULL;
    H5T_conv_except_func_t  conv_func   = NULL;
    H5MM_allocate_t         alloc_func  = NULL;
    H5MM_free_t             free_func   = NULL;
    H5D_selection_io_mode_t sel_mode    = H5D_SELECTION_IO_MODE_DEFAULT;
    H5Z_EDC_t               edc         = H5Z_ERROR_EDC;

    START("dataset access and transfer property list functions");

    dapl_id  = H5Pcreate(H5P_DATASET_ACCESS);
    dxpl_id  = H5Pcreate(H5P_DATASET_XFER);
    wrong_g  = H5Pcreate(H5P_FILE_ACCESS);
    space_id = H5Screate_simple(1, dims, NULL);

    /* Dataset access */
    BAD_ID(H5Pset_chunk_cache(id, 521, 1024, 0.5));
    BAD(H5Pset_chunk_cache(dapl_id, 521, 1024, 1.5));
    BAD_ID(H5Pget_chunk_cache(id, &sz1, &sz2, &d1));
    BAD_ID(H5Pset_virtual_view(id, H5D_VDS_FIRST_MISSING));
    BAD(H5Pset_virtual_view(dapl_id, (H5D_vds_view_t)7));
    BAD_ID(H5Pget_virtual_view(id, &view));
    BAD_ID(H5Pset_virtual_printf_gap(id, 1));
    BAD(H5Pset_virtual_printf_gap(dapl_id, HSIZE_UNDEF));
    BAD_ID(H5Pget_virtual_printf_gap(id, &hs1));
    BAD_ID(H5Pset_append_flush(id, 1, boundary, append_cb, NULL));
    BAD(H5Pset_append_flush(dapl_id, 0, boundary, append_cb, NULL));
    BAD(H5Pset_append_flush(dapl_id, H5S_MAX_RANK + 1, boundary, append_cb, NULL));
    BAD(H5Pset_append_flush(dapl_id, 1, NULL, append_cb, NULL));
    BAD(H5Pset_append_flush(dapl_id, 1, boundary, NULL, &u1));
    BAD_ID(H5Pget_append_flush(id, 1, boundary, &append_func, &p1));
    BAD_ID(H5Pset_efile_prefix(id, "prefix"));
    BAD_ID(H5Pget_efile_prefix(id, str, sizeof(str)));
    BAD_ID(H5Pset_virtual_prefix(id, "prefix"));
    BAD_ID(H5Pget_virtual_prefix(id, str, sizeof(str)));
    BAD_ID(H5Pset_virtual_spatial_tree(id, true));
    BAD_ID(H5Pget_virtual_spatial_tree(id, &hb1));
    BAD(H5Pget_virtual_spatial_tree(dapl_id, NULL));

    /* Dataset transfer */
    BAD_ID(H5Pset_data_transform(id, "x+1"));
    BAD(H5Pset_data_transform(dxpl_id, NULL));
    BAD(H5Pset_data_transform(dxpl_id, "x+"));
    BAD_ID(H5Pget_data_transform(id, str, sizeof(str)));
    BAD(H5Pget_data_transform(dxpl_id, str, sizeof(str)));
    BAD_ID(H5Pset_buffer(id, 1024, NULL, NULL));
    BAD(H5Pset_buffer(dxpl_id, 0, NULL, NULL));
    BAD_ZERO(H5Pget_buffer(H5I_INVALID_HID, &p1, &p2));
    BAD_ZERO(H5Pget_buffer(wrong_g, &p1, &p2));
    BAD_ID(H5Pset_preserve(id, true));
    BAD_ID(H5Pget_preserve(id));
    BAD_ID(H5Pset_edc_check(id, H5Z_ENABLE_EDC));
    BAD(H5Pset_edc_check(dxpl_id, H5Z_NO_EDC));
    BAD_ID(H5Pget_edc_check(id));
    (void)edc;
    BAD_ID(H5Pset_filter_callback(id, filter_cb, NULL));
    BAD_ID(H5Pset_type_conv_cb(id, conv_cb, NULL));
    BAD_ID(H5Pget_type_conv_cb(id, &conv_func, &p1));
    BAD_ID(H5Pset_btree_ratios(id, 0.1, 0.5, 0.9));
    BAD(H5Pset_btree_ratios(dxpl_id, -0.1, 0.5, 0.9));
    BAD(H5Pset_btree_ratios(dxpl_id, 0.1, 1.5, 0.9));
    BAD(H5Pset_btree_ratios(dxpl_id, 0.1, 0.5, 1.9));
    BAD_ID(H5Pget_btree_ratios(id, &d1, &d2, &d3));
    BAD_ID(H5Pset_vlen_mem_manager(id, NULL, NULL, NULL, NULL));
    BAD_ID(H5Pget_vlen_mem_manager(id, &alloc_func, &p1, &free_func, &p2));
    BAD_ID(H5Pset_hyper_vector_size(id, 16));
    BAD(H5Pset_hyper_vector_size(dxpl_id, 0));
    BAD_ID(H5Pget_hyper_vector_size(id, &sz1));
    BAD_ID(H5Pset_dataset_io_hyperslab_selection(id, 1, H5S_SELECT_SET, start, NULL, count, NULL));
    BAD(H5Pset_dataset_io_hyperslab_selection(dxpl_id, 0, H5S_SELECT_SET, start, NULL, count, NULL));
    BAD(H5Pset_dataset_io_hyperslab_selection(dxpl_id, H5S_MAX_RANK + 1, H5S_SELECT_SET, start, NULL, count,
                                              NULL));
    BAD(H5Pset_dataset_io_hyperslab_selection(dxpl_id, 1, H5S_SELECT_NOOP, start, NULL, count, NULL));
    BAD(H5Pset_dataset_io_hyperslab_selection(dxpl_id, 1, H5S_SELECT_SET, NULL, NULL, count, NULL));
    BAD(H5Pset_dataset_io_hyperslab_selection(dxpl_id, 1, H5S_SELECT_SET, start, NULL, NULL, NULL));
    BAD_ID(H5Pset_selection_io(id, H5D_SELECTION_IO_MODE_ON));
    BAD(H5Pset_selection_io(H5P_DEFAULT, H5D_SELECTION_IO_MODE_ON));
    BAD_ID(H5Pget_selection_io(id, &sel_mode));
    BAD_ID(H5Pget_no_selection_io_cause(id, &u32));
    BAD_ID(H5Pget_actual_selection_io_mode(id, &u32));
    BAD_ID(H5Pset_modify_write_buf(id, true));
    BAD(H5Pset_modify_write_buf(H5P_DEFAULT, true));
    BAD_ID(H5Pget_modify_write_buf(id, &hb1));

    H5Sclose(space_id);
    H5Pclose(dapl_id);
    H5Pclose(dxpl_id);
    H5Pclose(wrong_g);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_group_link_copy
 *
 * Purpose:     Group creation, link creation, link access, object copy,
 *              string creation and datatype and attribute property lists
 *-------------------------------------------------------------------------
 */
static void
test_group_link_copy(void)
{
    hid_t                gcpl_id       = H5I_INVALID_HID;
    hid_t                lapl_id       = H5I_INVALID_HID;
    hid_t                lcpl_id       = H5I_INVALID_HID;
    hid_t                ocpypl_id     = H5I_INVALID_HID;
    hid_t                file_wrong_id = H5I_INVALID_HID;
    size_t               sz1           = 0;
    unsigned             u1 = 0, u2 = 0;
    char                 str[32];
    H5T_cset_t           cset       = H5T_CSET_ERROR;
    H5L_elink_traverse_t elink_func = NULL;
    H5O_mcdt_search_cb_t mcdt_func  = NULL;
    void                *p1         = NULL;

    START("group, link and object copy property list functions");

    gcpl_id       = H5Pcreate(H5P_GROUP_CREATE);
    lapl_id       = H5Pcreate(H5P_LINK_ACCESS);
    lcpl_id       = H5Pcreate(H5P_LINK_CREATE);
    ocpypl_id     = H5Pcreate(H5P_OBJECT_COPY);
    file_wrong_id = H5Pcreate(H5P_FILE_ACCESS);
    wrong_g       = file_wrong_id;

    /* Group creation */
    BAD_ID(H5Pset_local_heap_size_hint(id, 64));
    BAD_ID(H5Pget_local_heap_size_hint(id, &sz1));
    BAD_ID(H5Pset_link_phase_change(id, 8, 6));
    BAD(H5Pset_link_phase_change(gcpl_id, 6, 8));
    BAD(H5Pset_link_phase_change(gcpl_id, 70000, 6));
    BAD(H5Pset_link_phase_change(gcpl_id, 70001, 70000));
    BAD_ID(H5Pget_link_phase_change(id, &u1, &u2));
    BAD_ID(H5Pset_est_link_info(id, 4, 8));
    BAD(H5Pset_est_link_info(gcpl_id, 70000, 8));
    BAD(H5Pset_est_link_info(gcpl_id, 4, 70000));
    BAD_ID(H5Pget_est_link_info(id, &u1, &u2));
    BAD_ID(H5Pset_link_creation_order(id, H5P_CRT_ORDER_TRACKED));
    BAD(H5Pset_link_creation_order(gcpl_id, H5P_CRT_ORDER_INDEXED));
    BAD_ID(H5Pget_link_creation_order(id, &u1));

    /* Link access */
    BAD_ID(H5Pset_nlinks(id, 4));
    BAD(H5Pset_nlinks(lapl_id, 0));
    BAD_ID(H5Pget_nlinks(id, &sz1));
    BAD(H5Pget_nlinks(lapl_id, NULL));
    BAD_ID(H5Pset_elink_prefix(id, "prefix"));
    BAD_ID(H5Pget_elink_prefix(id, str, sizeof(str)));
    BAD_ID(H5Pset_elink_fapl(id, H5P_DEFAULT));
    BAD(H5Pset_elink_fapl(lapl_id, lcpl_id));
    BAD_ID(H5Pget_elink_fapl(id));
    BAD_ID(H5Pset_elink_acc_flags(id, H5F_ACC_RDONLY));
    BAD(H5Pset_elink_acc_flags(lapl_id, H5F_ACC_TRUNC));
    BAD_ID(H5Pget_elink_acc_flags(id, &u1));
    BAD_ID(H5Pset_elink_cb(id, elink_cb, NULL));
    BAD(H5Pset_elink_cb(lapl_id, NULL, &u1));
    BAD_ID(H5Pget_elink_cb(id, &elink_func, &p1));

    /* Link creation and string creation */
    BAD_ID(H5Pset_create_intermediate_group(id, 1));
    BAD_ID(H5Pget_create_intermediate_group(id, &u1));
    BAD_ID(H5Pset_char_encoding(id, H5T_CSET_UTF8));
    BAD(H5Pset_char_encoding(lcpl_id, H5T_CSET_ERROR));
    BAD(H5Pset_char_encoding(lcpl_id, H5T_NCSET));
    BAD_ID(H5Pget_char_encoding(id, &cset));

    /* Object copy */
    BAD_ID(H5Pset_copy_object(id, H5O_COPY_SHALLOW_HIERARCHY_FLAG));
    BAD(H5Pset_copy_object(ocpypl_id, ~(unsigned)H5O_COPY_ALL));
    BAD_ID(H5Pget_copy_object(id, &u1));
    BAD_ID(H5Padd_merge_committed_dtype_path(id, "/types"));
    BAD(H5Padd_merge_committed_dtype_path(ocpypl_id, NULL));
    BAD(H5Padd_merge_committed_dtype_path(ocpypl_id, ""));
    BAD_ID(H5Pfree_merge_committed_dtype_paths(id));
    BAD_ID(H5Pset_mcdt_search_cb(id, mcdt_cb, NULL));
    BAD(H5Pset_mcdt_search_cb(ocpypl_id, NULL, &u1));
    BAD_ID(H5Pget_mcdt_search_cb(id, &mcdt_func, &p1));

    H5Pclose(gcpl_id);
    H5Pclose(lapl_id);
    H5Pclose(lcpl_id);
    H5Pclose(ocpypl_id);
    H5Pclose(file_wrong_id);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_generic
 *
 * Purpose:     Generic property list and property list class functions
 *-------------------------------------------------------------------------
 */
static void
test_generic(void)
{
    hid_t  plist_id = H5I_INVALID_HID;
    hid_t  class_id = H5I_INVALID_HID;
    hid_t  space_id = H5I_INVALID_HID;
    size_t sz1      = 0;
    int    value    = 0;
    int    idx      = 0;
    char   buf[64];

    START("generic property list functions");

    plist_id = H5Pcreate(H5P_FILE_ACCESS);
    space_id = H5Screate(H5S_SCALAR);
    class_id = H5Pcreate_class(H5P_ROOT, "plist_args class", NULL, NULL, NULL, NULL, NULL, NULL);

    /* A dataspace is neither a property list nor a property list class */
    wrong_g = space_id;

    BAD_ID(H5Pcopy(id));
    BAD_ID(H5Pcreate(id));
    BAD(H5Pcreate(plist_id));
    BAD_ID(H5Pclose(id));
    BAD_ID(H5Pclose_class(id));
    BAD(H5Pclose_class(plist_id));

    BAD_ID(H5Pcreate_class(id, "name", NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pcreate_class(H5P_ROOT, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pcreate_class(H5P_ROOT, "", NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pcreate_class(H5P_ROOT, "name", NULL, &value, NULL, NULL, NULL, NULL));

    BAD_ID(H5Pregister2(id, "prop", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pregister2(plist_id, "prop", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pregister2(class_id, NULL, sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pregister2(class_id, "", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pregister2(class_id, "prop", sizeof(int), NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD_ID(H5Pinsert2(id, "prop", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pinsert2(class_id, "prop", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pinsert2(plist_id, NULL, sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pinsert2(plist_id, "", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL));
    BAD(H5Pinsert2(plist_id, "prop", sizeof(int), NULL, NULL, NULL, NULL, NULL, NULL, NULL));

    BAD_ID(H5Pset(id, "prop", &value));
    BAD(H5Pset(plist_id, NULL, &value));
    BAD(H5Pset(plist_id, "", &value));
    BAD(H5Pset(plist_id, "prop", NULL));
    BAD(H5Pset(plist_id, "no such property", &value));
    BAD_ID(H5Pget(id, "prop", &value));
    BAD(H5Pget(plist_id, NULL, &value));
    BAD(H5Pget(plist_id, "", &value));
    BAD(H5Pget(plist_id, "prop", NULL));
    BAD(H5Pget(plist_id, "no such property", &value));
    BAD_ID(H5Pexist(id, "prop"));
    BAD(H5Pexist(plist_id, NULL));
    BAD(H5Pexist(class_id, ""));
    BAD_ID(H5Pget_size(id, "prop", &sz1));
    BAD(H5Pget_size(plist_id, NULL, &sz1));
    BAD(H5Pget_size(plist_id, "", &sz1));
    BAD(H5Pget_size(plist_id, "prop", NULL));
    BAD(H5Pget_size(plist_id, "no such property", &sz1));
    BAD(H5Pget_size(class_id, "no such property", &sz1));
    BAD_ID(H5Pget_nprops(id, &sz1));
    BAD(H5Pget_nprops(plist_id, NULL));
    BAD_ID(H5Premove(id, "prop"));
    BAD(H5Premove(plist_id, NULL));
    BAD(H5Premove(plist_id, ""));
    BAD(H5Premove(plist_id, "no such property"));
    BAD_ID(H5Punregister(id, "prop"));
    BAD(H5Punregister(plist_id, "prop"));
    BAD(H5Punregister(class_id, NULL));
    BAD(H5Punregister(class_id, ""));
    BAD(H5Punregister(class_id, "no such property"));

    BAD_ID(H5Pencode2(id, buf, &sz1, H5P_DEFAULT));
    BAD(H5Pencode2(class_id, buf, &sz1, H5P_DEFAULT));
    BAD(H5Pdecode(NULL));
    BAD_ID(H5Pget_class(id));
    BAD(H5Pget_class(class_id));
    id = H5I_INVALID_HID;
    BAD_PTR(H5Pget_class_name(id));
    BAD_PTR(H5Pget_class_name(plist_id));
    BAD_ID(H5Pget_class_parent(id));
    BAD(H5Pget_class_parent(plist_id));
    BAD_ID(H5Pequal(id, plist_id));
    BAD(H5Pequal(plist_id, class_id));
    BAD_ID(H5Pisa_class(id, H5P_FILE_ACCESS));
    BAD(H5Pisa_class(plist_id, plist_id));
    BAD(H5Pisa_class(class_id, H5P_FILE_ACCESS));
    BAD_ID(H5Piterate(id, &idx, iter_cb, NULL));
    BAD(H5Piterate(plist_id, &idx, NULL, NULL));
    BAD_ID(H5Pcopy_prop(id, plist_id, "prop"));
    BAD_ID(H5Pcopy_prop(plist_id, id, "prop"));
    BAD(H5Pcopy_prop(plist_id, class_id, "prop"));
    BAD(H5Pcopy_prop(plist_id, plist_id, NULL));
    BAD(H5Pcopy_prop(plist_id, plist_id, ""));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        unsigned              u1 = 0, u2 = 0, u3 = 0, u4 = 0;
        hsize_t               hs1      = 0;
        H5F_file_space_type_t strategy = H5F_FILE_SPACE_DEFAULT;
        hid_t                 fcpl_id  = H5Pcreate(H5P_FILE_CREATE);

        BAD_ID(H5Pregister1(id, "prop", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL));
        BAD(H5Pregister1(class_id, NULL, sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL));
        BAD(H5Pregister1(class_id, "", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL, NULL));
        BAD(H5Pregister1(class_id, "prop", sizeof(int), NULL, NULL, NULL, NULL, NULL, NULL, NULL));
        BAD_ID(H5Pinsert1(id, "prop", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL));
        BAD(H5Pinsert1(plist_id, NULL, sizeof(int), &value, NULL, NULL, NULL, NULL, NULL));
        BAD(H5Pinsert1(plist_id, "", sizeof(int), &value, NULL, NULL, NULL, NULL, NULL));
        BAD(H5Pinsert1(plist_id, "prop", sizeof(int), NULL, NULL, NULL, NULL, NULL, NULL));
        BAD_ID(H5Pget_version(id, &u1, &u2, &u3, &u4));
        BAD(H5Pget_version(plist_id, &u1, &u2, &u3, &u4));
        BAD_ID(H5Pencode1(id, buf, &sz1));
        BAD(H5Pencode1(class_id, buf, &sz1));
        BAD_ID(H5Pset_file_space(id, H5F_FILE_SPACE_ALL, 1));
        BAD(H5Pset_file_space(plist_id, H5F_FILE_SPACE_ALL, 1));
        BAD(H5Pset_file_space(fcpl_id, H5F_FILE_SPACE_NTYPES, 1));
        BAD_ID(H5Pget_file_space(id, &strategy, &hs1));
        BAD(H5Pget_file_space(plist_id, &strategy, &hs1));

        H5Pclose(fcpl_id);
    }
#endif

    H5Pclose_class(class_id);
    H5Sclose(space_id);
    H5Pclose(plist_id);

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

    test_fapl();
    test_fcpl();
    test_dcpl();
    test_dapl_dxpl();
    test_group_link_copy();
    test_generic();

    if (nerrors_g) {
        printf("***** %d PROPERTY LIST ARGUMENT TEST%s FAILED! *****\n", nerrors_g, nerrors_g > 1 ? "S" : "");
        exit(EXIT_FAILURE);
    }

    printf("All property list argument tests passed.\n");

    exit(EXIT_SUCCESS);
}
