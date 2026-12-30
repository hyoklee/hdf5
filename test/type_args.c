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
 * Purpose:     Tests that the datatype (H5T*) and dataspace (H5S*) functions
 *              reject invalid arguments: an identifier that is not a
 *              datatype or dataspace, a datatype of the wrong class or one
 *              that cannot be changed, and values that are out of range.
 */

#include "h5test.h"

static int nerrors_g = 0;

/* The identifier that the calls inside BAD_ID use */
static hid_t id = H5I_INVALID_HID;

/* An identifier of a type that none of the functions tested with BAD_ID accepts */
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

static herr_t
conv_func(hid_t H5_ATTR_UNUSED src_id, hid_t H5_ATTR_UNUSED dst_id, H5T_cdata_t H5_ATTR_UNUSED *cdata,
          size_t H5_ATTR_UNUSED nelmts, size_t H5_ATTR_UNUSED buf_stride, size_t H5_ATTR_UNUSED bkg_stride,
          void H5_ATTR_UNUSED *buf, void H5_ATTR_UNUSED *bkg, hid_t H5_ATTR_UNUSED dxpl_id)
{
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    test_datatype
 *
 * Purpose:     General datatype functions
 *-------------------------------------------------------------------------
 */
static void
test_datatype(void)
{
    hid_t        int_id   = H5I_INVALID_HID;
    hid_t        str_id   = H5I_INVALID_HID;
    hid_t        enum_id  = H5I_INVALID_HID;
    hid_t        space_id = H5I_INVALID_HID;
    hid_t        fapl_id  = H5I_INVALID_HID;
    H5T_cdata_t *cdata    = NULL;
    size_t       size     = 0;
    int          value    = 1;
    char         buf[64];

    START("datatype functions");

    space_id = H5Screate(H5S_SCALAR);
    fapl_id  = H5Pcreate(H5P_FILE_ACCESS);
    int_id   = H5Tcopy(H5T_NATIVE_INT);
    str_id   = H5Tcopy(H5T_C_S1);
    enum_id  = H5Tenum_create(H5T_NATIVE_INT);
    H5Tenum_insert(enum_id, "ONE", &value);
    wrong_g = space_id;

    BAD(H5Tcreate(H5T_COMPOUND, 0));
    BAD(H5Tcreate(H5T_NCLASSES, 4));
    BAD_ID(H5Tcopy(id));
    BAD(H5Tcopy(fapl_id));
    BAD_ID(H5Tclose(id));
    BAD(H5Tclose(H5T_NATIVE_INT));
    BAD_ID(H5Tequal(id, int_id));
    BAD_ID(H5Tequal(int_id, id));
    BAD_ID(H5Tlock(id));
    BAD_ID(H5Tget_class(id));
    BAD_ID(H5Tdetect_class(id, H5T_INTEGER));
    BAD(H5Tdetect_class(int_id, H5T_NO_CLASS));
    BAD(H5Tdetect_class(int_id, H5T_NCLASSES));
    BAD_ID(H5Tis_variable_str(id));
    BAD_ZERO(H5Tget_size(H5I_INVALID_HID));
    BAD_ZERO(H5Tget_size(space_id));
    BAD_ID(H5Tset_size(id, 8));
    BAD(H5Tset_size(H5T_NATIVE_INT, 8));
    BAD(H5Tset_size(int_id, 0));
    BAD(H5Tset_size(int_id, H5T_VARIABLE));
    BAD(H5Tset_size(enum_id, 8));
    BAD_ID(H5Tget_super(id));
    BAD(H5Tget_super(int_id));

    BAD(H5Tregister((H5T_pers_t)7, "conv", H5T_NATIVE_INT, H5T_NATIVE_LONG, conv_func));
    BAD(H5Tregister(H5T_PERS_HARD, NULL, H5T_NATIVE_INT, H5T_NATIVE_LONG, conv_func));
    BAD(H5Tregister(H5T_PERS_HARD, "", H5T_NATIVE_INT, H5T_NATIVE_LONG, conv_func));
    BAD_ID(H5Tregister(H5T_PERS_HARD, "conv", id, H5T_NATIVE_LONG, conv_func));
    BAD_ID(H5Tregister(H5T_PERS_HARD, "conv", H5T_NATIVE_INT, id, conv_func));
    BAD(H5Tregister(H5T_PERS_HARD, "conv", H5T_NATIVE_INT, H5T_NATIVE_LONG, NULL));
    BAD(H5Tunregister(H5T_PERS_HARD, "conv", space_id, H5T_NATIVE_LONG, conv_func));
    BAD(H5Tunregister(H5T_PERS_HARD, "conv", H5T_NATIVE_INT, space_id, conv_func));
    id = H5I_INVALID_HID;
    BAD(H5Tfind(id, H5T_NATIVE_LONG, &cdata) ? 0 : -1);
    BAD(H5Tfind(H5T_NATIVE_INT, space_id, &cdata) ? 0 : -1);
    BAD(H5Tfind(H5T_NATIVE_INT, H5T_NATIVE_LONG, NULL) ? 0 : -1);
    BAD(H5Tfind(H5T_NATIVE_INT, str_id, &cdata) ? 0 : -1);
    BAD_ID(H5Tcompiler_conv(id, H5T_NATIVE_LONG));
    BAD_ID(H5Tcompiler_conv(H5T_NATIVE_INT, id));
    BAD_ID(H5Tconvert(id, H5T_NATIVE_LONG, 1, buf, NULL, H5P_DEFAULT));
    BAD_ID(H5Tconvert(H5T_NATIVE_INT, id, 1, buf, NULL, H5P_DEFAULT));
    BAD(H5Tconvert(H5T_NATIVE_INT, H5T_NATIVE_LONG, 1, buf, NULL, fapl_id));
    BAD(H5Tconvert(H5T_NATIVE_INT, str_id, 1, buf, NULL, H5P_DEFAULT));
    BAD_ID(H5Treclaim(id, space_id, H5P_DEFAULT, buf));
    BAD(H5Treclaim(int_id, int_id, H5P_DEFAULT, buf));
    BAD(H5Treclaim(int_id, space_id, fapl_id, buf));
    BAD(H5Treclaim(int_id, space_id, H5P_DEFAULT, NULL));
    BAD_ID(H5Tencode(id, buf, &size));
    BAD(H5Tencode(int_id, buf, NULL));
    BAD(H5Tdecode2(NULL, sizeof(buf)));
    memset(buf, 0xff, sizeof(buf));
    BAD(H5Tdecode2(buf, sizeof(buf)));
    BAD(H5Tdecode2(buf, 0));

    BAD_ID(H5Tcommitted(id));
    BAD_ID(H5Tget_create_plist(id));
    BAD_ID(H5Tflush(id));
    BAD(H5Tflush(int_id));
    BAD_ID(H5Trefresh(id));
    BAD(H5Trefresh(int_id));
    BAD_ID(H5Tget_native_type(id, H5T_DIR_DEFAULT));
    BAD(H5Tget_native_type(int_id, (H5T_direction_t)7));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    BAD(H5Tdecode1(NULL));
    BAD(H5Tdecode1(buf));
    BAD(H5Tcommit1(H5I_INVALID_HID, "type", int_id));
    BAD(H5Tcommit1(space_id, NULL, int_id));
    BAD(H5Tcommit1(space_id, "", int_id));
    BAD(H5Tcommit1(space_id, "type", space_id));
    BAD(H5Topen1(H5I_INVALID_HID, "type"));
    BAD(H5Topen1(space_id, NULL));
    BAD(H5Topen1(space_id, ""));
#endif

    H5Tclose(int_id);
    H5Tclose(str_id);
    H5Tclose(enum_id);
    H5Pclose(fapl_id);
    H5Sclose(space_id);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_datatype_properties
 *
 * Purpose:     Functions for the properties of atomic datatypes
 *-------------------------------------------------------------------------
 */
static void
test_datatype_properties(void)
{
    hid_t     int_id    = H5I_INVALID_HID;
    hid_t     float_id  = H5I_INVALID_HID;
    hid_t     str_id    = H5I_INVALID_HID;
    hid_t     enum_id   = H5I_INVALID_HID;
    hid_t     opaque_id = H5I_INVALID_HID;
    hid_t     space_id  = H5I_INVALID_HID;
    size_t    spos = 0, epos = 0, esize = 0, mpos = 0, msize = 0;
    int       value = 1;
    H5T_pad_t lsb = H5T_PAD_ERROR, msb = H5T_PAD_ERROR;

    START("datatype property functions");

    space_id  = H5Screate(H5S_SCALAR);
    int_id    = H5Tcopy(H5T_NATIVE_INT);
    float_id  = H5Tcopy(H5T_NATIVE_FLOAT);
    str_id    = H5Tcopy(H5T_C_S1);
    opaque_id = H5Tcreate(H5T_OPAQUE, 4);
    enum_id   = H5Tenum_create(H5T_NATIVE_INT);
    H5Tenum_insert(enum_id, "ONE", &value);
    wrong_g = space_id;

    /* Floating-point properties */
    BAD_ID(H5Tget_fields(id, &spos, &epos, &esize, &mpos, &msize));
    BAD(H5Tget_fields(int_id, &spos, &epos, &esize, &mpos, &msize));
    BAD_ID(H5Tset_fields(id, 31, 23, 8, 0, 23));
    BAD(H5Tset_fields(H5T_NATIVE_FLOAT, 31, 23, 8, 0, 23));
    BAD(H5Tset_fields(int_id, 31, 23, 8, 0, 23));
    BAD(H5Tset_fields(float_id, 31, 30, 8, 0, 23));
    BAD(H5Tset_fields(float_id, 31, 23, 8, 20, 23));
    BAD(H5Tset_fields(float_id, 40, 23, 8, 0, 23));
    BAD(H5Tset_fields(float_id, 23, 23, 8, 0, 23));
    BAD(H5Tset_fields(float_id, 0, 23, 8, 0, 23));
    BAD(H5Tset_fields(float_id, 31, 20, 8, 0, 23));
    BAD_ZERO(H5Tget_ebias(H5I_INVALID_HID));
    BAD_ZERO(H5Tget_ebias(space_id));
    BAD_ZERO(H5Tget_ebias(int_id));
    BAD_ID(H5Tset_ebias(id, 127));
    BAD(H5Tset_ebias(H5T_NATIVE_FLOAT, 127));
    BAD(H5Tset_ebias(int_id, 127));
    BAD_ID(H5Tget_norm(id));
    BAD(H5Tget_norm(int_id));
    BAD_ID(H5Tset_norm(id, H5T_NORM_IMPLIED));
    BAD(H5Tset_norm(H5T_NATIVE_FLOAT, H5T_NORM_IMPLIED));
    BAD(H5Tset_norm(float_id, (H5T_norm_t)7));
    BAD(H5Tset_norm(int_id, H5T_NORM_IMPLIED));
    BAD_ID(H5Tget_inpad(id));
    BAD(H5Tget_inpad(int_id));
    BAD_ID(H5Tset_inpad(id, H5T_PAD_ZERO));
    BAD(H5Tset_inpad(H5T_NATIVE_FLOAT, H5T_PAD_ZERO));
    BAD(H5Tset_inpad(float_id, H5T_NPAD));
    BAD(H5Tset_inpad(int_id, H5T_PAD_ZERO));

    /* Byte order, padding, precision, offset and sign */
    BAD_ID(H5Tget_order(id));
    BAD_ID(H5Tset_order(id, H5T_ORDER_LE));
    BAD(H5Tset_order(H5T_NATIVE_INT, H5T_ORDER_LE));
    BAD(H5Tset_order(int_id, (H5T_order_t)9));
    BAD(H5Tset_order(enum_id, H5T_ORDER_BE));
    BAD_ID(H5Tget_pad(id, &lsb, &msb));
    BAD(H5Tget_pad(opaque_id, &lsb, &msb));
    BAD_ID(H5Tset_pad(id, H5T_PAD_ZERO, H5T_PAD_ZERO));
    BAD(H5Tset_pad(H5T_NATIVE_INT, H5T_PAD_ZERO, H5T_PAD_ZERO));
    BAD(H5Tset_pad(int_id, H5T_NPAD, H5T_PAD_ZERO));
    BAD(H5Tset_pad(int_id, H5T_PAD_ZERO, H5T_NPAD));
    BAD(H5Tset_pad(enum_id, H5T_PAD_ZERO, H5T_PAD_ZERO));
    BAD(H5Tset_pad(opaque_id, H5T_PAD_ZERO, H5T_PAD_ZERO));
    BAD_ZERO(H5Tget_precision(H5I_INVALID_HID));
    BAD_ZERO(H5Tget_precision(space_id));
    BAD_ZERO(H5Tget_precision(opaque_id));
    BAD_ID(H5Tset_precision(id, 16));
    BAD(H5Tset_precision(H5T_NATIVE_INT, 16));
    BAD(H5Tset_precision(int_id, 0));
    BAD(H5Tset_precision(enum_id, 16));
    BAD(H5Tset_precision(str_id, 16));
    BAD(H5Tset_precision(opaque_id, 16));
    BAD_ID(H5Tget_offset(id));
    BAD(H5Tget_offset(opaque_id));
    BAD_ID(H5Tset_offset(id, 0));
    BAD(H5Tset_offset(H5T_NATIVE_INT, 0));
    BAD(H5Tset_offset(str_id, 1));
    BAD(H5Tset_offset(enum_id, 0));
    BAD(H5Tset_offset(opaque_id, 0));
    BAD_ID(H5Tget_sign(id));
    BAD(H5Tget_sign(float_id));
    BAD_ID(H5Tset_sign(id, H5T_SGN_NONE));
    BAD(H5Tset_sign(H5T_NATIVE_INT, H5T_SGN_NONE));
    BAD(H5Tset_sign(int_id, H5T_NSGN));
    BAD(H5Tset_sign(enum_id, H5T_SGN_NONE));
    BAD(H5Tset_sign(float_id, H5T_SGN_NONE));

    /* String and opaque properties */
    BAD_ID(H5Tget_cset(id));
    BAD(H5Tget_cset(int_id));
    BAD_ID(H5Tset_cset(id, H5T_CSET_UTF8));
    BAD(H5Tset_cset(H5T_C_S1, H5T_CSET_UTF8));
    BAD(H5Tset_cset(str_id, H5T_NCSET));
    BAD(H5Tset_cset(int_id, H5T_CSET_UTF8));
    BAD_ID(H5Tget_strpad(id));
    BAD(H5Tget_strpad(int_id));
    BAD_ID(H5Tset_strpad(id, H5T_STR_NULLPAD));
    BAD(H5Tset_strpad(H5T_C_S1, H5T_STR_NULLPAD));
    BAD(H5Tset_strpad(str_id, H5T_NSTR));
    BAD(H5Tset_strpad(int_id, H5T_STR_NULLPAD));
    BAD_ID(H5Tset_tag(id, "tag"));
    BAD(H5Tset_tag(int_id, "tag"));
    BAD(H5Tset_tag(opaque_id, NULL));
    id = H5I_INVALID_HID;
    BAD_PTR(H5Tget_tag(id));
    BAD_PTR(H5Tget_tag(int_id));

    H5Tclose(int_id);
    H5Tclose(float_id);
    H5Tclose(str_id);
    H5Tclose(enum_id);
    H5Tclose(opaque_id);
    H5Sclose(space_id);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_datatype_composite
 *
 * Purpose:     Functions for compound, enumerated, array and
 *              variable-length datatypes
 *-------------------------------------------------------------------------
 */
static void
test_datatype_composite(void)
{
    hid_t   int_id   = H5I_INVALID_HID;
    hid_t   cmpd_id  = H5I_INVALID_HID;
    hid_t   enum_id  = H5I_INVALID_HID;
    hid_t   array_id = H5I_INVALID_HID;
    hid_t   space_id = H5I_INVALID_HID;
    hsize_t dims[H5S_MAX_RANK + 1];
    int     value = 1;
    int     other = 2;
    char    name[16];

    START("compound, enumerated, array and variable-length datatype functions");

    for (size_t i = 0; i < NELMTS(dims); i++)
        dims[i] = 2;
    space_id = H5Screate(H5S_SCALAR);
    int_id   = H5Tcopy(H5T_NATIVE_INT);
    cmpd_id  = H5Tcreate(H5T_COMPOUND, 8);
    H5Tinsert(cmpd_id, "a", 0, H5T_NATIVE_INT);
    enum_id = H5Tenum_create(H5T_NATIVE_INT);
    H5Tenum_insert(enum_id, "ONE", &value);
    array_id = H5Tarray_create2(H5T_NATIVE_INT, 1, dims);
    wrong_g  = space_id;

    /* Members */
    BAD_ID(H5Tget_nmembers(id));
    BAD(H5Tget_nmembers(int_id));
    id = H5I_INVALID_HID;
    BAD_PTR(H5Tget_member_name(id, 0));
    BAD_PTR(H5Tget_member_name(int_id, 0));
    BAD_PTR(H5Tget_member_name(cmpd_id, 4));
    BAD_PTR(H5Tget_member_name(enum_id, 4));
    BAD_ID(H5Tget_member_index(id, "a"));
    BAD(H5Tget_member_index(int_id, "a"));
    BAD(H5Tget_member_index(cmpd_id, "no such member"));
    BAD(H5Tget_member_index(enum_id, "no such member"));
    BAD(H5Tget_member_index(cmpd_id, NULL));

    /* Compound datatypes */
    BAD_ZERO(H5Tget_member_offset(H5I_INVALID_HID, 0));
    BAD_ZERO(H5Tget_member_offset(int_id, 0));
    BAD_ZERO(H5Tget_member_offset(cmpd_id, 4));
    BAD_ID(H5Tget_member_class(id, 0));
    BAD(H5Tget_member_class(int_id, 0));
    BAD(H5Tget_member_class(cmpd_id, 4));
    BAD_ID(H5Tget_member_type(id, 0));
    BAD(H5Tget_member_type(int_id, 0));
    BAD(H5Tget_member_type(cmpd_id, 4));
    BAD_ID(H5Tinsert(id, "b", 4, H5T_NATIVE_INT));
    BAD(H5Tinsert(cmpd_id, "b", 4, cmpd_id));
    BAD(H5Tinsert(int_id, "b", 4, H5T_NATIVE_INT));
    BAD(H5Tinsert(cmpd_id, NULL, 4, H5T_NATIVE_INT));
    BAD(H5Tinsert(cmpd_id, "", 4, H5T_NATIVE_INT));
    BAD(H5Tinsert(cmpd_id, "b", 4, space_id));
    BAD(H5Tinsert(cmpd_id, "a", 4, H5T_NATIVE_INT));
    BAD(H5Tinsert(cmpd_id, "b", 2, H5T_NATIVE_INT));
    BAD(H5Tinsert(cmpd_id, "b", 6, H5T_NATIVE_INT));
    BAD_ID(H5Tpack(id));
    BAD(H5Tpack(int_id));

    /* Enumerated datatypes */
    BAD_ID(H5Tenum_create(id));
    BAD(H5Tenum_create(H5T_NATIVE_FLOAT));
    BAD_ID(H5Tenum_insert(id, "TWO", &other));
    BAD(H5Tenum_insert(int_id, "TWO", &other));
    BAD(H5Tenum_insert(enum_id, NULL, &other));
    BAD(H5Tenum_insert(enum_id, "", &other));
    BAD(H5Tenum_insert(enum_id, "TWO", NULL));
    BAD(H5Tenum_insert(enum_id, "ONE", &other));
    BAD(H5Tenum_insert(enum_id, "TWO", &value));
    BAD_ID(H5Tget_member_value(id, 0, &other));
    BAD(H5Tget_member_value(int_id, 0, &other));
    BAD(H5Tget_member_value(enum_id, 4, &other));
    BAD(H5Tget_member_value(enum_id, 0, NULL));
    BAD_ID(H5Tenum_nameof(id, &value, name, sizeof(name)));
    BAD(H5Tenum_nameof(int_id, &value, name, sizeof(name)));
    BAD(H5Tenum_nameof(enum_id, NULL, name, sizeof(name)));
    BAD(H5Tenum_nameof(enum_id, &value, NULL, sizeof(name)));
    BAD(H5Tenum_nameof(enum_id, &other, name, sizeof(name)));
    BAD_ID(H5Tenum_valueof(id, "ONE", &other));
    BAD(H5Tenum_valueof(int_id, "ONE", &other));
    BAD(H5Tenum_valueof(enum_id, NULL, &other));
    BAD(H5Tenum_valueof(enum_id, "", &other));
    BAD(H5Tenum_valueof(enum_id, "ONE", NULL));
    BAD(H5Tenum_valueof(enum_id, "TWO", &other));

    /* Array, variable-length and complex number datatypes */
    BAD_ID(H5Tarray_create2(id, 1, dims));
    BAD(H5Tarray_create2(H5T_NATIVE_INT, 0, dims));
    BAD(H5Tarray_create2(H5T_NATIVE_INT, H5S_MAX_RANK + 1, dims));
    BAD(H5Tarray_create2(H5T_NATIVE_INT, 1, NULL));
    dims[0] = 0;
    BAD(H5Tarray_create2(H5T_NATIVE_INT, 1, dims));
    BAD_ID(H5Tget_array_ndims(id));
    BAD(H5Tget_array_ndims(int_id));
    BAD_ID(H5Tget_array_dims2(id, dims));
    BAD(H5Tget_array_dims2(int_id, dims));
    BAD_ID(H5Tvlen_create(id));
    BAD_ID(H5Tcomplex_create(id));
    BAD(H5Tcomplex_create(H5T_NATIVE_INT));

#ifndef H5_NO_DEPRECATED_SYMBOLS
    dims[0] = 2;
    BAD_ID(H5Tarray_create1(id, 1, dims, NULL));
    BAD(H5Tarray_create1(H5T_NATIVE_INT, 0, dims, NULL));
    BAD(H5Tarray_create1(H5T_NATIVE_INT, H5S_MAX_RANK + 1, dims, NULL));
    BAD(H5Tarray_create1(H5T_NATIVE_INT, 1, NULL, NULL));
    dims[0] = 0;
    BAD(H5Tarray_create1(H5T_NATIVE_INT, 1, dims, NULL));
    BAD_ID(H5Tget_array_dims1(id, dims, NULL));
    BAD(H5Tget_array_dims1(int_id, dims, NULL));
#endif

    H5Tclose(int_id);
    H5Tclose(cmpd_id);
    H5Tclose(enum_id);
    H5Tclose(array_id);
    H5Sclose(space_id);

    END();
}

/*-------------------------------------------------------------------------
 * Function:    test_dataspace
 *
 * Purpose:     Dataspace and selection functions
 *-------------------------------------------------------------------------
 */
static void
test_dataspace(void)
{
    hid_t         space_id      = H5I_INVALID_HID;
    hid_t         space2_id     = H5I_INVALID_HID;
    hid_t         scalar_id     = H5I_INVALID_HID;
    hid_t         null_id       = H5I_INVALID_HID;
    hid_t         unlim_id      = H5I_INVALID_HID;
    hid_t         type_id       = H5I_INVALID_HID;
    hid_t         fapl_id       = H5I_INVALID_HID;
    hid_t         iter_id       = H5I_INVALID_HID;
    hsize_t       dims[2]       = {4, 6};
    hsize_t       dims_small[2] = {2, 2};
    hsize_t       zero[2]       = {0, 0};
    hsize_t       max_dims[2]   = {H5S_UNLIMITED, 6};
    hsize_t       start[2]      = {0, 0};
    hsize_t       count[2]      = {2, 2};
    hsize_t       unlim[2]      = {H5S_UNLIMITED, 2};
    hsize_t       far_start[2]  = {10, 10};
    hsize_t       coord[2]      = {1, 1};
    hsize_t       blocks[8];
    hssize_t      offset[2] = {0, 0};
    hsize_t       hs1 = 0, hs2 = 0;
    size_t        nseq = 0, nelmts = 0;
    hsize_t       seq_off[4];
    size_t        seq_len[4];
    size_t        size = 0;
    unsigned char buf[128];

    START("dataspace functions");

    type_id   = H5Tcopy(H5T_NATIVE_INT);
    fapl_id   = H5Pcreate(H5P_FILE_ACCESS);
    space_id  = H5Screate_simple(2, dims, NULL);
    space2_id = H5Screate_simple(2, dims_small, NULL);
    scalar_id = H5Screate(H5S_SCALAR);
    null_id   = H5Screate(H5S_NULL);
    unlim_id  = H5Screate_simple(2, dims, max_dims);
    wrong_g   = type_id;

    BAD(H5Screate(H5S_NO_CLASS));
    BAD(H5Screate((H5S_class_t)7));
    BAD_ID(H5Sclose(id));
    BAD_ID(H5Scopy(id));
    BAD_ID(H5Sextent_copy(id, space_id));
    BAD_ID(H5Sextent_copy(space_id, id));
    BAD_ID(H5Sget_simple_extent_npoints(id));
    BAD_ID(H5Sget_simple_extent_ndims(id));
    BAD_ID(H5Sget_simple_extent_dims(id, dims, NULL));
    BAD_ID(H5Sis_simple(id));
    BAD_ID(H5Sset_extent_simple(id, 2, dims, NULL));
    BAD(H5Sset_extent_simple(space2_id, 2, NULL, NULL));
    BAD(H5Sset_extent_simple(space2_id, -1, dims_small, NULL));
    BAD(H5Sset_extent_simple(space2_id, H5S_MAX_RANK + 1, dims_small, NULL));
    BAD(H5Sset_extent_simple(space2_id, 2, max_dims, NULL));
    BAD(H5Sset_extent_simple(space2_id, 2, dims, dims_small));
    BAD(H5Screate_simple(-1, dims, NULL));
    BAD(H5Screate_simple(H5S_MAX_RANK + 1, dims, NULL));
    BAD(H5Screate_simple(2, NULL, NULL));
    BAD(H5Screate_simple(2, max_dims, NULL));
    BAD(H5Screate_simple(2, dims, dims_small));
    BAD_ID(H5Sencode2(id, buf, &size, H5P_DEFAULT));
    BAD(H5Sdecode(NULL));
    BAD_ID(H5Sget_simple_extent_type(id));
    BAD_ID(H5Sset_extent_none(id));
    BAD_ID(H5Sextent_equal(id, space_id));
    BAD_ID(H5Sextent_equal(space_id, id));

    /* Selections */
    BAD_ID(H5Soffset_simple(id, offset));
    BAD(H5Soffset_simple(scalar_id, offset));
    BAD_ID(H5Sselect_copy(id, space_id));
    BAD_ID(H5Sselect_copy(space_id, id));
    BAD_ID(H5Sget_select_npoints(id));
    BAD_ID(H5Sget_select_bounds(id, start, count));
    BAD(H5Sget_select_bounds(space_id, NULL, count));
    BAD(H5Sget_select_bounds(space_id, start, NULL));
    BAD_ID(H5Sselect_adjust(id, offset));
    BAD(H5Sselect_adjust(space_id, NULL));
    offset[0] = 100;
    BAD(H5Sselect_adjust(space_id, offset));
    offset[0] = 0;
    BAD_ID(H5Sget_select_type(id));
    BAD_ID(H5Sselect_valid(id));
    BAD_ID(H5Sselect_shape_same(id, space_id));
    BAD_ID(H5Sselect_shape_same(space_id, id));
    BAD_ID(H5Sselect_intersect_block(id, start, count));
    BAD(H5Sselect_intersect_block(space_id, NULL, count));
    BAD(H5Sselect_intersect_block(space_id, start, NULL));
    BAD(H5Sselect_intersect_block(space_id, count, start));
    BAD_ID(H5Sselect_project_intersection(id, space_id, space_id));
    BAD_ID(H5Sselect_project_intersection(space_id, id, space_id));
    BAD_ID(H5Sselect_project_intersection(space_id, space_id, id));
    BAD(H5Sselect_project_intersection(space_id, space2_id, space_id));
    BAD(H5Sselect_project_intersection(space_id, space_id, scalar_id));
    BAD_ID(H5Sselect_all(id));
    BAD_ID(H5Sselect_none(id));

    /* Hyperslabs */
    BAD_ID(H5Sselect_hyperslab(id, H5S_SELECT_SET, start, NULL, count, NULL));
    BAD(H5Sselect_hyperslab(scalar_id, H5S_SELECT_SET, start, NULL, count, NULL));
    BAD(H5Sselect_hyperslab(null_id, H5S_SELECT_SET, start, NULL, count, NULL));
    BAD(H5Sselect_hyperslab(space_id, H5S_SELECT_SET, NULL, NULL, count, NULL));
    BAD(H5Sselect_hyperslab(space_id, H5S_SELECT_SET, start, NULL, NULL, NULL));
    BAD(H5Sselect_hyperslab(space_id, H5S_SELECT_NOOP, start, NULL, count, NULL));
    BAD(H5Sselect_hyperslab(space_id, H5S_SELECT_INVALID, start, NULL, count, NULL));
    BAD(H5Sselect_hyperslab(space_id, H5S_SELECT_SET, start, zero, count, NULL));
    BAD(H5Sselect_hyperslab(space_id, H5S_SELECT_SET, start, NULL, unlim, unlim));
    BAD_ID(H5Scombine_hyperslab(id, H5S_SELECT_OR, start, NULL, count, NULL));
    BAD(H5Scombine_hyperslab(space_id, H5S_SELECT_OR, NULL, NULL, count, NULL));
    BAD(H5Scombine_hyperslab(space_id, H5S_SELECT_OR, start, NULL, NULL, NULL));
    BAD(H5Scombine_hyperslab(space_id, H5S_SELECT_APPEND, start, NULL, count, NULL));
    BAD(H5Scombine_hyperslab(space_id, H5S_SELECT_OR, start, zero, count, NULL));
    BAD_ID(H5Scombine_select(id, H5S_SELECT_OR, space_id));
    BAD_ID(H5Scombine_select(space_id, H5S_SELECT_OR, id));
    BAD(H5Scombine_select(space_id, H5S_SELECT_APPEND, space_id));
    BAD(H5Scombine_select(space_id, H5S_SELECT_OR, space2_id));
    BAD(H5Scombine_select(space_id, H5S_SELECT_OR, scalar_id));
    BAD_ID(H5Smodify_select(id, H5S_SELECT_OR, space_id));
    BAD_ID(H5Smodify_select(space_id, H5S_SELECT_OR, id));
    BAD(H5Smodify_select(space_id, H5S_SELECT_APPEND, space_id));
    BAD(H5Smodify_select(space_id, H5S_SELECT_OR, space2_id));
    BAD(H5Smodify_select(space_id, H5S_SELECT_OR, scalar_id));
    BAD_ID(H5Sis_regular_hyperslab(id));
    BAD(H5Sis_regular_hyperslab(space_id));
    BAD_ID(H5Sget_regular_hyperslab(id, start, NULL, count, NULL));
    BAD(H5Sget_regular_hyperslab(space_id, start, NULL, count, NULL));
    BAD_ID(H5Sget_select_hyper_nblocks(id));
    BAD(H5Sget_select_hyper_nblocks(space_id));
    BAD_ID(H5Sget_select_hyper_blocklist(id, 0, 1, blocks));
    BAD(H5Sget_select_hyper_blocklist(space_id, 0, 1, NULL));
    BAD(H5Sget_select_hyper_blocklist(space_id, 0, 1, blocks));
    H5Sselect_hyperslab(unlim_id, H5S_SELECT_SET, start, count, unlim, NULL);
    BAD(H5Sget_select_hyper_nblocks(unlim_id));
    BAD(H5Sget_select_hyper_blocklist(unlim_id, 0, 1, blocks));
    BAD(H5Sget_select_npoints(H5I_INVALID_HID));
    BAD(H5Sselect_hyperslab(space_id, H5S_SELECT_SET, far_start, NULL, count, NULL) < 0
            ? -1
            : H5Sselect_valid(space_id) - 1);
    H5Sselect_all(space_id);

    /* Points */
    BAD_ID(H5Sselect_elements(id, H5S_SELECT_SET, 1, coord));
    BAD(H5Sselect_elements(null_id, H5S_SELECT_SET, 1, coord));
    BAD(H5Sselect_elements(space_id, H5S_SELECT_SET, 1, NULL));
    BAD(H5Sselect_elements(space_id, H5S_SELECT_SET, 0, coord));
    BAD(H5Sselect_elements(space_id, H5S_SELECT_OR, 1, coord));
    BAD_ID(H5Sget_select_elem_npoints(id));
    BAD(H5Sget_select_elem_npoints(space_id));
    BAD_ID(H5Sget_select_elem_pointlist(id, 0, 1, blocks));
    BAD(H5Sget_select_elem_pointlist(space_id, 0, 1, NULL));
    BAD(H5Sget_select_elem_pointlist(space_id, 0, 1, blocks));

    /* Selection iterators */
    BAD_ID(H5Ssel_iter_create(id, 1, 0));
    BAD(H5Ssel_iter_create(space_id, 0, 0));
    BAD(H5Ssel_iter_create(space_id, 1, 0x100));
    BAD_ID(H5Ssel_iter_get_seq_list(id, 4, 4, &nseq, &nelmts, seq_off, seq_len));
    BAD_ID(H5Ssel_iter_reset(id, space_id));
    BAD_ID(H5Ssel_iter_close(id));
    iter_id = H5Ssel_iter_create(space_id, 1, 0);
    BAD(H5Ssel_iter_get_seq_list(iter_id, 4, 4, NULL, &nelmts, seq_off, seq_len));
    BAD(H5Ssel_iter_get_seq_list(iter_id, 4, 4, &nseq, NULL, seq_off, seq_len));
    BAD(H5Ssel_iter_get_seq_list(iter_id, 4, 4, &nseq, &nelmts, NULL, seq_len));
    BAD(H5Ssel_iter_get_seq_list(iter_id, 4, 4, &nseq, &nelmts, seq_off, NULL));
    BAD(H5Ssel_iter_reset(iter_id, type_id));
    H5Ssel_iter_close(iter_id);

#ifndef H5_NO_DEPRECATED_SYMBOLS
    BAD_ID(H5Sencode1(id, buf, &size));
#endif

    (void)hs1;
    (void)hs2;

    H5Sclose(space_id);
    H5Sclose(space2_id);
    H5Sclose(scalar_id);
    H5Sclose(null_id);
    H5Sclose(unlim_id);
    H5Tclose(type_id);
    H5Pclose(fapl_id);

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

    test_datatype();
    test_datatype_properties();
    test_datatype_composite();
    test_dataspace();

    if (nerrors_g) {
        printf("***** %d DATATYPE AND DATASPACE ARGUMENT TEST%s FAILED! *****\n", nerrors_g,
               nerrors_g > 1 ? "S" : "");
        exit(EXIT_FAILURE);
    }

    printf("All datatype and dataspace argument tests passed.\n");

    exit(EXIT_SUCCESS);
}
