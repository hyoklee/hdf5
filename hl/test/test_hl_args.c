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
 * Purpose:     Tests that the functions of the high-level library (H5LT*,
 *              H5IM*, H5TB*, H5DS*, H5PT* and H5LD*) reject invalid
 *              arguments: an invalid identifier, an object that is not in
 *              the file, an object of the wrong kind and null pointers.
 */

#include "h5hltest.h"
#include "H5LTpublic.h"
#include "H5IMpublic.h"
#include "H5TBpublic.h"
#include "H5DSpublic.h"
#include "H5PTpublic.h"
#include "H5LDpublic.h"

static int nerrors_g = 0;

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

#define START(what)                                                                                          \
    int start_errors_ = nerrors_g;                                                                           \
    TESTING(what)

#define END()                                                                                                \
    do {                                                                                                     \
        if (nerrors_g == start_errors_)                                                                      \
            PASSED();                                                                                        \
    } while (0)

#define FILENAME "test_hl_args.h5"
#define NO_ID    H5I_INVALID_HID

static hid_t file_g = H5I_INVALID_HID;
static hid_t dset_g = H5I_INVALID_HID;

typedef struct {
    int    a;
    double b;
} record_t;

static herr_t
scale_cb(hid_t H5_ATTR_UNUSED dset, unsigned H5_ATTR_UNUSED dim, hid_t H5_ATTR_UNUSED scale,
         void H5_ATTR_UNUSED *visitor_data)
{
    return 0;
}

/*-------------------------------------------------------------------------
 * Function:    test_lite
 *
 * Purpose:     Lite functions
 *-------------------------------------------------------------------------
 */
