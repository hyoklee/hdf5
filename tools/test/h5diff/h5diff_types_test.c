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
 * Purpose: Test that h5diff() finds the right number of differences in data
 *          of every native numeric type, with and without the options to
 *          ignore differences that are smaller than an absolute or a
 *          relative amount. The data is compared both in datasets of each
 *          type and in a dataset of a compound type with a member of each
 *          type, which are compared by different code.
 */

#include "H5private.h"
#include "h5tools.h"
#include "h5tools_utils.h"
#include "h5diff.h"

#define FILENAME1 "h5diff_types_test1.h5"
#define FILENAME2 "h5diff_types_test2.h5"

/* Number of elements in each dataset */
#define NELMTS_DATA 5

/* The values in the first and in the second file. The pairs are: both zero,
 * zero and not zero, two pairs with a different relative difference, and
 * equal.
 */
static const int values1_g[NELMTS_DATA] = {0, 0, 2, 3, 100};
static const int values2_g[NELMTS_DATA] = {0, 1, 3, 5, 100};

/* The number of differences between the values:
 *
 *  - without options: (0, 1), (2, 3) and (3, 5) differ
 *  - with an absolute difference of more than 1.5: (3, 5)
 *  - with a relative difference of more than 0.4: (2, 3) and (3, 5), and
 *    (0, 1) because there is no relative difference to zero
 *  - with both: (3, 5) and (0, 1)
 */
#define NDIFFS_DEFAULT 3
#define NDIFFS_DELTA   1
#define NDIFFS_PERCENT 3
#define NDIFFS_BOTH    2

#define DELTA   1.5
#define PERCENT 0.4

/* Floating-point values with NaNs. The pairs are: both NaN, a NaN in the
 * first file only, a NaN in the second file only, equal, and different.
 */
static const double nan_values1_g[NELMTS_DATA] = {(double)NAN, (double)NAN, 1.0, 1.0, 2.0};
static const double nan_values2_g[NELMTS_DATA] = {(double)NAN, 1.0, (double)NAN, 1.0, 3.0};

/* The number of differences between them: two NaNs are equal, a NaN and a
 * number differ whatever the options are, and (2, 3) is a difference of 1
 * and a relative difference of 0.5.
 */
#define NAN_NDIFFS_DEFAULT 3
#define NAN_NDIFFS_DELTA   2
#define NAN_NDIFFS_PERCENT 3
#define NAN_NDIFFS_BOTH    2

/* The real numeric types: name, C type and HDF5 native type */
#ifdef H5_HAVE__FLOAT16
#define FLOAT16_TYPE(X) X(float16, H5__Float16, H5T_NATIVE_FLOAT16)
#else
#define FLOAT16_TYPE(X)
#endif

#define FLOAT_TYPES(X)                                                                                       \
    FLOAT16_TYPE(X)                                                                                          \
    X(float, float, H5T_NATIVE_FLOAT)                                                                        \
    X(double, double, H5T_NATIVE_DOUBLE)                                                                     \
    X(ldouble, long double, H5T_NATIVE_LDOUBLE)

#define REAL_TYPES(X)                                                                                        \
    X(schar, signed char, H5T_NATIVE_SCHAR)                                                                  \
    X(uchar, unsigned char, H5T_NATIVE_UCHAR)                                                                \
    X(short, short, H5T_NATIVE_SHORT)                                                                        \
    X(ushort, unsigned short, H5T_NATIVE_USHORT)                                                             \
    X(int, int, H5T_NATIVE_INT)                                                                              \
    X(uint, unsigned, H5T_NATIVE_UINT)                                                                       \
    X(long, long, H5T_NATIVE_LONG)                                                                           \
    X(ulong, unsigned long, H5T_NATIVE_ULONG)                                                                \
    X(llong, long long, H5T_NATIVE_LLONG)                                                                    \
    X(ullong, unsigned long long, H5T_NATIVE_ULLONG)                                                         \
    FLOAT_TYPES(X)

/* The complex types: name, C type, HDF5 native type and macro that makes a value */
#ifdef H5_HAVE_COMPLEX_NUMBERS
#define COMPLEX_TYPES(X)                                                                                     \
    X(fcomplex, H5_float_complex, H5T_NATIVE_FLOAT_COMPLEX, H5_CMPLXF)                                       \
    X(dcomplex, H5_double_complex, H5T_NATIVE_DOUBLE_COMPLEX, H5_CMPLX)                                      \
    X(lcomplex, H5_ldouble_complex, H5T_NATIVE_LDOUBLE_COMPLEX, H5_CMPLXL)
