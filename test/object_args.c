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
 * Purpose:     Tests that the file, group, dataset, attribute, link, object
 *              and reference functions (H5F*, H5G*, H5D*, H5A*, H5L*, H5O*
 *              and H5R*) reject invalid arguments: an identifier that is not
 *              a location, missing and empty names, property lists of the
 *              wrong class and values that are out of range.
 */

#include "h5test.h"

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

#define FILENAME "object_args.h5"

/* The file and the objects in it */
static hid_t file_g  = H5I_INVALID_HID;
static hid_t group_g = H5I_INVALID_HID;
static hid_t dset_g  = H5I_INVALID_HID;
static hid_t attr_g  = H5I_INVALID_HID;
static hid_t type_g  = H5I_INVALID_HID;
static hid_t space_g = H5I_INVALID_HID;

/* Property lists that are not of the class that a function asks for */
static hid_t fapl_g = H5I_INVALID_HID;
static hid_t dcpl_g = H5I_INVALID_HID;

static herr_t
link_iter_cb(hid_t H5_ATTR_UNUSED group, const char H5_ATTR_UNUSED *name,
             const H5L_info2_t H5_ATTR_UNUSED *info, void H5_ATTR_UNUSED *op_data)
{
    return 0;
}

static herr_t
obj_visit_cb(hid_t H5_ATTR_UNUSED obj, const char H5_ATTR_UNUSED *name,
             const H5O_info2_t H5_ATTR_UNUSED *info, void H5_ATTR_UNUSED *op_data)
{
    return 0;
}

static herr_t
attr_iter_cb(hid_t H5_ATTR_UNUSED location_id, const char H5_ATTR_UNUSED *attr_name,
             const H5A_info_t H5_ATTR_UNUSED *ainfo, void H5_ATTR_UNUSED *op_data)
{
    return 0;
}

static herr_t
dset_iter_cb(void H5_ATTR_UNUSED *elem, hid_t H5_ATTR_UNUSED type_id, unsigned H5_ATTR_UNUSED ndim,
             const hsize_t H5_ATTR_UNUSED *point, void H5_ATTR_UNUSED *op_data)
{
    return 0;
}

static herr_t
scatter_cb(const void H5_ATTR_UNUSED **src_buf, size_t H5_ATTR_UNUSED *src_buf_bytes_used,
           void H5_ATTR_UNUSED *op_data)
{
    return 0;
}

static herr_t
gather_cb(const void H5_ATTR_UNUSED *dst_buf, size_t H5_ATTR_UNUSED dst_buf_bytes_used,
          void H5_ATTR_UNUSED *op_data)
{
    return 0;
}

static int
chunk_iter_cb(const hsize_t H5_ATTR_UNUSED *offset, unsigned H5_ATTR_UNUSED filter_mask,
              haddr_t H5_ATTR_UNUSED addr, hsize_t H5_ATTR_UNUSED size, void H5_ATTR_UNUSED *op_data)
{
    return 0;
}

/*-------------------------------------------------------------------------
 * Function:    test_file
 *
 * Purpose:     File functions
 *-------------------------------------------------------------------------
 */