static void
test_lite(void)
{
    hsize_t   dims[1] = {4};
    long long aligned[8];
    void     *buf     = aligned;
    int       rank    = 0;
    H5T_class_t class = H5T_NO_CLASS;
    size_t size       = 0;

    START("lite functions");

    memset(aligned, 0, sizeof(aligned));

    BAD(H5LTmake_dataset(NO_ID, "d", 1, dims, H5T_NATIVE_INT, buf));
    BAD(H5LTmake_dataset(file_g, NULL, 1, dims, H5T_NATIVE_INT, buf));
    BAD(H5LTmake_dataset(file_g, "d", 1, dims, NO_ID, buf));
    BAD(H5LTmake_dataset_char(NO_ID, "d", 1, dims, buf));
    BAD(H5LTmake_dataset_short(NO_ID, "d", 1, dims, buf));
    BAD(H5LTmake_dataset_int(NO_ID, "d", 1, dims, buf));
    BAD(H5LTmake_dataset_long(NO_ID, "d", 1, dims, buf));
    BAD(H5LTmake_dataset_float(NO_ID, "d", 1, dims, buf));
    BAD(H5LTmake_dataset_double(NO_ID, "d", 1, dims, buf));
    BAD(H5LTmake_dataset_string(NO_ID, "d", "text"));
    BAD(H5LTmake_dataset_string(file_g, NULL, "text"));

    BAD(H5LTread_dataset(NO_ID, "dset", H5T_NATIVE_INT, buf));
    BAD(H5LTread_dataset(file_g, NULL, H5T_NATIVE_INT, buf));
    BAD(H5LTread_dataset(file_g, "nosuch", H5T_NATIVE_INT, buf));
    BAD(H5LTread_dataset(file_g, "dset", NO_ID, buf));
    BAD(H5LTread_dataset_char(file_g, "nosuch", buf));
    BAD(H5LTread_dataset_short(file_g, "nosuch", buf));
    BAD(H5LTread_dataset_int(file_g, "nosuch", buf));
    BAD(H5LTread_dataset_long(file_g, "nosuch", buf));
    BAD(H5LTread_dataset_float(file_g, "nosuch", buf));
    BAD(H5LTread_dataset_double(file_g, "nosuch", buf));
    BAD(H5LTread_dataset_string(file_g, "nosuch", buf));
    BAD(H5LTread_dataset_string(file_g, NULL, buf));

    BAD(H5LTget_dataset_ndims(file_g, "nosuch", &rank));
    BAD(H5LTget_dataset_ndims(file_g, NULL, &rank));
    BAD(H5LTget_dataset_info(file_g, "nosuch", dims, &class, &size));
    BAD(H5LTget_dataset_info(file_g, NULL, dims, &class, &size));

    BAD(H5LTset_attribute_string(file_g, "nosuch", "a", "text"));
    BAD(H5LTset_attribute_string(file_g, NULL, "a", "text"));
    BAD(H5LTset_attribute_string(file_g, "dset", NULL, "text"));
    BAD(H5LTset_attribute_string(file_g, "dset", "a", NULL));
    BAD(H5LTset_attribute_char(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_char(file_g, NULL, "a", buf, 1));
    BAD(H5LTset_attribute_char(file_g, "dset", NULL, buf, 1));
    BAD(H5LTset_attribute_uchar(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_short(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_ushort(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_int(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_uint(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_long(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_long_long(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_ulong(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_ullong(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_float(file_g, "nosuch", "a", buf, 1));
    BAD(H5LTset_attribute_double(file_g, "nosuch", "a", buf, 1));

    BAD(H5LTget_attribute(file_g, "nosuch", "a", H5T_NATIVE_INT, buf));
    BAD(H5LTget_attribute(file_g, NULL, "a", H5T_NATIVE_INT, buf));
    BAD(H5LTget_attribute(file_g, "dset", NULL, H5T_NATIVE_INT, buf));
    BAD(H5LTget_attribute(file_g, "dset", "nosuch", H5T_NATIVE_INT, buf));
    BAD(H5LTget_attribute_string(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_string(file_g, NULL, "a", buf));
    BAD(H5LTget_attribute_string(file_g, "dset", NULL, buf));
    BAD(H5LTget_attribute_char(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_char(file_g, NULL, "a", buf));
    BAD(H5LTget_attribute_uchar(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_short(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_ushort(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_int(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_uint(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_long(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_long_long(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_ulong(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_ullong(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_float(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_double(file_g, "dset", "nosuch", buf));
    BAD(H5LTget_attribute_ndims(file_g, "dset", "nosuch", &rank));
    BAD(H5LTget_attribute_ndims(file_g, NULL, "a", &rank));
    BAD(H5LTget_attribute_ndims(file_g, "dset", NULL, &rank));
    BAD(H5LTget_attribute_ndims(file_g, "nosuch", "a", &rank));
    BAD(H5LTget_attribute_info(file_g, "dset", "nosuch", dims, &class, &size));
    BAD(H5LTget_attribute_info(file_g, NULL, "a", dims, &class, &size));
    BAD(H5LTget_attribute_info(file_g, "dset", NULL, dims, &class, &size));
    BAD(H5LTget_attribute_info(file_g, "nosuch", "a", dims, &class, &size));

    BAD(H5LTtext_to_dtype(NULL, H5LT_DDL));
    BAD(H5LTtext_to_dtype("H5T_STD_I32LE", H5LT_C));
    BAD(H5LTtext_to_dtype("H5T_STD_I32LE", H5LT_LANG_ERR));
    BAD(H5LTtext_to_dtype("H5T_STD_I32LE", H5LT_NO_LANG));
    size = sizeof(aligned);
    BAD(H5LTdtype_to_text(NO_ID, buf, H5LT_DDL, &size));
    BAD(H5LTdtype_to_text(H5T_NATIVE_INT, buf, H5LT_C, &size));
    BAD(H5LTdtype_to_text(H5T_NATIVE_INT, buf, H5LT_LANG_ERR, &size));

    BAD(H5LTopen_file_image(NULL, sizeof(aligned), 0));
    BAD(H5LTopen_file_image(buf, 0, 0));
    BAD(H5LTopen_file_image(buf, sizeof(aligned), 0x1000));
    BAD(H5LTopen_file_image(buf, sizeof(aligned), 0));

    BAD(H5LTpath_valid(file_g, NULL, true));
    BAD(H5LTpath_valid(NO_ID, "/dset", true));
    BAD(H5LTfind_attribute(NO_ID, "a") > 0 ? 0 : -1);
    BAD(H5LTfind_dataset(NO_ID, "dset") > 0 ? 0 : -1);
    BAD(H5LTfind_dataset(file_g, NULL));

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_image
 *
 * Purpose:     Image functions
 *-------------------------------------------------------------------------
 */
static void
test_image(void)
{
    hsize_t       width = 0, height = 0, planes = 0;
    hssize_t      npals       = 0;
    hssize_t      numpals     = 0;
    hsize_t       pal_dims[2] = {2, 3};
    char          interlace[32];
    unsigned char buf[64];

    START("image functions");

    memset(buf, 0, sizeof(buf));

    BAD(H5IMmake_image_8bit(NO_ID, "i", 2, 2, buf));
    BAD(H5IMmake_image_8bit(file_g, NULL, 2, 2, buf));
    BAD(H5IMmake_image_24bit(NO_ID, "i", 2, 2, "INTERLACE_PIXEL", buf));
    BAD(H5IMmake_image_24bit(file_g, NULL, 2, 2, "INTERLACE_PIXEL", buf));
    BAD(H5IMmake_image_24bit(file_g, "i", 2, 2, NULL, buf));
    BAD(H5IMmake_image_24bit(file_g, "i", 2, 2, "BOGUS", buf));
    BAD(H5IMget_image_info(file_g, "nosuch", &width, &height, &planes, interlace, &npals));
    BAD(H5IMget_image_info(file_g, NULL, &width, &height, &planes, interlace, &npals));
    BAD(H5IMget_image_info(file_g, "dset", &width, &height, &planes, NULL, &npals));
    BAD(H5IMread_image(file_g, "nosuch", buf));
    BAD(H5IMread_image(file_g, NULL, buf));
    BAD(H5IMmake_palette(NO_ID, "p", pal_dims, buf));
    BAD(H5IMmake_palette(file_g, NULL, pal_dims, buf));
    BAD(H5IMmake_palette(file_g, "p", NULL, buf));
    BAD(H5IMlink_palette(file_g, "nosuch", "nosuch"));
    BAD(H5IMlink_palette(file_g, NULL, "pal"));
    BAD(H5IMlink_palette(file_g, "dset", NULL));
    BAD(H5IMlink_palette(file_g, "dset", "nosuch"));
    BAD(H5IMunlink_palette(file_g, "nosuch", "nosuch"));
    BAD(H5IMunlink_palette(file_g, NULL, "pal"));
    BAD(H5IMunlink_palette(file_g, "dset", NULL));
    BAD(H5IMunlink_palette(file_g, "dset", "nosuch"));
    BAD(H5IMget_npalettes(file_g, "nosuch", &numpals));
    BAD(H5IMget_npalettes(file_g, NULL, &numpals));
    BAD(H5IMget_palette_info(file_g, "nosuch", 0, pal_dims));
    BAD(H5IMget_palette_info(file_g, NULL, 0, pal_dims));
    BAD(H5IMget_palette(file_g, "nosuch", 0, buf));
    BAD(H5IMget_palette(file_g, NULL, 0, buf));
    BAD(H5IMget_palette(file_g, "dset", 0, NULL));
    BAD(H5IMis_image(file_g, "nosuch"));
    BAD(H5IMis_image(file_g, NULL));
    BAD(H5IMis_palette(file_g, "nosuch"));
    BAD(H5IMis_palette(file_g, NULL));

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_table
 *
 * Purpose:     Table functions
 *-------------------------------------------------------------------------
 */
static void
test_table(void)
{
    const char *names[2]   = {"a", "b"};
    size_t      offsets[2] = {HOFFSET(record_t, a), HOFFSET(record_t, b)};
    size_t      sizes[2]   = {sizeof(int), sizeof(double)};
    hid_t       types[2];
    int         indexes[2] = {0, 1};
    record_t    records[2];
    hsize_t     nfields = 0, nrecords = 0;
    size_t      type_size = 0;
    char        title[64];

    START("table functions");

    types[0] = H5T_NATIVE_INT;
    types[1] = H5T_NATIVE_DOUBLE;
    memset(records, 0, sizeof(records));

    BAD(H5TBmake_table("title", NO_ID, "t", 2, 2, sizeof(record_t), names, offsets, types, 10, NULL, 0,
                       records));
    BAD(H5TBmake_table("title", file_g, NULL, 2, 2, sizeof(record_t), names, offsets, types, 10, NULL, 0,
                       records));
    BAD(H5TBmake_table("title", file_g, "t", 2, 2, sizeof(record_t), NULL, offsets, types, 10, NULL, 0,
                       records));
    BAD(H5TBappend_records(file_g, "nosuch", 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBappend_records(file_g, NULL, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBappend_records(file_g, "dset", 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_records(file_g, "nosuch", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_records(file_g, NULL, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_records(file_g, "dset", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_records(file_g, "nosuch", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_records(file_g, NULL, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_records(file_g, "dset", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_fields_name(file_g, "nosuch", "a", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_fields_name(file_g, NULL, "a", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_fields_name(file_g, "dset", NULL, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_fields_name(file_g, "dset", "a", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_fields_name(file_g, "nosuch", "a", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_fields_name(file_g, NULL, "a", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_fields_name(file_g, "dset", NULL, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_fields_name(file_g, "dset", "a", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_fields_index(file_g, "nosuch", 1, indexes, 0, 1, sizeof(record_t), offsets, sizes,
                               records));
    BAD(H5TBwrite_fields_index(file_g, NULL, 1, indexes, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBwrite_fields_index(file_g, "dset", 1, indexes, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_fields_index(file_g, "nosuch", 1, indexes, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_fields_index(file_g, NULL, 1, indexes, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_fields_index(file_g, "dset", 1, indexes, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_table(file_g, "nosuch", sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_table(file_g, NULL, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBread_table(file_g, "dset", sizeof(record_t), offsets, sizes, records));
    BAD(H5TBinsert_record(file_g, "nosuch", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBinsert_record(file_g, NULL, 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBinsert_record(file_g, "dset", 0, 1, sizeof(record_t), offsets, sizes, records));
    BAD(H5TBdelete_record(file_g, "nosuch", 0, 1));
    BAD(H5TBdelete_record(file_g, NULL, 0, 1));
    BAD(H5TBdelete_record(file_g, "dset", 0, 1));
    BAD(H5TBadd_records_from(file_g, "nosuch", 0, 1, "nosuch", 0));
    BAD(H5TBadd_records_from(file_g, NULL, 0, 1, "dset", 0));
    BAD(H5TBadd_records_from(file_g, "dset", 0, 1, NULL, 0));
    BAD(H5TBadd_records_from(file_g, "dset", 0, 1, "dset", 0));
    BAD(H5TBcombine_tables(file_g, "nosuch", file_g, "nosuch", "combined"));
    BAD(H5TBcombine_tables(file_g, NULL, file_g, "dset", "combined"));
    BAD(H5TBcombine_tables(file_g, "dset", file_g, NULL, "combined"));
    BAD(H5TBcombine_tables(file_g, "dset", file_g, "dset", NULL));
    BAD(H5TBcombine_tables(file_g, "dset", file_g, "dset", "combined"));
    BAD(H5TBinsert_field(file_g, "nosuch", "c", H5T_NATIVE_INT, 0, NULL, records));
    BAD(H5TBinsert_field(file_g, NULL, "c", H5T_NATIVE_INT, 0, NULL, records));
    BAD(H5TBinsert_field(file_g, "dset", NULL, H5T_NATIVE_INT, 0, NULL, records));
    BAD(H5TBinsert_field(file_g, "dset", "c", H5T_NATIVE_INT, 0, NULL, records));
    BAD(H5TBdelete_field(file_g, "nosuch", "a"));
    BAD(H5TBdelete_field(file_g, NULL, "a"));
    BAD(H5TBdelete_field(file_g, "dset", NULL));
    BAD(H5TBdelete_field(file_g, "dset", "a"));
    BAD(H5TBget_table_info(file_g, "nosuch", &nfields, &nrecords));
    BAD(H5TBget_table_info(file_g, NULL, &nfields, &nrecords));
    BAD(H5TBget_table_info(file_g, "dset", &nfields, &nrecords));
    BAD(H5TBget_field_info(file_g, "nosuch", NULL, sizes, offsets, &type_size));
    BAD(H5TBget_field_info(file_g, NULL, NULL, sizes, offsets, &type_size));
    BAD(H5TBget_field_info(file_g, "dset", NULL, sizes, offsets, &type_size));
    BAD(H5TBAget_title(NO_ID, title));
    BAD(H5TBAget_title(dset_g, title));
    BAD(H5TBAget_fill(file_g, "nosuch", dset_g, (unsigned char *)records));
    BAD(H5TBAget_fill(file_g, "dset", NO_ID, (unsigned char *)records));

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_scale
 *
 * Purpose:     Dimension scale functions
 *-------------------------------------------------------------------------
 */
static void
test_scale(void)
{
    hid_t   gid  = H5I_INVALID_HID;
    int     idx  = 0;
    hbool_t flag = false;
    char    label[32];

    START("dimension scale functions");

    gid = H5Gopen2(file_g, "/", H5P_DEFAULT);

    BAD(H5DSset_scale(NO_ID, "name"));
    BAD(H5DSset_scale(gid, "name"));
    BAD(H5DSattach_scale(NO_ID, dset_g, 0));
    BAD(H5DSattach_scale(dset_g, NO_ID, 0));
    BAD(H5DSattach_scale(dset_g, dset_g, 0));
    BAD(H5DSattach_scale(gid, dset_g, 0));
    BAD(H5DSattach_scale(dset_g, gid, 0));
    BAD(H5DSdetach_scale(NO_ID, dset_g, 0));
    BAD(H5DSdetach_scale(dset_g, NO_ID, 0));
    BAD(H5DSdetach_scale(dset_g, dset_g, 0));
    BAD(H5DSdetach_scale(gid, dset_g, 0));
    BAD(H5DSdetach_scale(dset_g, gid, 0));
    BAD(H5DSis_attached(NO_ID, dset_g, 0));
    BAD(H5DSis_attached(dset_g, NO_ID, 0));
    BAD(H5DSis_attached(dset_g, dset_g, 0));
    BAD(H5DSis_attached(gid, dset_g, 0));
    BAD(H5DSis_attached(dset_g, gid, 0));
    BAD(H5DSiterate_scales(NO_ID, 0, &idx, scale_cb, NULL));
    BAD(H5DSiterate_scales(gid, 0, &idx, scale_cb, NULL));
    BAD(H5DSiterate_scales(dset_g, 5, &idx, scale_cb, NULL));
    BAD(H5DSset_label(NO_ID, 0, "label"));
    BAD(H5DSset_label(gid, 0, "label"));
    BAD(H5DSset_label(dset_g, 0, NULL));
    BAD(H5DSset_label(dset_g, 5, "label"));
    BAD(H5DSget_label(NO_ID, 0, label, sizeof(label)));
    BAD(H5DSget_label(gid, 0, label, sizeof(label)));
    BAD(H5DSget_label(dset_g, 5, label, sizeof(label)));
    BAD(H5DSget_scale_name(NO_ID, label, sizeof(label)));
    BAD(H5DSget_scale_name(gid, label, sizeof(label)));
    BAD(H5DSget_scale_name(dset_g, label, sizeof(label)));
    BAD(H5DSis_scale(NO_ID));
    BAD(H5DSis_scale(gid));
    BAD(H5DSget_num_scales(NO_ID, 0));
    BAD(H5DSget_num_scales(gid, 0));
    BAD(H5DSget_num_scales(dset_g, 5));
    BAD(H5DSwith_new_ref(NO_ID, &flag));
    BAD(H5DSwith_new_ref(dset_g, NULL));

    H5Gclose(gid);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_packet
 *
 * Purpose:     Packet table and dataset monitoring functions
 *-------------------------------------------------------------------------
 */
static void
test_packet(void)
{
    hsize_t n       = 0;
    hsize_t dims[2] = {0, 0};
    int     buf[4];

    START("packet table and dataset monitoring functions");

    BAD(H5PTcreate(NO_ID, "pt", H5T_NATIVE_INT, 10, H5P_DEFAULT));
    BAD(H5PTcreate(file_g, NULL, H5T_NATIVE_INT, 10, H5P_DEFAULT));
    BAD(H5PTcreate(file_g, "pt", NO_ID, 10, H5P_DEFAULT));
#ifndef H5_NO_DEPRECATED_SYMBOLS
    BAD(H5PTcreate_fl(NO_ID, "pt", H5T_NATIVE_INT, 10, -1));
    BAD(H5PTcreate_fl(file_g, NULL, H5T_NATIVE_INT, 10, -1));
#endif
    BAD(H5PTopen(NO_ID, "pt"));
    BAD(H5PTopen(file_g, NULL));
    BAD(H5PTopen(file_g, "nosuch"));
    BAD(H5PTclose(NO_ID));
    BAD(H5PTclose(dset_g));
    BAD(H5PTappend(NO_ID, 1, buf));
    BAD(H5PTappend(dset_g, 1, buf));
    BAD(H5PTget_next(NO_ID, 1, buf));
    BAD(H5PTread_packets(NO_ID, 0, 1, buf));
    BAD(H5PTget_num_packets(NO_ID, &n));
    BAD(H5PTis_valid(NO_ID));
    BAD(H5PTis_valid(dset_g));
    BAD(H5PTis_varlen(NO_ID));
    BAD(H5PTget_dataset(NO_ID));
    BAD(H5PTget_type(NO_ID));
    BAD(H5PTcreate_index(NO_ID));
    BAD(H5PTset_index(NO_ID, 0));
    BAD(H5PTget_index(NO_ID, &n));
    BAD(H5PTfree_vlen_buff(NO_ID, 1, buf));

    BAD(H5LDget_dset_dims(NO_ID, dims));
    BAD(H5LDget_dset_dims(dset_g, NULL));
    BAD(H5LDget_dset_type_size(NO_ID, NULL) > 0 ? 0 : -1);
    BAD(H5LDget_dset_type_size(dset_g, "nosuch") > 0 ? 0 : -1);
    BAD(H5LDget_dset_elmts(NO_ID, dims, dims, NULL, buf));
    BAD(H5LDget_dset_elmts(dset_g, NULL, dims, NULL, buf));
    BAD(H5LDget_dset_elmts(dset_g, dims, NULL, NULL, buf));
    BAD(H5LDget_dset_elmts(dset_g, dims, dims, NULL, NULL));
    BAD(H5LDget_dset_elmts(dset_g, dims, dims, NULL, buf));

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
    int     data[4] = {1, 2, 3, 4};

    file_g = H5Fcreate(FILENAME, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
    if (file_g < 0 || H5LTmake_dataset_int(file_g, "dset", 1, dims, data) < 0 ||
        (dset_g = H5Dopen2(file_g, "dset", H5P_DEFAULT)) < 0) {
        printf("cannot create %s\n", FILENAME);
        return EXIT_FAILURE;
    }

    test_lite();
    test_image();
    test_table();
    test_scale();
    test_packet();

    H5Dclose(dset_g);
    H5Fclose(file_g);
    HDremove(FILENAME);

    if (nerrors_g) {
        printf("***** %d ARGUMENT TEST%s FAILED! *****\n", nerrors_g, nerrors_g > 1 ? "S" : "");
        return EXIT_FAILURE;
    }

    printf("All high-level library argument tests passed.\n");

    return EXIT_SUCCESS;
}