#else
#define COMPLEX_TYPES(X)
#endif

/* A compound type with a member of each type */
typedef struct all_types_t {
#define X(name, ctype, htype) ctype m_##name;
    REAL_TYPES(X)
#undef X
#define X(name, ctype, htype, make) ctype m_##name;
    COMPLEX_TYPES(X)
#undef X
} all_types_t;

/* The number of types, which is also the number of members and of datasets of one type */
static const unsigned ntypes_g = 0
#define X(name, ctype, htype) +1
    REAL_TYPES(X)
#undef X
#define X(name, ctype, htype, make) +1
        COMPLEX_TYPES(X)
#undef X
    ;

/* The number of floating-point and complex types, each of which has a dataset with NaNs */
static const unsigned nnan_types_g = 0
#define X(name, ctype, htype) +1
    FLOAT_TYPES(X)
#undef X
#define X(name, ctype, htype, make) +1
        COMPLEX_TYPES(X)
#undef X
    ;

/* Datasets of the classes that are not numbers, with two elements each, and
 * the number of differences between the files without options, with an
 * absolute difference, with a relative difference and with both. The
 * options are for numbers, so they change nothing for most classes.
 * Bitfields and characters are compared as numbers: the bitfields differ
 * by 1 (0x0F and 0x0E), and the characters by 14 of 98 ('b' and 'p').
 */
#define NELMTS_OTHER 2

static const struct {
    const char *name;
    hsize_t     ndiffs[4];
} other_g[] = {
    {"/other/string", {1, 1, 1, 1}},   {"/other/vlstring", {1, 1, 1, 1}}, {"/other/bitfield", {1, 0, 0, 0}},
    {"/other/opaque", {1, 1, 1, 1}},   {"/other/enum", {1, 1, 1, 1}},     {"/other/array", {1, 1, 1, 1}},
    {"/other/vlen", {1, 1, 1, 1}},     {"/other/char", {1, 1, 0, 0}},
};