static void
test_file(void)
{
    hid_t               ids[4];
    hsize_t             hs1  = 0;
    haddr_t             addr = 0;
    unsigned            u1   = 0;
    size_t              sz1 = 0, sz2 = 0, sz3 = 0;
    int                 i1  = 0;
    double              d1  = 0;
    hbool_t             hb1 = false, hb2 = false;
    void               *handle = NULL;
    char                name[32];
    H5F_info2_t         finfo;
    H5F_retry_info_t    retry_info;
    H5F_sect_info_t     sects[2];
    H5AC_cache_config_t mdc_config;
    unsigned            accesses[2], hits[2], misses[2], evictions[2], bypasses[2];

    START("file functions");

    wrong_g = space_g;
    memset(&mdc_config, 0, sizeof(mdc_config));

    BAD(H5Fis_accessible(NULL, H5P_DEFAULT));
    BAD(H5Fis_accessible("", H5P_DEFAULT));
    BAD(H5Fis_accessible(FILENAME, dcpl_g));
    BAD(H5Fcreate(NULL, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Fcreate("", H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Fcreate("object_args_no.h5", 0x1000, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Fcreate("object_args_no.h5", H5F_ACC_TRUNC | H5F_ACC_EXCL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Fcreate("object_args_no.h5", H5F_ACC_TRUNC, fapl_g, H5P_DEFAULT));
    BAD(H5Fcreate("object_args_no.h5", H5F_ACC_TRUNC, H5P_DEFAULT, dcpl_g));
    BAD(H5Fcreate_async(NULL, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Fcreate_async("object_args_no.h5", H5F_ACC_TRUNC, H5P_DEFAULT, dcpl_g, H5ES_NONE));
    BAD(H5Fopen(NULL, H5F_ACC_RDONLY, H5P_DEFAULT));
    BAD(H5Fopen("", H5F_ACC_RDONLY, H5P_DEFAULT));
    BAD(H5Fopen(FILENAME, H5F_ACC_TRUNC, H5P_DEFAULT));
    BAD(H5Fopen(FILENAME, H5F_ACC_RDONLY | H5F_ACC_SWMR_WRITE, H5P_DEFAULT));
    BAD(H5Fopen(FILENAME, H5F_ACC_RDWR | H5F_ACC_SWMR_READ, H5P_DEFAULT));
    BAD(H5Fopen(FILENAME, H5F_ACC_RDONLY, dcpl_g));
    BAD(H5Fopen("object_args_no_such_file.h5", H5F_ACC_RDONLY, H5P_DEFAULT));
    BAD(H5Fopen_async(NULL, H5F_ACC_RDONLY, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Fopen_async(FILENAME, H5F_ACC_RDONLY, dcpl_g, H5ES_NONE));
    BAD(H5Fopen_async("object_args_no_such_file.h5", H5F_ACC_RDONLY, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Freopen(id));
    BAD_ID(H5Freopen_async(id, H5ES_NONE));
    BAD_ID(H5Fflush(id, H5F_SCOPE_LOCAL));
    BAD_ID(H5Fflush_async(id, H5F_SCOPE_LOCAL, H5ES_NONE));
    BAD_ID(H5Fclose(id));
    BAD_ID(H5Fclose_async(id, H5ES_NONE));
    BAD(H5Fdelete(NULL, H5P_DEFAULT));
    BAD(H5Fdelete("", H5P_DEFAULT));
    BAD(H5Fdelete(FILENAME, dcpl_g));
    BAD(H5Fdelete("object_args_no_such_file.h5", H5P_DEFAULT));

    BAD_ID(H5Fget_create_plist(id));
    BAD_ID(H5Fget_access_plist(id));
    BAD_ID(H5Fget_intent(id, &u1));
    BAD_ID(H5Fget_fileno(id, (unsigned long *)&hs1));
    BAD(H5Fget_obj_count(space_g, H5F_OBJ_ALL));
    BAD(H5Fget_obj_count(file_g, 0));
    BAD(H5Fget_obj_ids(space_g, H5F_OBJ_ALL, 4, ids));
    BAD(H5Fget_obj_ids(file_g, 0, 4, ids));
    BAD(H5Fget_obj_ids(file_g, H5F_OBJ_ALL, 4, NULL));
    BAD_ID(H5Fget_vfd_handle(id, H5P_DEFAULT, &handle));
    BAD(H5Fget_vfd_handle(file_g, H5P_DEFAULT, NULL));
    BAD_ID(H5Fmount(id, "group", file_g, H5P_DEFAULT));
    BAD(H5Fmount(file_g, NULL, file_g, H5P_DEFAULT));
    BAD(H5Fmount(file_g, "", file_g, H5P_DEFAULT));
    BAD(H5Fmount(file_g, "group", space_g, H5P_DEFAULT));
    BAD(H5Fmount(file_g, "group", file_g, dcpl_g));
    BAD(H5Fmount(file_g, "group", file_g, H5P_DEFAULT));
    BAD(H5Fmount(dset_g, "group", file_g, H5P_DEFAULT));
    BAD_ID(H5Funmount(id, "group"));
    BAD(H5Funmount(file_g, NULL));
    BAD(H5Funmount(file_g, ""));
    BAD(H5Funmount(file_g, "group"));
    BAD(H5Funmount(dset_g, "group"));
    BAD_ID(H5Fget_freespace(id));
    BAD_ID(H5Fget_filesize(id, &hs1));
    BAD(H5Fget_filesize(file_g, NULL));
    BAD_ID(H5Fget_eoa(id, &addr));
    BAD_ID(H5Fincrement_filesize(id, 16));
    BAD_ID(H5Fget_file_image(id, NULL, 0));
    BAD_ID(H5Fget_mdc_config(id, &mdc_config));
    BAD(H5Fget_mdc_config(file_g, NULL));
    BAD(H5Fget_mdc_config(file_g, &mdc_config));
    BAD_ID(H5Fset_mdc_config(id, &mdc_config));
    BAD(H5Fset_mdc_config(file_g, &mdc_config));
    BAD_ID(H5Fget_mdc_hit_rate(id, &d1));
    BAD(H5Fget_mdc_hit_rate(file_g, NULL));
    BAD_ID(H5Fget_mdc_size(id, &sz1, &sz2, &sz3, &i1));
    BAD_ID(H5Freset_mdc_hit_rate_stats(id));
    BAD_ID(H5Fget_name(id, name, sizeof(name)));
    BAD_ID(H5Fget_info2(id, &finfo));
    BAD(H5Fget_info2(file_g, NULL));
    BAD_ID(H5Fget_metadata_read_retry_info(id, &retry_info));
    BAD(H5Fget_metadata_read_retry_info(file_g, NULL));
    BAD_ID(H5Fget_free_sections(id, H5FD_MEM_DEFAULT, 2, sects));
    BAD(H5Fget_free_sections(file_g, H5FD_MEM_DEFAULT, 0, sects));
    BAD_ID(H5Fclear_elink_file_cache(id));
    BAD_ID(H5Fstart_swmr_write(id));
    BAD_ID(H5Fstart_mdc_logging(id));
    BAD_ID(H5Fstop_mdc_logging(id));
    BAD_ID(H5Fget_mdc_logging_status(id, &hb1, &hb2));
    BAD_ID(H5Fset_libver_bounds(id, H5F_LIBVER_LATEST, H5F_LIBVER_LATEST));
    BAD_ID(H5Fformat_convert(id));
    BAD_ID(H5Freset_page_buffering_stats(id));
    BAD_ID(H5Fget_page_buffering_stats(id, accesses, hits, misses, evictions, bypasses));
    BAD(H5Fget_page_buffering_stats(file_g, NULL, hits, misses, evictions, bypasses));
    BAD_ID(H5Fget_mdc_image_info(id, &addr, &hs1));
    BAD_ID(H5Fget_dset_no_attrs_hint(id, &hb1));
    BAD(H5Fget_dset_no_attrs_hint(file_g, NULL));
    BAD_ID(H5Fset_dset_no_attrs_hint(id, true));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        H5F_info1_t finfo1;

        BAD_ID(H5Fget_info1(id, &finfo1));
        BAD(H5Fget_info1(file_g, NULL));
        BAD(H5Fis_hdf5(NULL));
        BAD(H5Fis_hdf5(""));
        BAD_ID(H5Fset_latest_format(id, true));
    }
#endif

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_group
 *
 * Purpose:     Group functions
 *-------------------------------------------------------------------------
 */
static void
test_group(void)
{
    H5G_info_t ginfo;

    START("group functions");

    wrong_g = space_g;

    BAD_ID(H5Gcreate2(id, "new", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Gcreate2(file_g, NULL, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Gcreate2(file_g, "", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Gcreate2(file_g, "new", fapl_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Gcreate2(file_g, "new", H5P_DEFAULT, fapl_g, H5P_DEFAULT));
    BAD(H5Gcreate2(file_g, "new", H5P_DEFAULT, H5P_DEFAULT, fapl_g));
    BAD(H5Gcreate2(file_g, "group", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Gcreate_async(id, "new", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Gcreate_async(file_g, NULL, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Gcreate_anon(id, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Gcreate_anon(file_g, fapl_g, H5P_DEFAULT));
    BAD(H5Gcreate_anon(file_g, H5P_DEFAULT, fapl_g));
    BAD_ID(H5Gopen2(id, "group", H5P_DEFAULT));
    BAD(H5Gopen2(file_g, NULL, H5P_DEFAULT));
    BAD(H5Gopen2(file_g, "", H5P_DEFAULT));
    BAD(H5Gopen2(file_g, "group", fapl_g));
    BAD(H5Gopen2(file_g, "no such group", H5P_DEFAULT));
    BAD(H5Gopen2(file_g, "dset", H5P_DEFAULT));
    BAD_ID(H5Gopen_async(id, "group", H5P_DEFAULT, H5ES_NONE));
    BAD(H5Gopen_async(file_g, NULL, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Gget_create_plist(id));
    BAD_ID(H5Gget_info(id, &ginfo));
    BAD(H5Gget_info(file_g, NULL));
    BAD_ID(H5Gget_info_async(id, &ginfo, H5ES_NONE));
    BAD_ID(H5Gget_info_by_name(id, "group", &ginfo, H5P_DEFAULT));
    BAD(H5Gget_info_by_name(file_g, NULL, &ginfo, H5P_DEFAULT));
    BAD(H5Gget_info_by_name(file_g, "", &ginfo, H5P_DEFAULT));
    BAD(H5Gget_info_by_name(file_g, "group", NULL, H5P_DEFAULT));
    BAD(H5Gget_info_by_name(file_g, "group", &ginfo, fapl_g));
    BAD_ID(H5Gget_info_by_name_async(id, "group", &ginfo, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Gget_info_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ginfo, H5P_DEFAULT));
    BAD(H5Gget_info_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &ginfo, H5P_DEFAULT));
    BAD(H5Gget_info_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &ginfo, H5P_DEFAULT));
    BAD(H5Gget_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &ginfo, H5P_DEFAULT));
    BAD(H5Gget_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, NULL, H5P_DEFAULT));
    BAD(H5Gget_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ginfo, fapl_g));
    BAD_ID(H5Gget_info_by_idx_async(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ginfo, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Gclose(id));
    BAD_ID(H5Gclose_async(id, H5ES_NONE));
    BAD_ID(H5Gflush(id));
    BAD_ID(H5Grefresh(id));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        hsize_t    num = 0;
        H5G_stat_t statbuf;
        char       buf[32];

        BAD_ID(H5Gcreate1(id, "new", 0));
        BAD(H5Gcreate1(file_g, NULL, 0));
        BAD(H5Gcreate1(file_g, "", 0));
        BAD(H5Gcreate1(file_g, "group", 0));
        BAD_ID(H5Gopen1(id, "group"));
        BAD(H5Gopen1(file_g, NULL));
        BAD(H5Gopen1(file_g, ""));
        BAD(H5Gopen1(file_g, "no such group"));
        BAD_ID(H5Glink(id, H5G_LINK_HARD, "group", "new"));
        BAD(H5Glink(file_g, H5G_LINK_HARD, NULL, "new"));
        BAD(H5Glink(file_g, H5G_LINK_HARD, "", "new"));
        BAD(H5Glink(file_g, H5G_LINK_HARD, "group", NULL));
        BAD(H5Glink(file_g, H5G_LINK_HARD, "group", ""));
        BAD(H5Glink(file_g, H5G_LINK_ERROR, "group", "new"));
        BAD(H5Glink(file_g, H5G_LINK_HARD, "no such group", "new"));
        BAD_ID(H5Glink2(id, "group", H5G_LINK_HARD, file_g, "new"));
        BAD(H5Glink2(file_g, NULL, H5G_LINK_HARD, file_g, "new"));
        BAD(H5Glink2(file_g, "", H5G_LINK_HARD, file_g, "new"));
        BAD(H5Glink2(file_g, "group", H5G_LINK_HARD, file_g, NULL));
        BAD(H5Glink2(file_g, "group", H5G_LINK_HARD, file_g, ""));
        BAD(H5Glink2(file_g, "group", H5G_LINK_ERROR, file_g, "new"));
        BAD_ID(H5Gmove(id, "group", "new"));
        BAD(H5Gmove(file_g, "no such group", "new"));
        BAD_ID(H5Gmove2(id, "group", file_g, "new"));
        BAD(H5Gmove2(file_g, "no such group", file_g, "new"));
        BAD_ID(H5Gunlink(id, "group"));
        BAD(H5Gunlink(file_g, NULL));
        BAD(H5Gunlink(file_g, ""));
        BAD(H5Gunlink(file_g, "no such group"));
        BAD_ID(H5Gget_linkval(id, "group", sizeof(buf), buf));
        BAD(H5Gget_linkval(file_g, NULL, sizeof(buf), buf));
        BAD(H5Gget_linkval(file_g, "", sizeof(buf), buf));
        BAD(H5Gget_linkval(file_g, "group", sizeof(buf), buf));
        BAD_ID(H5Gset_comment(id, "group", "comment"));
        BAD(H5Gset_comment(file_g, NULL, "comment"));
        BAD(H5Gset_comment(file_g, "", "comment"));
        BAD(H5Gset_comment(file_g, "no such group", "comment"));
        BAD_ID(H5Gget_comment(id, "group", sizeof(buf), buf));
        BAD(H5Gget_comment(file_g, NULL, sizeof(buf), buf));
        BAD(H5Gget_comment(file_g, "", sizeof(buf), buf));
        BAD(H5Gget_comment(file_g, "group", sizeof(buf), NULL));
        BAD(H5Gget_comment(file_g, "no such group", sizeof(buf), buf));
        BAD_ID(H5Giterate(id, ".", NULL, NULL, NULL));
        BAD(H5Giterate(file_g, NULL, NULL, NULL, NULL));
        BAD(H5Giterate(file_g, "", NULL, NULL, NULL));
        BAD(H5Giterate(file_g, ".", NULL, NULL, NULL));
        BAD_ID(H5Gget_num_objs(id, &num));
        BAD(H5Gget_num_objs(file_g, NULL));
        BAD(H5Gget_num_objs(dset_g, &num));
        BAD_ID(H5Gget_objinfo(id, "group", true, &statbuf));
        BAD(H5Gget_objinfo(file_g, NULL, true, &statbuf));
        BAD(H5Gget_objinfo(file_g, "", true, &statbuf));
        BAD(H5Gget_objinfo(file_g, "no such group", true, &statbuf));
        BAD_ID(H5Gget_objname_by_idx(id, 0, buf, sizeof(buf)));
        BAD(H5Gget_objname_by_idx(file_g, 100, buf, sizeof(buf)));
        BAD_ID(H5Gget_objtype_by_idx(id, 0));
        BAD(H5Gget_objtype_by_idx(file_g, 100));
    }
#endif

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_dataset
 *
 * Purpose:     Dataset functions
 *-------------------------------------------------------------------------
 */
static void
test_dataset(void)
{
    hid_t              ids[1];
    hid_t              types[1];
    hid_t              spaces[1];
    void              *bufs[1];
    const void        *cbufs[1];
    int                data[4]   = {0, 1, 2, 3};
    hsize_t            dims[1]   = {4};
    hsize_t            offset[1] = {0};
    hsize_t            hs1       = 0;
    size_t             csize     = 0;
    haddr_t            addr      = 0;
    unsigned           u1        = 0;
    H5D_space_status_t status    = H5D_SPACE_STATUS_ERROR;
    H5D_chunk_index_t  idx_type  = H5D_CHUNK_IDX_BTREE;

    START("dataset functions");

    wrong_g   = space_g;
    ids[0]    = H5I_INVALID_HID;
    types[0]  = H5T_NATIVE_INT;
    spaces[0] = H5S_ALL;
    bufs[0]   = data;
    cbufs[0]  = data;

    BAD_ID(H5Dcreate2(id, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate2(file_g, NULL, H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate2(file_g, "", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate2(file_g, "new", space_g, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate2(file_g, "new", H5T_NATIVE_INT, type_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate2(file_g, "new", H5T_NATIVE_INT, space_g, fapl_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate2(file_g, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, fapl_g, H5P_DEFAULT));
    BAD(H5Dcreate2(file_g, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, fapl_g));
    BAD(H5Dcreate2(file_g, "dset", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Dcreate_async(id, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT,
                           H5ES_NONE));
    BAD(H5Dcreate_async(file_g, NULL, H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT,
                        H5ES_NONE));
    BAD_ID(H5Dcreate_anon(id, H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate_anon(file_g, space_g, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate_anon(file_g, H5T_NATIVE_INT, type_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Dcreate_anon(file_g, H5T_NATIVE_INT, space_g, fapl_g, H5P_DEFAULT));
    BAD(H5Dcreate_anon(file_g, H5T_NATIVE_INT, space_g, H5P_DEFAULT, fapl_g));
    BAD_ID(H5Dopen2(id, "dset", H5P_DEFAULT));
    BAD(H5Dopen2(file_g, NULL, H5P_DEFAULT));
    BAD(H5Dopen2(file_g, "", H5P_DEFAULT));
    BAD(H5Dopen2(file_g, "dset", fapl_g));
    BAD(H5Dopen2(file_g, "no such dataset", H5P_DEFAULT));
    BAD(H5Dopen2(file_g, "group", H5P_DEFAULT));
    BAD_ID(H5Dopen_async(id, "dset", H5P_DEFAULT, H5ES_NONE));
    BAD(H5Dopen_async(file_g, NULL, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Dclose(id));
    BAD_ID(H5Dclose_async(id, H5ES_NONE));
    BAD_ID(H5Dget_space(id));
    BAD_ID(H5Dget_space_async(id, H5ES_NONE));
    BAD_ID(H5Dget_space_status(id, &status));
    BAD_ID(H5Dget_type(id));
    BAD_ID(H5Dget_create_plist(id));
    BAD_ID(H5Dget_access_plist(id));
    BAD_ZERO(H5Dget_storage_size(H5I_INVALID_HID));
    BAD_ZERO(H5Dget_storage_size(space_g));
    BAD(H5Dget_offset(H5I_INVALID_HID) == HADDR_UNDEF ? -1 : 0);
    BAD(H5Dget_offset(space_g) == HADDR_UNDEF ? -1 : 0);

    BAD_ID(H5Dread(id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data));
    BAD(H5Dread(dset_g, space_g, H5S_ALL, H5S_ALL, H5P_DEFAULT, data));
    BAD(H5Dread(dset_g, H5T_NATIVE_INT, type_g, H5S_ALL, H5P_DEFAULT, data));
    BAD(H5Dread(dset_g, H5T_NATIVE_INT, H5S_ALL, type_g, H5P_DEFAULT, data));
    BAD(H5Dread(dset_g, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, fapl_g, data));
    BAD(H5Dread(dset_g, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, NULL));
    BAD_ID(H5Dread_async(id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data, H5ES_NONE));
    BAD(H5Dread_multi(1, ids, types, spaces, spaces, H5P_DEFAULT, bufs));
    BAD(H5Dread_multi_async(1, ids, types, spaces, spaces, H5P_DEFAULT, bufs, H5ES_NONE));
    BAD_ID(H5Dwrite(id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data));
    BAD(H5Dwrite(dset_g, space_g, H5S_ALL, H5S_ALL, H5P_DEFAULT, data));
    BAD(H5Dwrite(dset_g, H5T_NATIVE_INT, type_g, H5S_ALL, H5P_DEFAULT, data));
    BAD(H5Dwrite(dset_g, H5T_NATIVE_INT, H5S_ALL, type_g, H5P_DEFAULT, data));
    BAD(H5Dwrite(dset_g, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, fapl_g, data));
    BAD(H5Dwrite(dset_g, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, NULL));
    BAD_ID(H5Dwrite_async(id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data, H5ES_NONE));
    BAD(H5Dwrite_multi(1, ids, types, spaces, spaces, H5P_DEFAULT, cbufs));
    BAD(H5Dwrite_multi_async(1, ids, types, spaces, spaces, H5P_DEFAULT, cbufs, H5ES_NONE));
    BAD_ID(H5Dwrite_chunk(id, H5P_DEFAULT, 0, offset, sizeof(data), data));
    BAD(H5Dwrite_chunk(dset_g, H5P_DEFAULT, 0, offset, sizeof(data), NULL));
    BAD(H5Dwrite_chunk(dset_g, H5P_DEFAULT, 0, NULL, sizeof(data), data));
    BAD(H5Dwrite_chunk(dset_g, H5P_DEFAULT, 0, offset, 0, data));
    BAD(H5Dwrite_chunk(dset_g, fapl_g, 0, offset, sizeof(data), data));
    BAD(H5Dwrite_chunk(dset_g, H5P_DEFAULT, 0, offset, sizeof(data), data));
    BAD_ID(H5Dread_chunk2(id, H5P_DEFAULT, offset, &u1, data, &csize));
    BAD(H5Dread_chunk2(dset_g, H5P_DEFAULT, offset, &u1, NULL, &csize));
    BAD(H5Dread_chunk2(dset_g, H5P_DEFAULT, NULL, &u1, data, &csize));
    BAD(H5Dread_chunk2(dset_g, H5P_DEFAULT, offset, NULL, data, &csize));
    BAD(H5Dread_chunk2(dset_g, fapl_g, offset, &u1, data, &csize));
    BAD(H5Dread_chunk2(dset_g, H5P_DEFAULT, offset, &u1, data, &csize));

    BAD(H5Dscatter(NULL, NULL, H5T_NATIVE_INT, space_g, data));
    BAD(H5Dscatter(scatter_cb, NULL, space_g, space_g, data));
    BAD(H5Dscatter(scatter_cb, NULL, H5T_NATIVE_INT, type_g, data));
    BAD(H5Dscatter(scatter_cb, NULL, H5T_NATIVE_INT, space_g, NULL));
    BAD(H5Dgather(type_g, data, H5T_NATIVE_INT, sizeof(data), data, gather_cb, NULL));
    BAD(H5Dgather(space_g, NULL, H5T_NATIVE_INT, sizeof(data), data, gather_cb, NULL));
    BAD(H5Dgather(space_g, data, space_g, sizeof(data), data, gather_cb, NULL));
    BAD(H5Dgather(space_g, data, H5T_NATIVE_INT, 0, data, gather_cb, NULL));
    BAD(H5Dgather(space_g, data, H5T_NATIVE_INT, sizeof(data), NULL, gather_cb, NULL));
    BAD(H5Dgather(space_g, data, H5T_NATIVE_INT, 2, data, NULL, NULL));
    BAD(H5Dfill(data, H5T_NATIVE_INT, NULL, H5T_NATIVE_INT, space_g));
    BAD(H5Dfill(data, space_g, data, H5T_NATIVE_INT, space_g));
    BAD(H5Dfill(data, H5T_NATIVE_INT, data, space_g, space_g));
    BAD(H5Dfill(data, H5T_NATIVE_INT, data, H5T_NATIVE_INT, type_g));
    BAD(H5Diterate(NULL, H5T_NATIVE_INT, space_g, dset_iter_cb, NULL));
    BAD(H5Diterate(data, H5T_NATIVE_INT, space_g, NULL, NULL));
    BAD(H5Diterate(data, space_g, space_g, dset_iter_cb, NULL));
    BAD(H5Diterate(data, H5T_NATIVE_INT, type_g, dset_iter_cb, NULL));
    BAD_ID(H5Dvlen_get_buf_size(id, H5T_NATIVE_INT, space_g, &hs1));
    BAD(H5Dvlen_get_buf_size(dset_g, H5T_NATIVE_INT, space_g, NULL));
    BAD(H5Dvlen_get_buf_size(dset_g, space_g, space_g, &hs1));
    BAD(H5Dvlen_get_buf_size(dset_g, H5T_NATIVE_INT, type_g, &hs1));

    BAD_ID(H5Dset_extent(id, dims));
    BAD(H5Dset_extent(dset_g, NULL));
    BAD(H5Dset_extent(dset_g, dims));
    BAD_ID(H5Dset_extent_async(id, dims, H5ES_NONE));
    BAD_ID(H5Dflush(id));
    BAD_ID(H5Drefresh(id));
    BAD_ID(H5Dformat_convert(id));
    BAD_ID(H5Dget_chunk_index_type(id, &idx_type));
    BAD(H5Dget_chunk_index_type(dset_g, NULL));
    BAD(H5Dget_chunk_index_type(dset_g, &idx_type));
    BAD_ID(H5Dget_chunk_storage_size(id, offset, &hs1));
    BAD(H5Dget_chunk_storage_size(dset_g, NULL, &hs1));
    BAD(H5Dget_chunk_storage_size(dset_g, offset, NULL));
    BAD(H5Dget_chunk_storage_size(dset_g, offset, &hs1));
    BAD_ID(H5Dget_num_chunks(id, H5S_ALL, &hs1));
    BAD(H5Dget_num_chunks(dset_g, H5S_ALL, NULL));
    BAD(H5Dget_num_chunks(dset_g, H5S_ALL, &hs1));
    BAD_ID(H5Dget_chunk_info(id, H5S_ALL, 0, offset, &u1, &addr, &hs1));
    BAD(H5Dget_chunk_info(dset_g, H5S_ALL, 0, NULL, NULL, NULL, NULL));
    BAD(H5Dget_chunk_info(dset_g, H5S_ALL, 0, offset, &u1, &addr, &hs1));
    BAD_ID(H5Dget_chunk_info_by_coord(id, offset, &u1, &addr, &hs1));
    BAD(H5Dget_chunk_info_by_coord(dset_g, offset, NULL, NULL, NULL));
    BAD(H5Dget_chunk_info_by_coord(dset_g, NULL, &u1, &addr, &hs1));
    BAD(H5Dget_chunk_info_by_coord(dset_g, offset, &u1, &addr, &hs1));
    BAD_ID(H5Dchunk_iter(id, H5P_DEFAULT, chunk_iter_cb, NULL));
    BAD(H5Dchunk_iter(dset_g, H5P_DEFAULT, NULL, NULL));
    BAD(H5Dchunk_iter(dset_g, fapl_g, chunk_iter_cb, NULL));
    BAD(H5Dchunk_iter(dset_g, H5P_DEFAULT, chunk_iter_cb, NULL));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    BAD_ID(H5Dcreate1(id, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT));
    BAD(H5Dcreate1(file_g, NULL, H5T_NATIVE_INT, space_g, H5P_DEFAULT));
    BAD(H5Dcreate1(file_g, "", H5T_NATIVE_INT, space_g, H5P_DEFAULT));
    BAD(H5Dcreate1(file_g, "new", H5T_NATIVE_INT, space_g, fapl_g));
    BAD(H5Dcreate1(file_g, "dset", H5T_NATIVE_INT, space_g, H5P_DEFAULT));
    BAD_ID(H5Dopen1(id, "dset"));
    BAD(H5Dopen1(file_g, NULL));
    BAD(H5Dopen1(file_g, ""));
    BAD(H5Dopen1(file_g, "no such dataset"));
    BAD_ID(H5Dextend(id, dims));
    BAD(H5Dextend(dset_g, NULL));
    BAD(H5Dextend(dset_g, dims));
    BAD(H5Dvlen_reclaim(space_g, space_g, H5P_DEFAULT, data));
    BAD(H5Dvlen_reclaim(H5T_NATIVE_INT, type_g, H5P_DEFAULT, data));
    BAD(H5Dvlen_reclaim(H5T_NATIVE_INT, space_g, fapl_g, data));
    BAD(H5Dvlen_reclaim(H5T_NATIVE_INT, space_g, H5P_DEFAULT, NULL));
    BAD_ID(H5Dread_chunk1(id, H5P_DEFAULT, offset, &u1, data));
    BAD(H5Dread_chunk1(dset_g, H5P_DEFAULT, offset, &u1, NULL));
    BAD(H5Dread_chunk1(dset_g, H5P_DEFAULT, NULL, &u1, data));
    BAD(H5Dread_chunk1(dset_g, H5P_DEFAULT, offset, NULL, data));
    BAD(H5Dread_chunk1(dset_g, fapl_g, offset, &u1, data));
#endif

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_attribute
 *
 * Purpose:     Attribute functions
 *-------------------------------------------------------------------------
 */
static void
test_attribute(void)
{
    int        value  = 0;
    hsize_t    idx    = 0;
    hbool_t    exists = false;
    char       name[32];
    H5A_info_t ainfo;

    START("attribute functions");

    wrong_g = space_g;

    BAD_ID(H5Acreate2(id, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate2(attr_g, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate2(file_g, NULL, H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate2(file_g, "", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate2(file_g, "new", space_g, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate2(file_g, "new", H5T_NATIVE_INT, type_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate2(file_g, "new", H5T_NATIVE_INT, space_g, fapl_g, H5P_DEFAULT));
    BAD(H5Acreate2(file_g, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, fapl_g));
    BAD(H5Acreate2(file_g, "attr", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Acreate_async(id, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Acreate_by_name(id, ".", "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate_by_name(attr_g, ".", "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT,
                          H5P_DEFAULT));
    BAD(H5Acreate_by_name(file_g, NULL, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT,
                          H5P_DEFAULT));
    BAD(H5Acreate_by_name(file_g, "", "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate_by_name(file_g, ".", NULL, H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate_by_name(file_g, ".", "", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Acreate_by_name(file_g, ".", "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, fapl_g));
    BAD_ID(H5Acreate_by_name_async(id, ".", "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT,
                                   H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Aopen(id, "attr", H5P_DEFAULT));
    BAD(H5Aopen(attr_g, "attr", H5P_DEFAULT));
    BAD(H5Aopen(file_g, NULL, H5P_DEFAULT));
    BAD(H5Aopen(file_g, "", H5P_DEFAULT));
    BAD(H5Aopen(file_g, "attr", fapl_g));
    BAD(H5Aopen(file_g, "no such attribute", H5P_DEFAULT));
    BAD_ID(H5Aopen_async(id, "attr", H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Aopen_by_name(id, ".", "attr", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_name(attr_g, ".", "attr", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_name(file_g, NULL, "attr", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_name(file_g, "", "attr", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_name(file_g, ".", NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_name(file_g, ".", "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_name(file_g, ".", "attr", fapl_g, H5P_DEFAULT));
    BAD(H5Aopen_by_name(file_g, ".", "attr", H5P_DEFAULT, fapl_g));
    BAD_ID(H5Aopen_by_name_async(id, ".", "attr", H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Aopen_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_idx(attr_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Aopen_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, fapl_g, H5P_DEFAULT));
    BAD(H5Aopen_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Aopen_by_idx_async(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));

    BAD_ID(H5Awrite(id, H5T_NATIVE_INT, &value));
    BAD(H5Awrite(attr_g, space_g, &value));
    BAD(H5Awrite(attr_g, H5T_NATIVE_INT, NULL));
    BAD_ID(H5Awrite_async(id, H5T_NATIVE_INT, &value, H5ES_NONE));
    BAD_ID(H5Aread(id, H5T_NATIVE_INT, &value));
    BAD(H5Aread(attr_g, space_g, &value));
    BAD(H5Aread(attr_g, H5T_NATIVE_INT, NULL));
    BAD_ID(H5Aread_async(id, H5T_NATIVE_INT, &value, H5ES_NONE));
    BAD_ID(H5Aget_space(id));
    BAD_ID(H5Aget_type(id));
    BAD_ID(H5Aget_create_plist(id));
    BAD_ID(H5Aget_name(id, sizeof(name), name));
    BAD(H5Aget_name(attr_g, sizeof(name), NULL));
    BAD_ID(H5Aget_name_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, name, sizeof(name), H5P_DEFAULT));
    BAD(H5Aget_name_by_idx(attr_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, name, sizeof(name), H5P_DEFAULT));
    BAD(H5Aget_name_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, name, sizeof(name), H5P_DEFAULT));
    BAD(H5Aget_name_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, name, sizeof(name), H5P_DEFAULT));
    BAD(H5Aget_name_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, name, sizeof(name), H5P_DEFAULT));
    BAD(H5Aget_name_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, name, sizeof(name), H5P_DEFAULT));
    BAD(H5Aget_name_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, name, sizeof(name), fapl_g));
    BAD(H5Aget_name_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, name, sizeof(name), H5P_DEFAULT));
    BAD_ZERO(H5Aget_storage_size(H5I_INVALID_HID));
    BAD_ZERO(H5Aget_storage_size(space_g));
    BAD_ID(H5Aget_info(id, &ainfo));
    BAD(H5Aget_info(attr_g, NULL));
    BAD_ID(H5Aget_info_by_name(id, ".", "attr", &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_name(attr_g, ".", "attr", &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_name(file_g, NULL, "attr", &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_name(file_g, "", "attr", &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_name(file_g, ".", NULL, &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_name(file_g, ".", "", &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_name(file_g, ".", "attr", NULL, H5P_DEFAULT));
    BAD(H5Aget_info_by_name(file_g, ".", "attr", &ainfo, fapl_g));
    BAD_ID(H5Aget_info_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_idx(attr_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &ainfo, H5P_DEFAULT));
    BAD(H5Aget_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, NULL, H5P_DEFAULT));
    BAD(H5Aget_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ainfo, fapl_g));

    BAD_ID(H5Arename(id, "attr", "new"));
    BAD(H5Arename(attr_g, "attr", "new"));
    BAD(H5Arename(file_g, NULL, "new"));
    BAD(H5Arename(file_g, "attr", NULL));
    BAD(H5Arename(file_g, "no such attribute", "new"));
    BAD_ID(H5Arename_async(id, "attr", "new", H5ES_NONE));
    BAD_ID(H5Arename_by_name(id, ".", "attr", "new", H5P_DEFAULT));
    BAD(H5Arename_by_name(attr_g, ".", "attr", "new", H5P_DEFAULT));
    BAD(H5Arename_by_name(file_g, NULL, "attr", "new", H5P_DEFAULT));
    BAD(H5Arename_by_name(file_g, "", "attr", "new", H5P_DEFAULT));
    BAD(H5Arename_by_name(file_g, ".", NULL, "new", H5P_DEFAULT));
    BAD(H5Arename_by_name(file_g, ".", "", "new", H5P_DEFAULT));
    BAD(H5Arename_by_name(file_g, ".", "attr", NULL, H5P_DEFAULT));
    BAD(H5Arename_by_name(file_g, ".", "attr", "", H5P_DEFAULT));
    BAD(H5Arename_by_name(file_g, ".", "attr", "new", fapl_g));
    BAD_ID(H5Arename_by_name_async(id, ".", "attr", "new", H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Aiterate2(id, H5_INDEX_NAME, H5_ITER_INC, &idx, attr_iter_cb, NULL));
    BAD(H5Aiterate2(attr_g, H5_INDEX_NAME, H5_ITER_INC, &idx, attr_iter_cb, NULL));
    BAD(H5Aiterate2(file_g, H5_INDEX_N, H5_ITER_INC, &idx, attr_iter_cb, NULL));
    BAD(H5Aiterate2(file_g, H5_INDEX_NAME, H5_ITER_N, &idx, attr_iter_cb, NULL));
    BAD_ID(H5Aiterate_by_name(id, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, attr_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Aiterate_by_name(attr_g, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, attr_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Aiterate_by_name(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, &idx, attr_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Aiterate_by_name(file_g, ".", H5_INDEX_N, H5_ITER_INC, &idx, attr_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Aiterate_by_name(file_g, ".", H5_INDEX_NAME, H5_ITER_N, &idx, attr_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Aiterate_by_name(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, attr_iter_cb, NULL, fapl_g));
    BAD_ID(H5Adelete(id, "attr"));
    BAD(H5Adelete(attr_g, "attr"));
    BAD(H5Adelete(file_g, NULL));
    BAD(H5Adelete(file_g, ""));
    BAD(H5Adelete(file_g, "no such attribute"));
    BAD_ID(H5Adelete_by_name(id, ".", "attr", H5P_DEFAULT));
    BAD(H5Adelete_by_name(attr_g, ".", "attr", H5P_DEFAULT));
    BAD(H5Adelete_by_name(file_g, NULL, "attr", H5P_DEFAULT));
    BAD(H5Adelete_by_name(file_g, "", "attr", H5P_DEFAULT));
    BAD(H5Adelete_by_name(file_g, ".", NULL, H5P_DEFAULT));
    BAD(H5Adelete_by_name(file_g, ".", "", H5P_DEFAULT));
    BAD(H5Adelete_by_name(file_g, ".", "attr", fapl_g));
    BAD_ID(H5Adelete_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Adelete_by_idx(attr_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Adelete_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Adelete_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Adelete_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Adelete_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, H5P_DEFAULT));
    BAD(H5Adelete_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, fapl_g));
    BAD(H5Adelete_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, H5P_DEFAULT));
    BAD_ID(H5Aclose(id));
    BAD_ID(H5Aclose_async(id, H5ES_NONE));
    BAD_ID(H5Aexists(id, "attr"));
    BAD(H5Aexists(attr_g, "attr"));
    BAD(H5Aexists(file_g, NULL));
    BAD(H5Aexists(file_g, ""));
    BAD_ID(H5Aexists_async(id, "attr", &exists, H5ES_NONE));
    BAD(H5Aexists_async(file_g, "attr", NULL, H5ES_NONE));
    BAD_ID(H5Aexists_by_name(id, ".", "attr", H5P_DEFAULT));
    BAD(H5Aexists_by_name(attr_g, ".", "attr", H5P_DEFAULT));
    BAD(H5Aexists_by_name(file_g, NULL, "attr", H5P_DEFAULT));
    BAD(H5Aexists_by_name(file_g, "", "attr", H5P_DEFAULT));
    BAD(H5Aexists_by_name(file_g, ".", NULL, H5P_DEFAULT));
    BAD(H5Aexists_by_name(file_g, ".", "", H5P_DEFAULT));
    BAD(H5Aexists_by_name(file_g, ".", "attr", fapl_g));
    BAD_ID(H5Aexists_by_name_async(id, ".", "attr", &exists, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Aexists_by_name_async(file_g, ".", "attr", NULL, H5P_DEFAULT, H5ES_NONE));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        unsigned start = 0;

        BAD_ID(H5Acreate1(id, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT));
        BAD(H5Acreate1(attr_g, "new", H5T_NATIVE_INT, space_g, H5P_DEFAULT));
        BAD(H5Acreate1(file_g, NULL, H5T_NATIVE_INT, space_g, H5P_DEFAULT));
        BAD(H5Acreate1(file_g, "", H5T_NATIVE_INT, space_g, H5P_DEFAULT));
        BAD(H5Acreate1(file_g, "new", space_g, space_g, H5P_DEFAULT));
        BAD(H5Acreate1(file_g, "new", H5T_NATIVE_INT, type_g, H5P_DEFAULT));
        BAD(H5Acreate1(file_g, "attr", H5T_NATIVE_INT, space_g, H5P_DEFAULT));
        BAD_ID(H5Aopen_name(id, "attr"));
        BAD(H5Aopen_name(attr_g, "attr"));
        BAD(H5Aopen_name(file_g, NULL));
        BAD(H5Aopen_name(file_g, ""));
        BAD(H5Aopen_name(file_g, "no such attribute"));
        BAD_ID(H5Aopen_idx(id, 0));
        BAD(H5Aopen_idx(attr_g, 0));
        BAD(H5Aopen_idx(file_g, 100));
        BAD_ID(H5Aget_num_attrs(id));
        BAD(H5Aget_num_attrs(attr_g));
        BAD_ID(H5Aiterate1(id, &start, NULL, NULL));
        BAD(H5Aiterate1(attr_g, &start, NULL, NULL));
    }
#endif

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_link
 *
 * Purpose:     Link functions
 *-------------------------------------------------------------------------
 */
static void
test_link(void)
{
    hsize_t     idx    = 0;
    hbool_t     exists = false;
    char        buf[64];
    unsigned    flags    = 0;
    const char *filename = NULL;
    const char *obj_path = NULL;
    H5L_info2_t linfo;
    H5L_class_t link_class;

    START("link functions");

    wrong_g = space_g;
    memset(&link_class, 0, sizeof(link_class));

    BAD_ID(H5Lmove(id, "group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lmove(H5L_SAME_LOC, "group", H5L_SAME_LOC, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lmove(file_g, NULL, file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lmove(file_g, "", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lmove(file_g, "group", file_g, NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lmove(file_g, "group", file_g, "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lmove(file_g, "group", file_g, "new", fapl_g, H5P_DEFAULT));
    BAD(H5Lmove(file_g, "group", file_g, "new", H5P_DEFAULT, fapl_g));
    BAD(H5Lmove(file_g, "no such link", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Lcopy(id, "group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcopy(H5L_SAME_LOC, "group", H5L_SAME_LOC, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcopy(file_g, NULL, file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcopy(file_g, "", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcopy(file_g, "group", file_g, NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcopy(file_g, "group", file_g, "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcopy(file_g, "group", file_g, "new", fapl_g, H5P_DEFAULT));
    BAD(H5Lcopy(file_g, "group", file_g, "new", H5P_DEFAULT, fapl_g));
    BAD(H5Lcopy(file_g, "no such link", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Lcreate_soft("/group", id, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_soft(NULL, file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_soft("", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_soft("/group", file_g, NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_soft("/group", file_g, "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_soft("/group", file_g, "new", fapl_g, H5P_DEFAULT));
    BAD(H5Lcreate_soft("/group", file_g, "group", H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Lcreate_soft_async("/group", id, "new", H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Lcreate_hard(id, "group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_hard(H5L_SAME_LOC, "group", H5L_SAME_LOC, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_hard(file_g, NULL, file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_hard(file_g, "", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_hard(file_g, "group", file_g, NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_hard(file_g, "group", file_g, "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_hard(file_g, "group", file_g, "new", fapl_g, H5P_DEFAULT));
    BAD(H5Lcreate_hard(file_g, "no such link", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Lcreate_hard_async(id, "group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Lcreate_external("file.h5", "/group", id, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_external(NULL, "/group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_external("", "/group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_external("file.h5", NULL, file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_external("file.h5", "", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_external("file.h5", "/group", file_g, NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_external("file.h5", "/group", file_g, "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_external("file.h5", "/group", file_g, "group", H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Lcreate_ud(id, "new", H5L_TYPE_EXTERNAL, buf, sizeof(buf), H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_ud(file_g, NULL, H5L_TYPE_EXTERNAL, buf, sizeof(buf), H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_ud(file_g, "", H5L_TYPE_EXTERNAL, buf, sizeof(buf), H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_ud(file_g, "new", H5L_TYPE_HARD, buf, sizeof(buf), H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_ud(file_g, "new", H5L_TYPE_EXTERNAL, NULL, sizeof(buf), H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Lcreate_ud(file_g, "new", (H5L_type_t)200, buf, sizeof(buf), H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Ldelete(id, "group", H5P_DEFAULT));
    BAD(H5Ldelete(file_g, NULL, H5P_DEFAULT));
    BAD(H5Ldelete(file_g, "", H5P_DEFAULT));
    BAD(H5Ldelete(file_g, "group", fapl_g));
    BAD(H5Ldelete(file_g, "no such link", H5P_DEFAULT));
    BAD_ID(H5Ldelete_async(id, "group", H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Ldelete_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Ldelete_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Ldelete_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Ldelete_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Ldelete_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, H5P_DEFAULT));
    BAD(H5Ldelete_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, fapl_g));
    BAD(H5Ldelete_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, H5P_DEFAULT));
    BAD_ID(H5Ldelete_by_idx_async(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Lget_val(id, "group", buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val(file_g, NULL, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val(file_g, "", buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val(file_g, "group", buf, sizeof(buf), fapl_g));
    BAD(H5Lget_val(file_g, "group", buf, sizeof(buf), H5P_DEFAULT));
    BAD_ID(H5Lget_val_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_val_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), fapl_g));
    BAD(H5Lget_val_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD_ID(H5Lexists(id, "group", H5P_DEFAULT));
    BAD(H5Lexists(file_g, NULL, H5P_DEFAULT));
    BAD(H5Lexists(file_g, "", H5P_DEFAULT));
    BAD(H5Lexists(file_g, "group", fapl_g));
    BAD_ID(H5Lexists_async(id, "group", &exists, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Lexists_async(file_g, "group", NULL, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Lget_info2(id, "group", &linfo, H5P_DEFAULT));
    BAD(H5Lget_info2(file_g, NULL, &linfo, H5P_DEFAULT));
    BAD(H5Lget_info2(file_g, "", &linfo, H5P_DEFAULT));
    BAD(H5Lget_info2(file_g, "group", &linfo, fapl_g));
    BAD(H5Lget_info2(file_g, "no such link", &linfo, H5P_DEFAULT));
    BAD_ID(H5Lget_info_by_idx2(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &linfo, H5P_DEFAULT));
    BAD(H5Lget_info_by_idx2(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &linfo, H5P_DEFAULT));
    BAD(H5Lget_info_by_idx2(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, &linfo, H5P_DEFAULT));
    BAD(H5Lget_info_by_idx2(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &linfo, H5P_DEFAULT));
    BAD(H5Lget_info_by_idx2(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &linfo, H5P_DEFAULT));
    BAD(H5Lget_info_by_idx2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &linfo, fapl_g));
    BAD(H5Lget_info_by_idx2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, &linfo, H5P_DEFAULT));
    BAD(H5Lregister(NULL));
    link_class.version = H5L_LINK_CLASS_T_VERS + 1;
    link_class.id      = (H5L_type_t)200;
    BAD(H5Lregister(&link_class));
    link_class.version = H5L_LINK_CLASS_T_VERS;
    link_class.id      = H5L_TYPE_HARD;
    BAD(H5Lregister(&link_class));
    link_class.id = (H5L_type_t)200;
    BAD(H5Lregister(&link_class));
    BAD(H5Lunregister(H5L_TYPE_HARD));
    BAD(H5Lunregister((H5L_type_t)300));
    BAD(H5Lunregister((H5L_type_t)200));
    BAD(H5Lis_registered((H5L_type_t)300));
    BAD_ID(H5Lget_name_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_name_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_name_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_name_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_name_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Lget_name_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, buf, sizeof(buf), fapl_g));
    BAD(H5Lget_name_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, buf, sizeof(buf), H5P_DEFAULT));
    BAD_ID(H5Literate2(id, H5_INDEX_NAME, H5_ITER_INC, &idx, link_iter_cb, NULL));
    BAD(H5Literate2(file_g, H5_INDEX_N, H5_ITER_INC, &idx, link_iter_cb, NULL));
    BAD(H5Literate2(file_g, H5_INDEX_NAME, H5_ITER_N, &idx, link_iter_cb, NULL));
    BAD(H5Literate2(file_g, H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL));
    BAD_ID(H5Literate_async(id, H5_INDEX_NAME, H5_ITER_INC, &idx, link_iter_cb, NULL, H5ES_NONE));
    BAD_ID(H5Literate_by_name2(id, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Literate_by_name2(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, &idx, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Literate_by_name2(file_g, "", H5_INDEX_NAME, H5_ITER_INC, &idx, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Literate_by_name2(file_g, ".", H5_INDEX_N, H5_ITER_INC, &idx, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Literate_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_N, &idx, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Literate_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL, H5P_DEFAULT));
    BAD(H5Literate_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, link_iter_cb, NULL, fapl_g));
    BAD_ID(H5Lvisit2(id, H5_INDEX_NAME, H5_ITER_INC, link_iter_cb, NULL));
    BAD(H5Lvisit2(file_g, H5_INDEX_N, H5_ITER_INC, link_iter_cb, NULL));
    BAD(H5Lvisit2(file_g, H5_INDEX_NAME, H5_ITER_N, link_iter_cb, NULL));
    BAD(H5Lvisit2(file_g, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL));
    BAD_ID(H5Lvisit_by_name2(id, ".", H5_INDEX_NAME, H5_ITER_INC, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Lvisit_by_name2(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Lvisit_by_name2(file_g, "", H5_INDEX_NAME, H5_ITER_INC, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Lvisit_by_name2(file_g, ".", H5_INDEX_N, H5_ITER_INC, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Lvisit_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_N, link_iter_cb, NULL, H5P_DEFAULT));
    BAD(H5Lvisit_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
    BAD(H5Lvisit_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, link_iter_cb, NULL, fapl_g));
    BAD(H5Lunpack_elink_val(NULL, sizeof(buf), &flags, &filename, &obj_path));
    memset(buf, 'a', sizeof(buf));
    BAD(H5Lunpack_elink_val(buf, 1, &flags, &filename, &obj_path));
    BAD(H5Lunpack_elink_val(buf, sizeof(buf), &flags, &filename, &obj_path));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        H5L_info1_t linfo1;

        BAD_ID(H5Lget_info1(id, "group", &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info1(file_g, NULL, &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info1(file_g, "", &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info1(file_g, "group", &linfo1, fapl_g));
        BAD(H5Lget_info1(file_g, "no such link", &linfo1, H5P_DEFAULT));
        BAD_ID(H5Lget_info_by_idx1(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info_by_idx1(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info_by_idx1(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info_by_idx1(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info_by_idx1(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &linfo1, H5P_DEFAULT));
        BAD(H5Lget_info_by_idx1(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &linfo1, fapl_g));
        BAD(H5Lget_info_by_idx1(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, &linfo1, H5P_DEFAULT));
        BAD_ID(H5Literate1(id, H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL));
        BAD(H5Literate1(file_g, H5_INDEX_N, H5_ITER_INC, &idx, NULL, NULL));
        BAD(H5Literate1(file_g, H5_INDEX_NAME, H5_ITER_N, &idx, NULL, NULL));
        BAD(H5Literate1(file_g, H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL));
        BAD_ID(H5Literate_by_name1(id, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL, H5P_DEFAULT));
        BAD(H5Literate_by_name1(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL, H5P_DEFAULT));
        BAD(H5Literate_by_name1(file_g, "", H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL, H5P_DEFAULT));
        BAD(H5Literate_by_name1(file_g, ".", H5_INDEX_N, H5_ITER_INC, &idx, NULL, NULL, H5P_DEFAULT));
        BAD(H5Literate_by_name1(file_g, ".", H5_INDEX_NAME, H5_ITER_N, &idx, NULL, NULL, H5P_DEFAULT));
        BAD(H5Literate_by_name1(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, &idx, NULL, NULL, H5P_DEFAULT));
        BAD_ID(H5Lvisit1(id, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL));
        BAD(H5Lvisit1(file_g, H5_INDEX_N, H5_ITER_INC, NULL, NULL));
        BAD(H5Lvisit1(file_g, H5_INDEX_NAME, H5_ITER_N, NULL, NULL));
        BAD(H5Lvisit1(file_g, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL));
        BAD_ID(H5Lvisit_by_name1(id, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Lvisit_by_name1(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Lvisit_by_name1(file_g, "", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Lvisit_by_name1(file_g, ".", H5_INDEX_N, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Lvisit_by_name1(file_g, ".", H5_INDEX_NAME, H5_ITER_N, NULL, NULL, H5P_DEFAULT));
        BAD(H5Lvisit_by_name1(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
    }
#endif

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_object
 *
 * Purpose:     Object functions
 *-------------------------------------------------------------------------
 */
static void
test_object(void)
{
    H5O_info2_t       oinfo;
    H5O_native_info_t ninfo;
    H5O_token_t       token;
    char              buf[64];
    char             *token_str = NULL;
    int               cmp       = 0;
    hbool_t           hb1       = false;

    START("object functions");

    wrong_g = space_g;
    memset(&token, 0xff, sizeof(token));

    BAD_ID(H5Oopen(id, "group", H5P_DEFAULT));
    BAD(H5Oopen(file_g, NULL, H5P_DEFAULT));
    BAD(H5Oopen(file_g, "", H5P_DEFAULT));
    BAD(H5Oopen(file_g, "group", fapl_g));
    BAD(H5Oopen(file_g, "no such object", H5P_DEFAULT));
    BAD_ID(H5Oopen_async(id, "group", H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Oopen_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Oopen_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Oopen_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Oopen_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, H5P_DEFAULT));
    BAD(H5Oopen_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, H5P_DEFAULT));
    BAD(H5Oopen_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, fapl_g));
    BAD(H5Oopen_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 100, H5P_DEFAULT));
    BAD_ID(H5Oopen_by_idx_async(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Oopen_by_token(id, token));
    BAD(H5Oopen_by_token(file_g, H5O_TOKEN_UNDEF));
    BAD(H5Oopen_by_token(file_g, token));
    BAD_ID(H5Ocopy(id, "group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ocopy(file_g, NULL, file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ocopy(file_g, "", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ocopy(file_g, "group", file_g, NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ocopy(file_g, "group", file_g, "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ocopy(file_g, "group", file_g, "new", fapl_g, H5P_DEFAULT));
    BAD(H5Ocopy(file_g, "group", file_g, "new", H5P_DEFAULT, fapl_g));
    BAD(H5Ocopy(file_g, "no such object", file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Ocopy_async(id, "group", file_g, "new", H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Oflush(id));
    BAD_ID(H5Oflush_async(id, H5ES_NONE));
    BAD_ID(H5Orefresh(id));
    BAD_ID(H5Orefresh_async(id, H5ES_NONE));
    BAD_ID(H5Olink(id, file_g, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Olink(group_g, H5L_SAME_LOC, "new", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Olink(group_g, file_g, NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Olink(group_g, file_g, "", H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Olink(group_g, file_g, "new", fapl_g, H5P_DEFAULT));
    BAD(H5Olink(group_g, file_g, "group", H5P_DEFAULT, H5P_DEFAULT));
    BAD_ID(H5Oincr_refcount(id));
    BAD_ID(H5Odecr_refcount(id));
    BAD_ID(H5Oexists_by_name(id, "group", H5P_DEFAULT));
    BAD(H5Oexists_by_name(file_g, NULL, H5P_DEFAULT));
    BAD(H5Oexists_by_name(file_g, "", H5P_DEFAULT));
    BAD(H5Oexists_by_name(file_g, "group", fapl_g));
    BAD_ID(H5Oget_info3(id, &oinfo, H5O_INFO_BASIC));
    BAD(H5Oget_info3(file_g, NULL, H5O_INFO_BASIC));
    BAD(H5Oget_info3(file_g, &oinfo, ~H5O_INFO_ALL));
    BAD_ID(H5Oget_info_by_name3(id, "group", &oinfo, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_name3(file_g, NULL, &oinfo, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_name3(file_g, "", &oinfo, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_name3(file_g, "group", NULL, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_name3(file_g, "group", &oinfo, ~H5O_INFO_ALL, H5P_DEFAULT));
    BAD(H5Oget_info_by_name3(file_g, "group", &oinfo, H5O_INFO_BASIC, fapl_g));
    BAD_ID(H5Oget_info_by_name_async(id, "group", &oinfo, H5O_INFO_BASIC, H5P_DEFAULT, H5ES_NONE));
    BAD_ID(H5Oget_info_by_idx3(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_idx3(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo, H5O_INFO_BASIC,
                            H5P_DEFAULT));
    BAD(H5Oget_info_by_idx3(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_idx3(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &oinfo, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_idx3(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &oinfo, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_idx3(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, NULL, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Oget_info_by_idx3(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo, ~H5O_INFO_ALL, H5P_DEFAULT));
    BAD(H5Oget_info_by_idx3(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo, H5O_INFO_BASIC, fapl_g));
    BAD_ID(H5Oget_native_info(id, &ninfo, H5O_NATIVE_INFO_HDR));
    BAD(H5Oget_native_info(file_g, NULL, H5O_NATIVE_INFO_HDR));
    BAD(H5Oget_native_info(file_g, &ninfo, ~H5O_NATIVE_INFO_ALL));
    BAD_ID(H5Oget_native_info_by_name(id, "group", &ninfo, H5O_NATIVE_INFO_HDR, H5P_DEFAULT));
    BAD(H5Oget_native_info_by_name(file_g, NULL, &ninfo, H5O_NATIVE_INFO_HDR, H5P_DEFAULT));
    BAD(H5Oget_native_info_by_name(file_g, "", &ninfo, H5O_NATIVE_INFO_HDR, H5P_DEFAULT));
    BAD(H5Oget_native_info_by_name(file_g, "group", NULL, H5O_NATIVE_INFO_HDR, H5P_DEFAULT));
    BAD(H5Oget_native_info_by_name(file_g, "group", &ninfo, ~H5O_NATIVE_INFO_ALL, H5P_DEFAULT));
    BAD(H5Oget_native_info_by_name(file_g, "group", &ninfo, H5O_NATIVE_INFO_HDR, fapl_g));
    BAD_ID(H5Oget_native_info_by_idx(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ninfo, H5O_NATIVE_INFO_HDR,
                                     H5P_DEFAULT));
    BAD(H5Oget_native_info_by_idx(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &ninfo, H5O_NATIVE_INFO_HDR,
                                  H5P_DEFAULT));
    BAD(H5Oget_native_info_by_idx(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, &ninfo, H5O_NATIVE_INFO_HDR,
                                  H5P_DEFAULT));
    BAD(H5Oget_native_info_by_idx(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &ninfo, H5O_NATIVE_INFO_HDR,
                                  H5P_DEFAULT));
    BAD(H5Oget_native_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &ninfo, H5O_NATIVE_INFO_HDR,
                                  H5P_DEFAULT));
    BAD(H5Oget_native_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, NULL, H5O_NATIVE_INFO_HDR,
                                  H5P_DEFAULT));
    BAD(H5Oget_native_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ninfo, ~H5O_NATIVE_INFO_ALL,
                                  H5P_DEFAULT));
    BAD(H5Oget_native_info_by_idx(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &ninfo, H5O_NATIVE_INFO_HDR,
                                  fapl_g));
    BAD_ID(H5Oset_comment(id, "comment"));
    BAD_ID(H5Oset_comment_by_name(id, "group", "comment", H5P_DEFAULT));
    BAD(H5Oset_comment_by_name(file_g, NULL, "comment", H5P_DEFAULT));
    BAD(H5Oset_comment_by_name(file_g, "", "comment", H5P_DEFAULT));
    BAD(H5Oset_comment_by_name(file_g, "group", "comment", fapl_g));
    BAD_ID(H5Oget_comment(id, buf, sizeof(buf)));
    BAD_ID(H5Oget_comment_by_name(id, "group", buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Oget_comment_by_name(file_g, NULL, buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Oget_comment_by_name(file_g, "", buf, sizeof(buf), H5P_DEFAULT));
    BAD(H5Oget_comment_by_name(file_g, "group", buf, sizeof(buf), fapl_g));
    BAD_ID(H5Ovisit3(id, H5_INDEX_NAME, H5_ITER_INC, obj_visit_cb, NULL, H5O_INFO_BASIC));
    BAD(H5Ovisit3(file_g, H5_INDEX_N, H5_ITER_INC, obj_visit_cb, NULL, H5O_INFO_BASIC));
    BAD(H5Ovisit3(file_g, H5_INDEX_NAME, H5_ITER_N, obj_visit_cb, NULL, H5O_INFO_BASIC));
    BAD(H5Ovisit3(file_g, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC));
    BAD(H5Ovisit3(file_g, H5_INDEX_NAME, H5_ITER_INC, obj_visit_cb, NULL, ~H5O_INFO_ALL));
    BAD_ID(H5Ovisit_by_name3(id, ".", H5_INDEX_NAME, H5_ITER_INC, obj_visit_cb, NULL, H5O_INFO_BASIC,
                             H5P_DEFAULT));
    BAD(H5Ovisit_by_name3(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, obj_visit_cb, NULL, H5O_INFO_BASIC,
                          H5P_DEFAULT));
    BAD(H5Ovisit_by_name3(file_g, "", H5_INDEX_NAME, H5_ITER_INC, obj_visit_cb, NULL, H5O_INFO_BASIC,
                          H5P_DEFAULT));
    BAD(H5Ovisit_by_name3(file_g, ".", H5_INDEX_N, H5_ITER_INC, obj_visit_cb, NULL, H5O_INFO_BASIC,
                          H5P_DEFAULT));
    BAD(H5Ovisit_by_name3(file_g, ".", H5_INDEX_NAME, H5_ITER_N, obj_visit_cb, NULL, H5O_INFO_BASIC,
                          H5P_DEFAULT));
    BAD(H5Ovisit_by_name3(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC, H5P_DEFAULT));
    BAD(H5Ovisit_by_name3(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, obj_visit_cb, NULL, ~H5O_INFO_ALL,
                          H5P_DEFAULT));
    BAD(H5Ovisit_by_name3(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, obj_visit_cb, NULL, H5O_INFO_BASIC,
                          fapl_g));
    BAD_ID(H5Oclose(id));
    BAD_ID(H5Oclose_async(id, H5ES_NONE));
    BAD_ID(H5Odisable_mdc_flushes(id));
    BAD_ID(H5Oenable_mdc_flushes(id));
    BAD_ID(H5Oare_mdc_flushes_disabled(id, &hb1));
    BAD(H5Oare_mdc_flushes_disabled(group_g, NULL));
    BAD_ID(H5Otoken_cmp(id, &token, &token, &cmp));
    BAD(H5Otoken_cmp(file_g, &token, &token, NULL));
    BAD_ID(H5Otoken_to_str(id, &token, &token_str));
    BAD(H5Otoken_to_str(file_g, NULL, &token_str));
    BAD(H5Otoken_to_str(file_g, &token, NULL));
    BAD_ID(H5Otoken_from_str(id, "0", &token));
    BAD(H5Otoken_from_str(file_g, NULL, &token));
    BAD(H5Otoken_from_str(file_g, "0", NULL));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        H5O_info1_t oinfo1;

        BAD_ID(H5Oopen_by_addr(id, 0));
        BAD(H5Oopen_by_addr(file_g, HADDR_UNDEF));
        BAD_ID(H5Oget_info1(id, &oinfo1));
        BAD(H5Oget_info1(file_g, NULL));
        BAD_ID(H5Oget_info_by_name1(id, "group", &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_name1(file_g, NULL, &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_name1(file_g, "", &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_name1(file_g, "group", NULL, H5P_DEFAULT));
        BAD(H5Oget_info_by_name1(file_g, "group", &oinfo1, fapl_g));
        BAD_ID(H5Oget_info_by_idx1(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_idx1(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_idx1(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_idx1(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_idx1(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &oinfo1, H5P_DEFAULT));
        BAD(H5Oget_info_by_idx1(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, NULL, H5P_DEFAULT));
        BAD(H5Oget_info_by_idx1(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, fapl_g));
        BAD_ID(H5Oget_info2(id, &oinfo1, H5O_INFO_BASIC));
        BAD(H5Oget_info2(file_g, NULL, H5O_INFO_BASIC));
        BAD(H5Oget_info2(file_g, &oinfo1, ~H5O_INFO_ALL));
        BAD_ID(H5Oget_info_by_name2(id, "group", &oinfo1, H5O_INFO_BASIC, H5P_DEFAULT));
        BAD(H5Oget_info_by_name2(file_g, NULL, &oinfo1, H5O_INFO_BASIC, H5P_DEFAULT));
        BAD(H5Oget_info_by_name2(file_g, "", &oinfo1, H5O_INFO_BASIC, H5P_DEFAULT));
        BAD(H5Oget_info_by_name2(file_g, "group", NULL, H5O_INFO_BASIC, H5P_DEFAULT));
        BAD(H5Oget_info_by_name2(file_g, "group", &oinfo1, ~H5O_INFO_ALL, H5P_DEFAULT));
        BAD(H5Oget_info_by_name2(file_g, "group", &oinfo1, H5O_INFO_BASIC, fapl_g));
        BAD_ID(H5Oget_info_by_idx2(id, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, H5O_INFO_BASIC,
                                   H5P_DEFAULT));
        BAD(H5Oget_info_by_idx2(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, H5O_INFO_BASIC,
                                H5P_DEFAULT));
        BAD(H5Oget_info_by_idx2(file_g, "", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, H5O_INFO_BASIC,
                                H5P_DEFAULT));
        BAD(H5Oget_info_by_idx2(file_g, ".", H5_INDEX_N, H5_ITER_INC, 0, &oinfo1, H5O_INFO_BASIC,
                                H5P_DEFAULT));
        BAD(H5Oget_info_by_idx2(file_g, ".", H5_INDEX_NAME, H5_ITER_N, 0, &oinfo1, H5O_INFO_BASIC,
                                H5P_DEFAULT));
        BAD(H5Oget_info_by_idx2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, NULL, H5O_INFO_BASIC,
                                H5P_DEFAULT));
        BAD(H5Oget_info_by_idx2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, ~H5O_INFO_ALL,
                                H5P_DEFAULT));
        BAD(H5Oget_info_by_idx2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, 0, &oinfo1, H5O_INFO_BASIC, fapl_g));
        BAD_ID(H5Ovisit1(id, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL));
        BAD(H5Ovisit1(file_g, H5_INDEX_N, H5_ITER_INC, NULL, NULL));
        BAD(H5Ovisit1(file_g, H5_INDEX_NAME, H5_ITER_N, NULL, NULL));
        BAD(H5Ovisit1(file_g, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL));
        BAD_ID(H5Ovisit_by_name1(id, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Ovisit_by_name1(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Ovisit_by_name1(file_g, "", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Ovisit_by_name1(file_g, ".", H5_INDEX_N, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD(H5Ovisit_by_name1(file_g, ".", H5_INDEX_NAME, H5_ITER_N, NULL, NULL, H5P_DEFAULT));
        BAD(H5Ovisit_by_name1(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5P_DEFAULT));
        BAD_ID(H5Ovisit2(id, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC));
        BAD(H5Ovisit2(file_g, H5_INDEX_N, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC));
        BAD(H5Ovisit2(file_g, H5_INDEX_NAME, H5_ITER_N, NULL, NULL, H5O_INFO_BASIC));
        BAD(H5Ovisit2(file_g, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC));
        BAD_ID(
            H5Ovisit_by_name2(id, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC, H5P_DEFAULT));
        BAD(H5Ovisit_by_name2(file_g, NULL, H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC,
                              H5P_DEFAULT));
        BAD(H5Ovisit_by_name2(file_g, "", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC,
                              H5P_DEFAULT));
        BAD(H5Ovisit_by_name2(file_g, ".", H5_INDEX_N, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC, H5P_DEFAULT));
        BAD(H5Ovisit_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_N, NULL, NULL, H5O_INFO_BASIC,
                              H5P_DEFAULT));
        BAD(H5Ovisit_by_name2(file_g, ".", H5_INDEX_NAME, H5_ITER_INC, NULL, NULL, H5O_INFO_BASIC,
                              H5P_DEFAULT));
    }
#endif

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_reference
 *
 * Purpose:     Reference functions
 *-------------------------------------------------------------------------
 */
static void
test_reference(void)
{
    H5R_ref_t  ref;
    H5R_ref_t  empty_ref;
    H5O_type_t obj_type = H5O_TYPE_UNKNOWN;
    char       buf[64];

    START("reference functions");

    wrong_g = space_g;
    memset(&ref, 0, sizeof(ref));
    memset(&empty_ref, 0, sizeof(empty_ref));

    BAD_ID(H5Rcreate_object(id, "group", H5P_DEFAULT, &ref));
    BAD(H5Rcreate_object(file_g, NULL, H5P_DEFAULT, &ref));
    BAD(H5Rcreate_object(file_g, "", H5P_DEFAULT, &ref));
    BAD(H5Rcreate_object(file_g, "group", H5P_DEFAULT, NULL));
    BAD(H5Rcreate_object(file_g, "group", fapl_g, &ref));
    BAD(H5Rcreate_object(file_g, "no such object", H5P_DEFAULT, &ref));
    BAD_ID(H5Rcreate_region(id, "dset", space_g, H5P_DEFAULT, &ref));
    BAD(H5Rcreate_region(file_g, NULL, space_g, H5P_DEFAULT, &ref));
    BAD(H5Rcreate_region(file_g, "", space_g, H5P_DEFAULT, &ref));
    BAD(H5Rcreate_region(file_g, "dset", type_g, H5P_DEFAULT, &ref));
    BAD(H5Rcreate_region(file_g, "dset", space_g, H5P_DEFAULT, NULL));
    BAD(H5Rcreate_region(file_g, "dset", space_g, fapl_g, &ref));
    BAD(H5Rcreate_region(file_g, "no such object", space_g, H5P_DEFAULT, &ref));
    BAD_ID(H5Rcreate_attr(id, ".", "attr", H5P_DEFAULT, &ref));
    BAD(H5Rcreate_attr(file_g, NULL, "attr", H5P_DEFAULT, &ref));
    BAD(H5Rcreate_attr(file_g, "", "attr", H5P_DEFAULT, &ref));
    BAD(H5Rcreate_attr(file_g, ".", NULL, H5P_DEFAULT, &ref));
    BAD(H5Rcreate_attr(file_g, ".", "", H5P_DEFAULT, &ref));
    BAD(H5Rcreate_attr(file_g, ".", "attr", H5P_DEFAULT, NULL));
    BAD(H5Rcreate_attr(file_g, ".", "attr", fapl_g, &ref));
    BAD(H5Rcreate_attr(file_g, "no such object", "attr", H5P_DEFAULT, &ref));
    BAD(H5Rdestroy(NULL));
    BAD(H5Rget_type(NULL));
    BAD(H5Requal(NULL, &ref));
    BAD(H5Requal(&ref, NULL));
    BAD(H5Rcopy(NULL, &ref));
    BAD(H5Rcopy(&ref, NULL));
    BAD(H5Ropen_object(NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ropen_object(&empty_ref, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ropen_object_async(NULL, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Ropen_region(NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ropen_region(&empty_ref, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ropen_region_async(NULL, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Ropen_attr(NULL, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ropen_attr(&empty_ref, H5P_DEFAULT, H5P_DEFAULT));
    BAD(H5Ropen_attr_async(NULL, H5P_DEFAULT, H5P_DEFAULT, H5ES_NONE));
    BAD(H5Rget_obj_type3(NULL, H5P_DEFAULT, &obj_type));
    BAD(H5Rget_obj_type3(&empty_ref, H5P_DEFAULT, &obj_type));
    BAD(H5Rget_file_name(NULL, buf, sizeof(buf)));
    BAD(H5Rget_file_name(&empty_ref, buf, sizeof(buf)));
    BAD(H5Rget_obj_name(NULL, H5P_DEFAULT, buf, sizeof(buf)));
    BAD(H5Rget_obj_name(&empty_ref, H5P_DEFAULT, buf, sizeof(buf)));
    BAD(H5Rget_attr_name(NULL, buf, sizeof(buf)));
    BAD(H5Rget_attr_name(&empty_ref, buf, sizeof(buf)));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    {
        hobj_ref_t      obj_ref = 0;
        hdset_reg_ref_t reg_ref;

        memset(&reg_ref, 0, sizeof(reg_ref));

        BAD_ID(H5Rget_obj_type1(id, H5R_OBJECT, &obj_ref));
        BAD(H5Rget_obj_type1(file_g, H5R_OBJECT, NULL));
        BAD(H5Rget_obj_type1(file_g, H5R_BADTYPE, &obj_ref));
        BAD(H5Rget_obj_type1(file_g, H5R_MAXTYPE, &obj_ref));
        BAD_ID(H5Rdereference1(id, H5R_OBJECT, &obj_ref));
        BAD(H5Rdereference1(file_g, H5R_OBJECT, NULL));
        BAD(H5Rdereference1(file_g, H5R_BADTYPE, &obj_ref));
        BAD(H5Rdereference1(file_g, H5R_OBJECT, &obj_ref));
        BAD_ID(H5Rcreate(&obj_ref, id, "group", H5R_OBJECT, H5I_INVALID_HID));
        BAD(H5Rcreate(NULL, file_g, "group", H5R_OBJECT, H5I_INVALID_HID));
        BAD(H5Rcreate(&obj_ref, file_g, NULL, H5R_OBJECT, H5I_INVALID_HID));
        BAD(H5Rcreate(&obj_ref, file_g, "", H5R_OBJECT, H5I_INVALID_HID));
        BAD(H5Rcreate(&obj_ref, file_g, "group", H5R_BADTYPE, H5I_INVALID_HID));
        BAD(H5Rcreate(&obj_ref, file_g, "group", H5R_OBJECT2, H5I_INVALID_HID));
        BAD(H5Rcreate(&reg_ref, file_g, "dset", H5R_DATASET_REGION, H5I_INVALID_HID));
        BAD(H5Rcreate(&obj_ref, file_g, "no such object", H5R_OBJECT, H5I_INVALID_HID));
        BAD_ID(H5Rget_obj_type2(id, H5R_OBJECT, &obj_ref, &obj_type));
        BAD(H5Rget_obj_type2(file_g, H5R_OBJECT, NULL, &obj_type));
        BAD(H5Rget_obj_type2(file_g, H5R_BADTYPE, &obj_ref, &obj_type));
        BAD_ID(H5Rdereference2(id, H5P_DEFAULT, H5R_OBJECT, &obj_ref));
        BAD(H5Rdereference2(file_g, fapl_g, H5R_OBJECT, &obj_ref));
        BAD(H5Rdereference2(file_g, H5P_DEFAULT, H5R_OBJECT, NULL));
        BAD(H5Rdereference2(file_g, H5P_DEFAULT, H5R_BADTYPE, &obj_ref));
        BAD(H5Rdereference2(file_g, H5P_DEFAULT, H5R_OBJECT, &obj_ref));
        BAD_ID(H5Rget_region(id, H5R_DATASET_REGION, &reg_ref));
        BAD(H5Rget_region(file_g, H5R_DATASET_REGION, NULL));
        BAD(H5Rget_region(file_g, H5R_OBJECT, &reg_ref));
        BAD(H5Rget_region(file_g, H5R_DATASET_REGION, &reg_ref));
        BAD_ID(H5Rget_name(id, H5R_OBJECT, &obj_ref, buf, sizeof(buf)));
        BAD(H5Rget_name(file_g, H5R_OBJECT, NULL, buf, sizeof(buf)));
        BAD(H5Rget_name(file_g, H5R_BADTYPE, &obj_ref, buf, sizeof(buf)));
    }
#endif

    END();
}

/*-------------------------------------------------------------------------
 * Function:    main
 *-------------------------------------------------------------------------
 */
int
main(void)
{
    hsize_t dims[1] = {4};

    h5_test_init();

    /* Create a file with a group, a dataset, a committed datatype and an attribute */
    fapl_g  = H5Pcreate(H5P_FILE_ACCESS);
    dcpl_g  = H5Pcreate(H5P_DATASET_CREATE);
    space_g = H5Screate_simple(1, dims, NULL);
    if ((file_g = H5Fcreate(FILENAME, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto error;
    if ((group_g = H5Gcreate2(file_g, "group", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto error;
    if ((dset_g =
             H5Dcreate2(file_g, "dset", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto error;
    if ((type_g = H5Tcopy(H5T_NATIVE_INT)) < 0)
        goto error;
    if (H5Tcommit2(file_g, "type", type_g, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT) < 0)
        goto error;
    if ((attr_g = H5Acreate2(file_g, "attr", H5T_NATIVE_INT, space_g, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto error;

    test_file();
    test_group();
    test_dataset();
    test_attribute();
    test_link();
    test_object();
    test_reference();

    if (H5Aclose(attr_g) < 0 || H5Tclose(type_g) < 0 || H5Dclose(dset_g) < 0 || H5Gclose(group_g) < 0 ||
        H5Fclose(file_g) < 0)
        goto error;
    H5Sclose(space_g);
    H5Pclose(dcpl_g);
    H5Pclose(fapl_g);
    HDremove(FILENAME);

    if (nerrors_g) {
        printf("***** %d FILE AND OBJECT ARGUMENT TEST%s FAILED! *****\n", nerrors_g,
               nerrors_g > 1 ? "S" : "");
        exit(EXIT_FAILURE);
    }

    printf("All file and object argument tests passed.\n");

    exit(EXIT_SUCCESS);

error:
    printf("***** FILE AND OBJECT ARGUMENT TESTS COULD NOT CREATE THE TEST FILE *****\n");
    exit(EXIT_FAILURE);
}