/*-------------------------------------------------------------------------
 * Function:    write_dataset
 *
 * Purpose:     Creates a one-dimensional dataset and writes it.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
write_dataset_n(hid_t file_id, const char *name, hid_t type_id, hsize_t nelmts, const void *buf)
{
    hsize_t dims[1]  = {nelmts};
    hid_t   space_id = H5I_INVALID_HID;
    hid_t   dset_id  = H5I_INVALID_HID;
    herr_t  ret      = FAIL;

    if ((space_id = H5Screate_simple(1, dims, NULL)) < 0)
        goto done;
    if ((dset_id = H5Dcreate2(file_id, name, type_id, space_id, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto done;
    if (H5Dwrite(dset_id, type_id, H5S_ALL, H5S_ALL, H5P_DEFAULT, buf) < 0)
        goto done;

    ret = SUCCEED;

done:
    if (dset_id >= 0 && H5Dclose(dset_id) < 0)
        ret = FAIL;
    if (space_id >= 0 && H5Sclose(space_id) < 0)
        ret = FAIL;

    return ret;
}

static herr_t
write_dataset(hid_t file_id, const char *name, hid_t type_id, const void *buf)
{
    return write_dataset_n(file_id, name, type_id, (hsize_t)NELMTS_DATA, buf);
}

/*-------------------------------------------------------------------------
 * Function:    create_other_datasets
 *
 * Purpose:     Creates a group with a dataset of each class that is not
 *              a number. The first element of each dataset is the same
 *              in the two files, and the second differs in one place.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
create_other_datasets(hid_t file_id, bool second_file)
{
    hid_t         group_id = H5I_INVALID_HID;
    hid_t         type_id  = H5I_INVALID_HID;
    herr_t        ret      = FAIL;
    char          strings[NELMTS_OTHER][8];
    const char   *vlstrings[NELMTS_OTHER];
    unsigned char bits[NELMTS_OTHER];
    unsigned char opaque[NELMTS_OTHER][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}};
    int           enums[NELMTS_OTHER];
    int           arrays[NELMTS_OTHER][3] = {{1, 2, 3}, {4, 5, 6}};
    int           seq1[2]                 = {1, 2};
    int           seq2[3]                 = {3, 4, 5};
    hvl_t         vlens[NELMTS_OTHER];
    char          chars[NELMTS_OTHER];
    hsize_t       array_dims[1] = {3};
    int           enum_value;

    if ((group_id = H5Gcreate2(file_id, "other", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto done;

    /* Fixed-length strings */
    memset(strings, 0, sizeof(strings));
    strcpy(strings[0], "same");
    strcpy(strings[1], second_file ? "abd" : "abc");
    if ((type_id = H5Tcopy(H5T_C_S1)) < 0)
        goto done;
    if (H5Tset_size(type_id, 8) < 0)
        goto done;
    if (write_dataset_n(group_id, "string", type_id, NELMTS_OTHER, strings) < 0)
        goto done;

    /* Variable-length strings */
    vlstrings[0] = "same";
    vlstrings[1] = second_file ? "xyw" : "xyz";
    if (H5Tset_size(type_id, H5T_VARIABLE) < 0)
        goto done;
    if (write_dataset_n(group_id, "vlstring", type_id, NELMTS_OTHER, vlstrings) < 0)
        goto done;
    if (H5Tclose(type_id) < 0)
        goto done;
    type_id = H5I_INVALID_HID;

    /* Bitfields */
    bits[0] = 0xAA;
    bits[1] = second_file ? 0x0E : 0x0F;
    if (write_dataset_n(group_id, "bitfield", H5T_NATIVE_B8, NELMTS_OTHER, bits) < 0)
        goto done;

    /* Opaque data */
    if (second_file)
        opaque[1][2] = 0;
    if ((type_id = H5Tcreate(H5T_OPAQUE, 4)) < 0)
        goto done;
    if (H5Tset_tag(type_id, "four bytes") < 0)
        goto done;
    if (write_dataset_n(group_id, "opaque", type_id, NELMTS_OTHER, opaque) < 0)
        goto done;
    if (H5Tclose(type_id) < 0)
        goto done;
    type_id = H5I_INVALID_HID;

    /* Enumerations */
    if ((type_id = H5Tenum_create(H5T_NATIVE_INT)) < 0)
        goto done;
    enum_value = 0;
    if (H5Tenum_insert(type_id, "RED", &enum_value) < 0)
        goto done;
    enum_value = 1;
    if (H5Tenum_insert(type_id, "GREEN", &enum_value) < 0)
        goto done;
    enum_value = 2;
    if (H5Tenum_insert(type_id, "BLUE", &enum_value) < 0)
        goto done;
    enums[0] = 0;
    enums[1] = second_file ? 2 : 1;
    if (write_dataset_n(group_id, "enum", type_id, NELMTS_OTHER, enums) < 0)
        goto done;
    if (H5Tclose(type_id) < 0)
        goto done;
    type_id = H5I_INVALID_HID;

    /* Arrays */
    if (second_file)
        arrays[1][1] = 0;
    if ((type_id = H5Tarray_create2(H5T_NATIVE_INT, 1, array_dims)) < 0)
        goto done;
    if (write_dataset_n(group_id, "array", type_id, NELMTS_OTHER, arrays) < 0)
        goto done;
    if (H5Tclose(type_id) < 0)
        goto done;
    type_id = H5I_INVALID_HID;

    /* Variable-length sequences */
    if (second_file)
        seq2[2] = 9;
    vlens[0].len = 2;
    vlens[0].p   = seq1;
    vlens[1].len = 3;
    vlens[1].p   = seq2;
    if ((type_id = H5Tvlen_create(H5T_NATIVE_INT)) < 0)
        goto done;
    if (write_dataset_n(group_id, "vlen", type_id, NELMTS_OTHER, vlens) < 0)
        goto done;
    if (H5Tclose(type_id) < 0)
        goto done;
    type_id = H5I_INVALID_HID;

    /* Characters */
    chars[0] = 'a';
    chars[1] = second_file ? 'p' : 'b';
    if (write_dataset_n(group_id, "char", H5T_NATIVE_CHAR, NELMTS_OTHER, chars) < 0)
        goto done;

    ret = SUCCEED;

done:
    if (type_id >= 0 && H5Tclose(type_id) < 0)
        ret = FAIL;
    if (group_id >= 0 && H5Gclose(group_id) < 0)
        ret = FAIL;

    return ret;
}

/*-------------------------------------------------------------------------
 * Function:    create_file
 *
 * Purpose:     Creates a file with a dataset of each type and a dataset
 *              of a compound type that has a member of each type, all
 *              with the given values.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
create_file(const char *filename, const int *values, const double *nan_values, bool second_file)
{
    all_types_t cmpd_buf[NELMTS_DATA];
    hid_t       file_id = H5I_INVALID_HID;
    hid_t       cmpd_id = H5I_INVALID_HID;
    herr_t      ret     = FAIL;
    int         i;

    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto done;
    if ((cmpd_id = H5Tcreate(H5T_COMPOUND, sizeof(all_types_t))) < 0)
        goto done;
    memset(cmpd_buf, 0, sizeof(cmpd_buf));

    /* A dataset of each real type, and a member of the compound type */
#define X(name, ctype, htype)                                                                                \
    {                                                                                                        \
        ctype buf[NELMTS_DATA];                                                                              \
                                                                                                             \
        for (i = 0; i < NELMTS_DATA; i++) {                                                                  \
            buf[i]           = (ctype)values[i];                                                             \
            cmpd_buf[i].m_##name = (ctype)values[i];                                                             \
        }                                                                                                    \
        if (write_dataset(file_id, #name, htype, buf) < 0)                                                   \
            goto done;                                                                                       \
        if (H5Tinsert(cmpd_id, #name, HOFFSET(all_types_t, m_##name), htype) < 0)                                \
            goto done;                                                                                       \
    }
    REAL_TYPES(X)
#undef X

    /* The same for each complex type. The imaginary parts are the same in both files. */
#define X(name, ctype, htype, make)                                                                          \
    {                                                                                                        \
        ctype buf[NELMTS_DATA];                                                                              \
                                                                                                             \
        for (i = 0; i < NELMTS_DATA; i++) {                                                                  \
            buf[i]           = make(values[i], 7);                                                           \
            cmpd_buf[i].m_##name = make(values[i], 7);                                                           \
        }                                                                                                    \
        if (write_dataset(file_id, #name, htype, buf) < 0)                                                   \
            goto done;                                                                                       \
        if (H5Tinsert(cmpd_id, #name, HOFFSET(all_types_t, m_##name), htype) < 0)                                \
            goto done;                                                                                       \
    }
    COMPLEX_TYPES(X)
#undef X

    if (write_dataset(file_id, "compound", cmpd_id, cmpd_buf) < 0)
        goto done;

    /* A dataset with NaNs of each floating-point and each complex type. The
     * imaginary parts are the same in both files. */
#define X(name, ctype, htype)                                                                                \
    {                                                                                                        \
        ctype buf[NELMTS_DATA];                                                                              \
                                                                                                             \
        for (i = 0; i < NELMTS_DATA; i++)                                                                    \
            buf[i] = (ctype)nan_values[i];                                                                   \
        if (write_dataset(file_id, "nan_" #name, htype, buf) < 0)                                            \
            goto done;                                                                                       \
    }
    FLOAT_TYPES(X)
#undef X
#define X(name, ctype, htype, make)                                                                          \
    {                                                                                                        \
        ctype buf[NELMTS_DATA];                                                                              \
                                                                                                             \
        for (i = 0; i < NELMTS_DATA; i++)                                                                    \
            buf[i] = make(nan_values[i], 7);                                                                 \
        if (write_dataset(file_id, "nan_" #name, htype, buf) < 0)                                            \
            goto done;                                                                                       \
    }
    COMPLEX_TYPES(X)
#undef X

    if (create_other_datasets(file_id, second_file) < 0)
        goto done;

    ret = SUCCEED;

done:
    if (cmpd_id >= 0 && H5Tclose(cmpd_id) < 0)
        ret = FAIL;
    if (file_id >= 0 && H5Fclose(file_id) < 0)
        ret = FAIL;

    return ret;
}

/*-------------------------------------------------------------------------
 * Function:    count_differences
 *
 * Purpose:     Compares an object, or every object when there is no name,
 *              of the two files and checks the number of differences.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
count_differences(const char *objname, bool use_delta, bool use_percent, hsize_t expected)
{
    diff_opt_t opts;
    hsize_t    nfound;

    /* The options that the h5diff tool starts with, in report mode */
    memset(&opts, 0, sizeof(opts));
    opts.do_nans     = 1;
    opts.mode_report = 1;
    if (use_delta) {
        opts.delta_bool = 1;
        opts.delta      = DELTA;
    }
    if (use_percent) {
        opts.percent_bool = 1;
        opts.percent      = PERCENT;
    }

    nfound = h5diff(FILENAME1, FILENAME2, objname, objname, &opts);
    fflush(stdout);

    if (opts.err_stat || nfound != expected) {
        fprintf(stderr, "*FAILED* %s%s%s: expected %" PRIuHSIZE " differences, found %" PRIuHSIZE "%s\n",
                objname ? objname : "all objects", use_delta ? ", delta" : "",
                use_percent ? ", percent" : "", expected, nfound, opts.err_stat ? ", with an error" : "");
        return 1;
    }

    return 0;
}

int
main(void)
{
    hsize_t nother_default = 0;
    hsize_t nother_both    = 0;
    size_t  u;
    int     nerrors = 0;

    h5tools_setprogname("h5diff_types_test");
    h5tools_init();

    if (create_file(FILENAME1, values1_g, nan_values1_g, false) < 0 ||
        create_file(FILENAME2, values2_g, nan_values2_g, true) < 0) {
        fprintf(stderr, "*FAILED* cannot create the test files\n");
        h5tools_close();
        return EXIT_FAILURE;
    }

    /* A dataset of each type */
#define X(name, ctype, htype)                                                                                \
    nerrors += count_differences("/" #name, false, false, NDIFFS_DEFAULT);                                   \
    nerrors += count_differences("/" #name, true, false, NDIFFS_DELTA);                                      \
    nerrors += count_differences("/" #name, false, true, NDIFFS_PERCENT);                                    \
    nerrors += count_differences("/" #name, true, true, NDIFFS_BOTH);
    REAL_TYPES(X)
#undef X
#define X(name, ctype, htype, make)                                                                          \
    nerrors += count_differences("/" #name, false, false, NDIFFS_DEFAULT);                                   \
    nerrors += count_differences("/" #name, true, false, NDIFFS_DELTA);                                      \
    nerrors += count_differences("/" #name, false, true, NDIFFS_PERCENT);                                    \
    nerrors += count_differences("/" #name, true, true, NDIFFS_BOTH);
    COMPLEX_TYPES(X)
#undef X

    /* The dataset with a member of each type */
    nerrors += count_differences("/compound", false, false, (hsize_t)ntypes_g * NDIFFS_DEFAULT);
    nerrors += count_differences("/compound", true, false, (hsize_t)ntypes_g * NDIFFS_DELTA);
    nerrors += count_differences("/compound", false, true, (hsize_t)ntypes_g * NDIFFS_PERCENT);
    nerrors += count_differences("/compound", true, true, (hsize_t)ntypes_g * NDIFFS_BOTH);

    /* The datasets with NaNs */
#define X(name, ctype, htype)                                                                                \
    nerrors += count_differences("/nan_" #name, false, false, NAN_NDIFFS_DEFAULT);                           \
    nerrors += count_differences("/nan_" #name, true, false, NAN_NDIFFS_DELTA);                              \
    nerrors += count_differences("/nan_" #name, false, true, NAN_NDIFFS_PERCENT);                            \
    nerrors += count_differences("/nan_" #name, true, true, NAN_NDIFFS_BOTH);
    FLOAT_TYPES(X)
#undef X
#define X(name, ctype, htype, make)                                                                          \
    nerrors += count_differences("/nan_" #name, false, false, NAN_NDIFFS_DEFAULT);                           \
    nerrors += count_differences("/nan_" #name, true, false, NAN_NDIFFS_DELTA);                              \
    nerrors += count_differences("/nan_" #name, false, true, NAN_NDIFFS_PERCENT);                            \
    nerrors += count_differences("/nan_" #name, true, true, NAN_NDIFFS_BOTH);
    COMPLEX_TYPES(X)
#undef X

    /* The datasets of the other classes */
    for (u = 0; u < NELMTS(other_g); u++) {
        nerrors += count_differences(other_g[u].name, false, false, other_g[u].ndiffs[0]);
        nerrors += count_differences(other_g[u].name, true, false, other_g[u].ndiffs[1]);
        nerrors += count_differences(other_g[u].name, false, true, other_g[u].ndiffs[2]);
        nerrors += count_differences(other_g[u].name, true, true, other_g[u].ndiffs[3]);
        nother_default += other_g[u].ndiffs[0];
        nother_both += other_g[u].ndiffs[3];
    }

    /* Every object in the files */
    nerrors += count_differences(NULL, false, false,
                                 (hsize_t)2 * ntypes_g * NDIFFS_DEFAULT +
                                     (hsize_t)nnan_types_g * NAN_NDIFFS_DEFAULT + nother_default);
    nerrors += count_differences(NULL, true, true,
                                 (hsize_t)2 * ntypes_g * NDIFFS_BOTH + (hsize_t)nnan_types_g * NAN_NDIFFS_BOTH +
                                     nother_both);

    h5tools_close();

    if (nerrors) {
        fprintf(stderr, "***** %d FAILURE%s! *****\n", nerrors, 1 == nerrors ? "" : "S");
        return EXIT_FAILURE;
    }

    HDremove(FILENAME1);
    HDremove(FILENAME2);

    puts("All h5diff datatype tests passed.");

    return EXIT_SUCCESS;
}
