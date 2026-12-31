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
 * Purpose: Test the routines that print file metadata for debugging, which
 *          the h5debug tool uses: object headers and their messages, the
 *          superblock, B-trees, heaps, chunk indexes, shared message tables
 *          and free-space managers.
 */

#define H5A_FRIEND  /* suppress error about including H5Apkg  */
#define H5B2_FRIEND /* suppress error about including H5B2pkg */
#define H5D_FRIEND  /* suppress error about including H5Dpkg  */
#define H5EA_FRIEND /* suppress error about including H5EApkg */
#define H5FA_FRIEND /* suppress error about including H5FApkg */
#define H5F_FRIEND  /* suppress error about including H5Fpkg  */
#define H5G_FRIEND  /* suppress error about including H5Gpkg  */
#define H5HF_FRIEND /* suppress error about including H5HFpkg */
#define H5O_FRIEND  /* suppress error about including H5Opkg  */
#define H5SM_FRIEND /* suppress error about including H5SMpkg */
#define H5T_FRIEND  /* suppress error about including H5Tpkg  */

#include "H5private.h"
#include "H5ACprivate.h"
#include "H5Apkg.h"
#include "H5B2pkg.h"
#include "H5CXprivate.h"
#include "H5Dpkg.h"
#include "H5EApkg.h"
#include "H5FApkg.h"
#include "H5Fpkg.h"
#include "H5FSprivate.h"
#include "H5Gpkg.h"
#include "H5HFpkg.h"
#include "H5HGprivate.h"
#include "H5HLprivate.h"
#include "H5Iprivate.h"
#include "H5Opkg.h"
#include "H5SMpkg.h"
#include "H5Tpkg.h"
#include "H5VLprivate.h"
#include "H5VMprivate.h"

#include "h5test.h"

/* Width of the field names in the output */
#define FWIDTH 50

/* The address of the object that owns a v2 B-tree, for B-trees of classes
 * that do not use it. The functions only check that it is defined, as
 * h5debug passes 0 when the user gives no address.
 */
#define NO_OBJ_ADDR ((haddr_t)0)

/* The most objects, datatypes and metadata blocks that a test keeps track of */
#define MAX_ADDRS 256
#define MAX_TYPES 32

static const char *FILENAME[] = {"mdebug_old", "mdebug_new", "mdebug_sohm", "mdebug_fspace", NULL};

/* File that the debugging output is written to */
#define OUTPUT_FILENAME "mdebug_out.txt"

/* A list of addresses in a file */
typedef struct addr_list_t {
    size_t  count;
    haddr_t addrs[MAX_ADDRS];
} addr_list_t;

/* The output file, and the position after the output that was checked last */
static FILE *out_g     = NULL;
static long  out_pos_g = 0;

/* Checks that a debugging routine succeeded and printed something */
#define CHECK_DUMP(call)                                                                                     \
    do {                                                                                                     \
        if ((call) < 0) {                                                                                    \
            H5_FAILED();                                                                                     \
            printf("    line %d: %s failed\n", __LINE__, #call);                                             \
            H5Eprint2(H5E_DEFAULT, stdout);                                                                  \
            goto error;                                                                                      \
        }                                                                                                    \
        if (ftell(out_g) <= out_pos_g) {                                                                     \
            H5_FAILED();                                                                                     \
            printf("    line %d: %s printed nothing\n", __LINE__, #call);                                    \
            goto error;                                                                                      \
        }                                                                                                    \
        out_pos_g = ftell(out_g);                                                                            \
    } while (0)

/*-------------------------------------------------------------------------
 * Function:    output_contains
 *
 * Purpose:     Checks whether the debugging output written so far contains
 *              the given text.
 *
 * Return:      true / false
 *-------------------------------------------------------------------------
 */
static bool
output_contains(const char *text)
{
    char  *buf   = NULL;
    long   size  = ftell(out_g);
    bool   found = false;
    size_t nread;

    if (size <= 0)
        return false;
    if (NULL == (buf = (char *)malloc((size_t)size + 1)))
        return false;

    fflush(out_g);
    rewind(out_g);
    nread      = fread(buf, 1, (size_t)size, out_g);
    buf[nread] = '\0';
    fseek(out_g, size, SEEK_SET);

    /* The output has no null characters, so it can be searched as a string */
    found = (NULL != strstr(buf, text));

    free(buf);

    return found;
}

/* Checks that the debugging output contains the given text */
#define CHECK_OUTPUT(text)                                                                                   \
    do {                                                                                                     \
        if (!output_contains(text)) {                                                                        \
            H5_FAILED();                                                                                     \
            printf("    line %d: '%s' is not in the output\n", __LINE__, (text));                            \
            goto error;                                                                                      \
        }                                                                                                    \
    } while (0)

/*-------------------------------------------------------------------------
 * Function:    find_signatures
 *
 * Purpose:     Searches the bytes of a file for a metadata signature and
 *              adds the addresses where it is found to a list.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
find_signatures(const char *filename, const char *sig, addr_list_t *list)
{
    FILE          *file = NULL;
    unsigned char *buf  = NULL;
    long           size;
    size_t         nread;
    size_t         u;

    list->count = 0;

    if (NULL == (file = fopen(filename, "rb")))
        return FAIL;
    if (fseek(file, 0, SEEK_END) < 0 || (size = ftell(file)) < 0)
        goto error;
    rewind(file);
    if (NULL == (buf = (unsigned char *)malloc((size_t)size + 1)))
        goto error;
    nread = fread(buf, 1, (size_t)size, file);

    for (u = 0; u + H5_SIZEOF_MAGIC <= nread; u++)
        if (0 == memcmp(buf + u, sig, H5_SIZEOF_MAGIC) && list->count < MAX_ADDRS)
            list->addrs[list->count++] = (haddr_t)u;

    free(buf);
    fclose(file);

    return SUCCEED;

error:
    free(buf);
    fclose(file);
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    read_file_bytes
 *
 * Purpose:     Reads bytes at an address of a file.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
read_file_bytes(const char *filename, haddr_t addr, unsigned char *buf, size_t size)
{
    FILE  *file = NULL;
    herr_t ret  = SUCCEED;

    if (NULL == (file = fopen(filename, "rb")))
        return FAIL;
    if (fseek(file, (long)addr, SEEK_SET) < 0 || fread(buf, 1, size, file) != size)
        ret = FAIL;
    fclose(file);

    return ret;
}

/*-------------------------------------------------------------------------
 * Function:    create_types
 *
 * Purpose:     Creates datatypes of every class, with properties that are
 *              not the default where there are any.
 *
 * Return:      The number of datatypes, or a negative value on failure
 *-------------------------------------------------------------------------
 */
static int
create_types(hid_t *types)
{
    typedef struct {
        int    a;
        double b[3];
        char  *c;
    } cmpd_t;
    hsize_t dims[2]  = {2, 3};
    hsize_t dims1[1] = {3};
    hid_t   tid;
    hid_t   array_tid;
    hid_t   str_tid;
    int     n = 0;
    int     value;

    /* Integers */
    if ((types[n++] = H5Tcopy(H5T_NATIVE_INT)) < 0)
        return -1;
    if ((tid = types[n++] = H5Tcopy(H5T_STD_U16BE)) < 0)
        return -1;
    if (H5Tset_precision(tid, (size_t)12) < 0 || H5Tset_offset(tid, (size_t)2) < 0 ||
        H5Tset_pad(tid, H5T_PAD_ONE, H5T_PAD_BACKGROUND) < 0)
        return -1;

    /* Floating-point numbers */
    if ((types[n++] = H5Tcopy(H5T_NATIVE_DOUBLE)) < 0)
        return -1;
    if ((tid = types[n++] = H5Tcopy(H5T_IEEE_F32BE)) < 0)
        return -1;
    if (H5Tset_fields(tid, (size_t)31, (size_t)20, (size_t)11, (size_t)0, (size_t)20) < 0 ||
        H5Tset_ebias(tid, (size_t)1023) < 0 || H5Tset_norm(tid, H5T_NORM_MSBSET) < 0 ||
        H5Tset_inpad(tid, H5T_PAD_ONE) < 0)
        return -1;
    if ((tid = types[n++] = H5Tcopy(H5T_IEEE_F64LE)) < 0)
        return -1;
    if (H5Tset_norm(tid, H5T_NORM_NONE) < 0)
        return -1;

    /* Complex numbers */
    if ((types[n++] = H5Tcopy(H5T_COMPLEX_IEEE_F64LE)) < 0)
        return -1;

    /* Time */
    if ((types[n++] = H5Tcopy(H5T_UNIX_D32LE)) < 0)
        return -1;

    /* Bit field */
    if ((types[n++] = H5Tcopy(H5T_STD_B16BE)) < 0)
        return -1;

    /* Strings */
    if ((tid = types[n++] = H5Tcopy(H5T_C_S1)) < 0)
        return -1;
    if (H5Tset_size(tid, (size_t)8) < 0)
        return -1;
    if ((tid = types[n++] = H5Tcopy(H5T_C_S1)) < 0)
        return -1;
    if (H5Tset_size(tid, (size_t)6) < 0 || H5Tset_strpad(tid, H5T_STR_NULLPAD) < 0 ||
        H5Tset_cset(tid, H5T_CSET_UTF8) < 0)
        return -1;
    if ((tid = types[n++] = H5Tcopy(H5T_FORTRAN_S1)) < 0)
        return -1;
    if (H5Tset_size(tid, (size_t)4) < 0)
        return -1;
    if ((str_tid = types[n++] = H5Tcopy(H5T_C_S1)) < 0)
        return -1;
    if (H5Tset_size(str_tid, H5T_VARIABLE) < 0)
        return -1;

    /* Opaque */
    if ((tid = types[n++] = H5Tcreate(H5T_OPAQUE, (size_t)5)) < 0)
        return -1;
    if (H5Tset_tag(tid, "opaque tag") < 0)
        return -1;

    /* Enumeration */
    if ((tid = types[n++] = H5Tenum_create(H5T_NATIVE_INT)) < 0)
        return -1;
    value = 1;
    if (H5Tenum_insert(tid, "RED", &value) < 0)
        return -1;
    value = 2;
    if (H5Tenum_insert(tid, "GREEN", &value) < 0)
        return -1;

    /* Arrays */
    if ((types[n++] = H5Tarray_create2(H5T_NATIVE_SHORT, 2, dims)) < 0)
        return -1;
    if ((array_tid = types[n++] = H5Tarray_create2(H5T_NATIVE_DOUBLE, 1, dims1)) < 0)
        return -1;

    /* Variable-length sequence */
    if ((types[n++] = H5Tvlen_create(H5T_NATIVE_INT)) < 0)
        return -1;

    /* References */
    if ((types[n++] = H5Tcopy(H5T_STD_REF_OBJ)) < 0)
        return -1;
    if ((types[n++] = H5Tcopy(H5T_STD_REF_DSETREG)) < 0)
        return -1;
    if ((types[n++] = H5Tcopy(H5T_STD_REF)) < 0)
        return -1;

    /* Compound, with members that are an array and a variable-length string */
    if ((tid = types[n++] = H5Tcreate(H5T_COMPOUND, sizeof(cmpd_t))) < 0)
        return -1;
    if (H5Tinsert(tid, "a", HOFFSET(cmpd_t, a), H5T_NATIVE_INT) < 0 ||
        H5Tinsert(tid, "b", HOFFSET(cmpd_t, b), array_tid) < 0 ||
        H5Tinsert(tid, "c", HOFFSET(cmpd_t, c), str_tid) < 0)
        return -1;

    return n;
}

/*-------------------------------------------------------------------------
 * Function:    visit_cb
 *
 * Purpose:     Adds the address of an object to a list.
 *
 * Return:      H5_ITER_CONT / H5_ITER_ERROR
 *-------------------------------------------------------------------------
 */
static herr_t
visit_cb(hid_t obj_id, const char H5_ATTR_UNUSED *name, const H5O_info2_t *info, void *op_data)
{
    addr_list_t *list = (addr_list_t *)op_data;
    haddr_t      addr = HADDR_UNDEF;

    if (H5VLnative_token_to_addr(obj_id, info->token, &addr) < 0)
        return H5_ITER_ERROR;
    if (list->count < MAX_ADDRS)
        list->addrs[list->count++] = addr;

    return H5_ITER_CONT;
}

/*-------------------------------------------------------------------------
 * Function:    create_objects
 *
 * Purpose:     Creates objects whose headers hold as many kinds of
 *              messages as possible: committed datatypes of every class,
 *              datasets with every layout, filters, fill values, external
 *              files and attributes, and groups with every kind of link.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
create_objects(hid_t file_id, bool new_format)
{
    hid_t   types[MAX_TYPES];
    hid_t   space_id  = H5I_INVALID_HID;
    hid_t   space2_id = H5I_INVALID_HID;
    hid_t   dcpl_id   = H5I_INVALID_HID;
    hid_t   gcpl_id   = H5I_INVALID_HID;
    hid_t   dset_id   = H5I_INVALID_HID;
    hid_t   group_id  = H5I_INVALID_HID;
    hid_t   attr_id   = H5I_INVALID_HID;
    hsize_t dims[1]   = {8};
    hsize_t max1[1]   = {H5S_UNLIMITED};
    hsize_t chunk1[1] = {4};
    hsize_t dims2[2]  = {8, 8};
    hsize_t max2[2]   = {H5S_UNLIMITED, H5S_UNLIMITED};
    hsize_t chunk2[2] = {4, 4};
    int     data[8]   = {0, 1, 2, 3, 4, 5, 6, 7};
    int     fill      = -1;
    char    name[32];
    int     ntypes;
    int     i;

    for (i = 0; i < MAX_TYPES; i++)
        types[i] = H5I_INVALID_HID;

    /* Committed datatypes */
    if ((ntypes = create_types(types)) < 0)
        TEST_ERROR;
    for (i = 0; i < ntypes; i++) {
        snprintf(name, sizeof(name), "type%d", i);
        if (H5Tcommit2(file_id, name, types[i], H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    if ((space_id = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;

    /* Contiguous dataset with a fill value, a comment and attributes */
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_fill_value(dcpl_id, H5T_NATIVE_INT, &fill) < 0)
        TEST_ERROR;
    if (H5Pset_fill_time(dcpl_id, H5D_FILL_TIME_ALLOC) < 0)
        TEST_ERROR;
    if (H5Pset_alloc_time(dcpl_id, H5D_ALLOC_TIME_EARLY) < 0)
        TEST_ERROR;
    if (new_format && H5Pset_attr_creation_order(dcpl_id, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, "contiguous", H5T_NATIVE_INT, space_id, H5P_DEFAULT, dcpl_id,
                              H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(dset_id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Oset_comment(dset_id, "a comment") < 0)
        TEST_ERROR;
    for (i = 0; i < 3; i++) {
        snprintf(name, sizeof(name), "attr%d", i);
        if ((attr_id = H5Acreate2(dset_id, name, H5T_NATIVE_INT, space_id, H5P_DEFAULT, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Awrite(attr_id, H5T_NATIVE_INT, data) < 0)
            TEST_ERROR;
        if (H5Aclose(attr_id) < 0)
            TEST_ERROR;
    }
    /* An attribute of a committed datatype, which is shared */
    if ((attr_id = H5Acreate2(dset_id, "shared_type", types[0], space_id, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Aclose(attr_id) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;

    /* A second link to the dataset */
    if (H5Lcreate_hard(file_id, "contiguous", file_id, "hard_link", H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;

    /* Compact dataset */
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_layout(dcpl_id, H5D_COMPACT) < 0)
        TEST_ERROR;
    if ((dset_id =
             H5Dcreate2(file_id, "compact", H5T_NATIVE_INT, space_id, H5P_DEFAULT, dcpl_id, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(dset_id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;

    /* Dataset stored in external files */
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_external(dcpl_id, "mdebug_ext1.data", (off_t)0, (hsize_t)16) < 0)
        TEST_ERROR;
    if (H5Pset_external(dcpl_id, "mdebug_ext2.data", (off_t)8, (hsize_t)16) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, "external", H5T_NATIVE_INT, space_id, H5P_DEFAULT, dcpl_id,
                              H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;

    /* Chunked dataset with filters and without the time it was modified */
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl_id, 1, chunk1) < 0)
        TEST_ERROR;
    if (H5Pset_shuffle(dcpl_id) < 0)
        TEST_ERROR;
    if (H5Pset_fletcher32(dcpl_id) < 0)
        TEST_ERROR;
    if (H5Pset_obj_track_times(dcpl_id, false) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, "filtered", H5T_NATIVE_INT, space_id, H5P_DEFAULT, dcpl_id,
                              H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(dset_id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;

    /* Chunked datasets with one and two unlimited dimensions */
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl_id, 1, chunk1) < 0)
        TEST_ERROR;
    if ((space2_id = H5Screate_simple(1, dims, max1)) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, "unlimited1", H5T_NATIVE_INT, space2_id, H5P_DEFAULT, dcpl_id,
                              H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(dset_id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Sclose(space2_id) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl_id, 2, chunk2) < 0)
        TEST_ERROR;
    if ((space2_id = H5Screate_simple(2, dims2, max2)) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, "unlimited2", H5T_NATIVE_INT, space2_id, H5P_DEFAULT, dcpl_id,
                              H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Sclose(space2_id) < 0)
        TEST_ERROR;
    space2_id = H5I_INVALID_HID;
    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;

    if (new_format) {
        /* Virtual dataset */
        if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
            TEST_ERROR;
        if (H5Pset_virtual(dcpl_id, space_id, "mdebug_source.h5", "source", space_id) < 0)
            TEST_ERROR;
        if ((dset_id = H5Dcreate2(file_id, "virtual", H5T_NATIVE_INT, space_id, H5P_DEFAULT, dcpl_id,
                                  H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Dclose(dset_id) < 0)
            TEST_ERROR;
        if (H5Pclose(dcpl_id) < 0)
            TEST_ERROR;
    }

    /* Group with a hint for the links, and soft and external links */
    if ((gcpl_id = H5Pcreate(H5P_GROUP_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_est_link_info(gcpl_id, 4, 12) < 0)
        TEST_ERROR;
    if (new_format && H5Pset_link_creation_order(gcpl_id, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if ((group_id = H5Gcreate2(file_id, "group", H5P_DEFAULT, gcpl_id, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Lcreate_soft("/contiguous", group_id, "soft", H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;
    if (H5Lcreate_external("mdebug_other.h5", "/object", group_id, "external", H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;
    if (H5Lcreate_hard(file_id, "compact", group_id, "hard", H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;
    if (H5Gclose(group_id) < 0)
        TEST_ERROR;
    if (H5Pclose(gcpl_id) < 0)
        TEST_ERROR;

    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    for (i = 0; i < ntypes; i++)
        if (H5Tclose(types[i]) < 0)
            TEST_ERROR;

    return SUCCEED;

error:
    H5E_BEGIN_TRY
    {
        for (i = 0; i < MAX_TYPES; i++)
            H5Tclose(types[i]);
        H5Aclose(attr_id);
        H5Gclose(group_id);
        H5Dclose(dset_id);
        H5Pclose(gcpl_id);
        H5Pclose(dcpl_id);
        H5Sclose(space2_id);
        H5Sclose(space_id);
    }
    H5E_END_TRY
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    test_datatypes
 *
 * Purpose:     Prints datatypes of every class with H5T_debug().
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_datatypes(void)
{
    hid_t  types[MAX_TYPES];
    H5T_t *dt;
    int    ntypes = 0;
    int    i;

    TESTING("printing datatypes");

    for (i = 0; i < MAX_TYPES; i++)
        types[i] = H5I_INVALID_HID;

    if ((ntypes = create_types(types)) < 0)
        TEST_ERROR;

    for (i = 0; i < ntypes; i++) {
        if (NULL == (dt = (H5T_t *)H5I_object_verify(types[i], H5I_DATATYPE)))
            TEST_ERROR;
        CHECK_DUMP(H5T_debug(dt, out_g));
    }

    /* A predefined datatype, which is immutable */
    if (NULL == (dt = (H5T_t *)H5I_object_verify(H5T_NATIVE_INT, H5I_DATATYPE)))
        TEST_ERROR;
    CHECK_DUMP(H5T_debug(dt, out_g));

    CHECK_OUTPUT("RED");
    CHECK_OUTPUT("opaque tag");

    for (i = 0; i < ntypes; i++)
        if (H5Tclose(types[i]) < 0)
            TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        for (i = 0; i < MAX_TYPES; i++)
            H5Tclose(types[i]);
    }
    H5E_END_TRY
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_object_headers
 *
 * Purpose:     Prints the superblock, the superblock extension and the
 *              header of every object in a file whose format is at least
 *              the given version.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_object_headers(hid_t fapl_id, H5F_libver_t low)
{
    bool         new_format     = (H5F_LIBVER_LATEST == low);
    H5CX_node_t  api_ctx        = {{0}, NULL};
    bool         api_ctx_pushed = false;
    hid_t        file_id        = H5I_INVALID_HID;
    hid_t        fapl2_id       = H5I_INVALID_HID;
    hid_t        fcpl_id        = H5I_INVALID_HID;
    H5AC_ring_t  orig_ring      = H5AC_RING_INV;
    H5F_t       *f;
    addr_list_t *objects = NULL;
    char         filename[1024];
    size_t       u;

    if (H5F_LIBVER_EARLIEST == low)
        TESTING_2("printing object headers with the earliest file format");
    else if (new_format)
        TESTING_2("printing object headers with the latest file format");
    else
        TESTING_2("printing object headers with the 1.8 file format");

    if (NULL == (objects = (addr_list_t *)calloc((size_t)1, sizeof(addr_list_t))))
        TEST_ERROR;

    h5_fixname(FILENAME[new_format ? 1 : 0], fapl_id, filename, sizeof(filename));

    if ((fapl2_id = H5Pcopy(fapl_id)) < 0)
        TEST_ERROR;
    if ((fcpl_id = H5Pcreate(H5P_FILE_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_libver_bounds(fapl2_id, low, H5F_LIBVER_LATEST) < 0)
        TEST_ERROR;
    if (new_format) {
        /* The superblock extension has the file space information */
        if (H5Pset_file_space_strategy(fcpl_id, H5F_FSPACE_STRATEGY_FSM_AGGR, true, (hsize_t)1) < 0)
            TEST_ERROR;
    }
    else {
        /* With the 1.8 file format, the superblock extension has the B-tree ranks. With
         * the earliest file format they are in the superblock, which has no extension.
         */
        if (H5Pset_sym_k(fcpl_id, 8, 2) < 0)
            TEST_ERROR;
        if (H5Pset_istore_k(fcpl_id, 16) < 0)
            TEST_ERROR;
    }

    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, fcpl_id, fapl2_id)) < 0)
        TEST_ERROR;
    if (create_objects(file_id, new_format) < 0)
        TEST_ERROR;
    if (H5Fflush(file_id, H5F_SCOPE_GLOBAL) < 0)
        TEST_ERROR;

    /* The addresses of all the objects */
    if (H5Ovisit3(file_id, H5_INDEX_NAME, H5_ITER_NATIVE, visit_cb, objects, H5O_INFO_BASIC) < 0)
        TEST_ERROR;
    if (objects->count < 10)
        TEST_ERROR;

    if (NULL == (f = (H5F_t *)H5VL_object_verify(file_id, H5I_FILE)))
        TEST_ERROR;

    /* The debugging routines are internal, so they need an API context */
    if (H5CX_push(&api_ctx) < 0)
        TEST_ERROR;
    api_ctx_pushed = true;
    if (H5AC_ignore_tags(f) < 0)
        TEST_ERROR;

    CHECK_DUMP(H5F_debug(f, out_g, 0, FWIDTH));

    /* The superblock extension is in its own metadata cache ring */
    if (H5_addr_defined(f->shared->sblock->ext_addr)) {
        H5AC_set_ring(H5AC_RING_SBE, &orig_ring);
        CHECK_DUMP(H5O_debug(f, f->shared->sblock->ext_addr, out_g, 0, FWIDTH));
        H5AC_set_ring(orig_ring, NULL);
    }
    else if (H5F_LIBVER_EARLIEST != low)
        TEST_ERROR;

    for (u = 0; u < objects->count; u++)
        CHECK_DUMP(H5O_debug(f, objects->addrs[u], out_g, 3, FWIDTH));

    H5CX_pop(false);
    api_ctx_pushed = false;

    /* Some of the text that the messages are printed with */
    CHECK_OUTPUT("a comment");
    CHECK_OUTPUT("mdebug_ext1.data");
    CHECK_OUTPUT("mdebug_other.h5");
    CHECK_OUTPUT("opaque tag");
    if (new_format)
        CHECK_OUTPUT("mdebug_source.h5");

    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fcpl_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fapl2_id) < 0)
        TEST_ERROR;
    free(objects);

    PASSED();
    return 0;

error:
    if (api_ctx_pushed)
        H5CX_pop(false);
    H5E_BEGIN_TRY
    {
        H5Fclose(file_id);
        H5Pclose(fcpl_id);
        H5Pclose(fapl2_id);
    }
    H5E_END_TRY
    free(objects);
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    decode_addr
 *
 * Purpose:     Decodes an 8-byte little-endian file address.
 *
 * Return:      The address
 *-------------------------------------------------------------------------
 */
static haddr_t
decode_addr(const unsigned char *p)
{
    haddr_t addr = 0;
    int     i;

    for (i = 7; i >= 0; i--)
        addr = (addr << 8) | p[i];

    return addr;
}

/*-------------------------------------------------------------------------
 * Function:    dump_bt2
 *
 * Purpose:     Prints the header of a v2 B-tree, its root node and, when
 *              the root is an internal node, the first child of the root.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
dump_bt2(H5F_t *f, haddr_t addr, const H5B2_class_t *cls, haddr_t obj_addr)
{
    H5B2_hdr_t      *hdr      = NULL;
    H5B2_internal_t *internal = NULL;
    H5B2_node_ptr_t  root;
    H5B2_node_ptr_t  child;
    uint16_t         depth;

    CHECK_DUMP(H5B2__hdr_debug(f, addr, out_g, 0, FWIDTH, cls, obj_addr));

    /* Look up where the nodes are, like the debugging routines do */
    if (NULL == (hdr = H5B2__hdr_protect(f, addr, f, H5AC__READ_ONLY_FLAG)))
        TEST_ERROR;
    root            = hdr->root;
    depth           = hdr->depth;
    child.addr      = HADDR_UNDEF;
    child.node_nrec = 0;
    if (depth > 0) {
        if (NULL == (internal = H5B2__protect_internal(hdr, NULL, &root, depth, false, H5AC__READ_ONLY_FLAG)))
            TEST_ERROR;
        child = internal->node_ptrs[0];
        if (H5AC_unprotect(f, H5AC_BT2_INT, root.addr, internal, H5AC__NO_FLAGS_SET) < 0)
            TEST_ERROR;
        internal = NULL;
    }
    if (H5B2__hdr_unprotect(hdr, H5AC__NO_FLAGS_SET) < 0)
        TEST_ERROR;
    hdr = NULL;

    if (!H5_addr_defined(root.addr))
        TEST_ERROR;

    if (depth > 0) {
        CHECK_DUMP(
            H5B2__int_debug(f, root.addr, out_g, 0, FWIDTH, cls, addr, root.node_nrec, depth, obj_addr));
        if (depth > 1)
            CHECK_DUMP(H5B2__int_debug(f, child.addr, out_g, 3, FWIDTH, cls, addr, child.node_nrec,
                                       (unsigned)(depth - 1), obj_addr));
        else
            CHECK_DUMP(
                H5B2__leaf_debug(f, child.addr, out_g, 3, FWIDTH, cls, addr, child.node_nrec, obj_addr));
    }
    else
        CHECK_DUMP(H5B2__leaf_debug(f, root.addr, out_g, 0, FWIDTH, cls, addr, root.node_nrec, obj_addr));

    return SUCCEED;

error:
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    dump_fheap
 *
 * Purpose:     Prints the header of a fractal heap, its root block, the
 *              first direct block when
 *              the root is an indirect block, and the v2 B-tree that
 *              tracks the huge objects when there is one.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
dump_fheap(H5F_t *f, haddr_t addr)
{
    H5HF_hdr_t         *hdr    = NULL;
    H5HF_indirect_t    *iblock = NULL;
    const H5B2_class_t *huge_cls;
    haddr_t             root_addr;
    haddr_t             dblock_addr = HADDR_UNDEF;
    haddr_t             huge_addr;
    size_t              start_size;
    unsigned            nrows;
    bool                did_protect = false;

    CHECK_DUMP(H5HF_hdr_debug(f, addr, out_g, 0, FWIDTH));

    if (NULL == (hdr = H5HF__hdr_protect(f, addr, H5AC__READ_ONLY_FLAG)))
        TEST_ERROR;
    root_addr  = hdr->man_dtable.table_addr;
    nrows      = hdr->man_dtable.curr_root_rows;
    start_size = (size_t)hdr->man_dtable.cparam.start_block_size;
    huge_addr  = hdr->huge_bt2_addr;
    if (hdr->huge_ids_direct)
        huge_cls = (hdr->filter_len > 0) ? H5HF_HUGE_BT2_FILT_DIR : H5HF_HUGE_BT2_DIR;
    else
        huge_cls = (hdr->filter_len > 0) ? H5HF_HUGE_BT2_FILT_INDIR : H5HF_HUGE_BT2_INDIR;
    if (nrows > 0) {
        if (NULL == (iblock = H5HF__man_iblock_protect(hdr, root_addr, nrows, NULL, 0, false,
                                                       H5AC__READ_ONLY_FLAG, &did_protect)))
            TEST_ERROR;
        dblock_addr = iblock->ents[0].addr;
        if (H5HF__man_iblock_unprotect(iblock, H5AC__NO_FLAGS_SET, did_protect) < 0)
            TEST_ERROR;
        iblock = NULL;
    }
    if (H5AC_unprotect(f, H5AC_FHEAP_HDR, addr, hdr, H5AC__NO_FLAGS_SET) < 0)
        TEST_ERROR;
    hdr = NULL;

    if (H5_addr_defined(root_addr)) {
        if (nrows > 0) {
            CHECK_DUMP(H5HF_iblock_debug(f, root_addr, out_g, 0, FWIDTH, addr, nrows));
            if (H5_addr_defined(dblock_addr))
                CHECK_DUMP(H5HF_dblock_debug(f, dblock_addr, out_g, 3, FWIDTH, addr, start_size));
        }
        else
            CHECK_DUMP(H5HF_dblock_debug(f, root_addr, out_g, 0, FWIDTH, addr, start_size));
    }

    if (H5_addr_defined(huge_addr))
        if (dump_bt2(f, huge_addr, huge_cls, NO_OBJ_ADDR) < 0)
            TEST_ERROR;

    return SUCCEED;

error:
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    dump_chunk_index
 *
 * Purpose:     Prints the chunk index of a dataset: a v1 B-tree, a v2
 *              B-tree, an extensible array or a fixed array.
 *
 * Return:      SUCCEED / FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
dump_chunk_index(H5F_t *f, const char *filename, hid_t dset_id)
{
    H5D_t        *dset;
    haddr_t       idx_addr;
    haddr_t       obj_addr;
    bool          filtered;
    unsigned char buf[512];

    if (NULL == (dset = (H5D_t *)H5VL_object_verify(dset_id, H5I_DATASET)))
        TEST_ERROR;
    idx_addr = dset->shared->layout.storage.u.chunk.idx_addr;
    obj_addr = dset->oloc.addr;
    filtered = (dset->shared->dcpl_cache.pline.nused > 0);
    if (!H5_addr_defined(idx_addr))
        TEST_ERROR;

    switch (dset->shared->layout.u.chunk.idx_type) {
        case H5D_CHUNK_IDX_BTREE: {
            uint32_t dim[H5O_LAYOUT_NDIMS];
            unsigned ndims = dset->shared->layout.u.chunk.ndims - 1;
            unsigned u;

            for (u = 0; u < ndims; u++)
                dim[u] = (uint32_t)dset->shared->layout.u.chunk.dim[u];
            dim[ndims] = 0;
            CHECK_DUMP(H5D_btree_debug(f, idx_addr, out_g, 0, FWIDTH, ndims, dim));
            break;
        }

        case H5D_CHUNK_IDX_BT2:
            if (dump_bt2(f, idx_addr, filtered ? H5D_BT2_FILT : H5D_BT2, obj_addr) < 0)
                TEST_ERROR;
            break;

        case H5D_CHUNK_IDX_EARRAY: {
            const H5EA_class_t *cls = filtered ? H5EA_CLS_FILT_CHUNK : H5EA_CLS_CHUNK;
            haddr_t             iblock_addr;
            haddr_t             dblock_addr;
            haddr_t             sblock_addr;
            size_t              raw_elmt_size;
            size_t              idx_blk_elmts;
            size_t              dblk_min_elmts;
            size_t              sblk_min_ptrs;
            size_t              offset;
            unsigned            sblk_idx;

            CHECK_DUMP(H5EA__hdr_debug(f, idx_addr, out_g, 0, FWIDTH, cls, obj_addr));

            /* The header has the creation parameters after the signature, version and class,
             * then six statistics and the address of the index block
             */
            if (read_file_bytes(filename, idx_addr, buf, (size_t)68) < 0)
                TEST_ERROR;
            raw_elmt_size  = buf[6];
            idx_blk_elmts  = buf[8];
            dblk_min_elmts = buf[9];
            sblk_min_ptrs  = buf[10];
            iblock_addr    = decode_addr(buf + 12 + 6 * 8);
            if (!H5_addr_defined(iblock_addr))
                TEST_ERROR;
            CHECK_DUMP(H5EA__iblock_debug(f, iblock_addr, out_g, 0, FWIDTH, cls, idx_addr, obj_addr));

            /* The index block has the signature, version, class and header address, then
             * elements, addresses of data blocks and addresses of super blocks
             */
            offset = 4 + 1 + 1 + 8 + idx_blk_elmts * raw_elmt_size;
            if (offset + 2 * (sblk_min_ptrs - 1) * 8 + 8 > sizeof(buf))
                TEST_ERROR;
            if (read_file_bytes(filename, iblock_addr, buf, sizeof(buf)) < 0)
                TEST_ERROR;
            dblock_addr = decode_addr(buf + offset);
            sblock_addr = decode_addr(buf + offset + 2 * (sblk_min_ptrs - 1) * 8);
            if (!H5_addr_defined(dblock_addr) || !H5_addr_defined(sblock_addr))
                TEST_ERROR;
            CHECK_DUMP(H5EA__dblock_debug(f, dblock_addr, out_g, 0, FWIDTH, cls, idx_addr, dblk_min_elmts,
                                          obj_addr));

            /* The first super blocks have their data block addresses in the index block */
            sblk_idx = 2 * H5VM_log2_of2((uint32_t)sblk_min_ptrs);
            CHECK_DUMP(
                H5EA__sblock_debug(f, sblock_addr, out_g, 0, FWIDTH, cls, idx_addr, sblk_idx, obj_addr));
            break;
        }

        case H5D_CHUNK_IDX_FARRAY: {
            const H5FA_class_t *cls = filtered ? H5FA_CLS_FILT_CHUNK : H5FA_CLS_CHUNK;
            haddr_t             dblock_addr;

            CHECK_DUMP(H5FA__hdr_debug(f, idx_addr, out_g, 0, FWIDTH, cls, obj_addr));

            /* The header has the signature, version, class, two creation parameters, the
             * number of elements and the address of the data block
             */
            if (read_file_bytes(filename, idx_addr, buf, (size_t)24) < 0)
                TEST_ERROR;
            dblock_addr = decode_addr(buf + 16);
            if (!H5_addr_defined(dblock_addr))
                TEST_ERROR;
            CHECK_DUMP(H5FA__dblock_debug(f, dblock_addr, out_g, 0, FWIDTH, cls, idx_addr, obj_addr));
            break;
        }

        case H5D_CHUNK_IDX_SINGLE:
        case H5D_CHUNK_IDX_NONE:
        case H5D_CHUNK_IDX_NTYPES:
        default:
            TEST_ERROR;
    }

    return SUCCEED;

error:
    return FAIL;
}

/*-------------------------------------------------------------------------
 * Function:    create_chunked_dataset
 *
 * Purpose:     Creates a chunked dataset of integers with many chunks and
 *              writes all of it.
 *
 * Return:      The dataset ID, or H5I_INVALID_HID on failure
 *-------------------------------------------------------------------------
 */
static hid_t
create_chunked_dataset(hid_t file_id, const char *name, int rank, const hsize_t *dims, const hsize_t *maxdims,
                       const hsize_t *chunk, bool filtered)
{
    hid_t   space_id = H5I_INVALID_HID;
    hid_t   dcpl_id  = H5I_INVALID_HID;
    hid_t   dset_id  = H5I_INVALID_HID;
    int    *data     = NULL;
    hsize_t nelmts   = 1;
    hsize_t u;
    int     i;

    for (i = 0; i < rank; i++)
        nelmts *= dims[i];
    if (NULL == (data = (int *)malloc((size_t)nelmts * sizeof(int))))
        TEST_ERROR;
    for (u = 0; u < nelmts; u++)
        data[u] = (int)u;

    if ((space_id = H5Screate_simple(rank, dims, maxdims)) < 0)
        TEST_ERROR;
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl_id, rank, chunk) < 0)
        TEST_ERROR;
    if (filtered && H5Pset_fletcher32(dcpl_id) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, name, H5T_NATIVE_INT, space_id, H5P_DEFAULT, dcpl_id, H5P_DEFAULT)) <
        0)
        TEST_ERROR;
    if (H5Dwrite(dset_id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;

    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;
    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    free(data);

    return dset_id;

error:
    H5E_BEGIN_TRY
    {
        H5Dclose(dset_id);
        H5Pclose(dcpl_id);
        H5Sclose(space_id);
    }
    H5E_END_TRY
    free(data);
    return H5I_INVALID_HID;
}

/*-------------------------------------------------------------------------
 * Function:    test_old_structures
 *
 * Purpose:     Prints the metadata of the old file format: the local heap,
 *              B-tree and symbol table nodes of a group, a global heap
 *              and the B-tree that indexes the chunks of a dataset.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_old_structures(hid_t fapl_id)
{
    H5CX_node_t  api_ctx        = {{0}, NULL};
    bool         api_ctx_pushed = false;
    hid_t        file_id        = H5I_INVALID_HID;
    hid_t        fapl2_id       = H5I_INVALID_HID;
    hid_t        fcpl_id        = H5I_INVALID_HID;
    hid_t        group_id       = H5I_INVALID_HID;
    hid_t        dset_id        = H5I_INVALID_HID;
    hid_t        vl_dset_id     = H5I_INVALID_HID;
    hid_t        space_id       = H5I_INVALID_HID;
    hid_t        str_tid        = H5I_INVALID_HID;
    H5F_t       *f;
    H5G_t       *group;
    H5O_stab_t   stab;
    addr_list_t *list        = NULL;
    hsize_t      dims[2]     = {16, 16};
    hsize_t      chunk[2]    = {2, 2};
    hsize_t      str_dims[1] = {2};
    const char  *strings[2]  = {"first string", "second string"};
    char         filename[1024];
    char         name[32];
    size_t       u;
    int          i;

    TESTING("printing groups, heaps and B-trees in the old file format");

    if (NULL == (list = (addr_list_t *)calloc((size_t)1, sizeof(addr_list_t))))
        TEST_ERROR;

    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));

    /* Small B-tree nodes, so that the B-trees have several levels */
    if ((fcpl_id = H5Pcreate(H5P_FILE_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_sym_k(fcpl_id, 2, 2) < 0)
        TEST_ERROR;
    if (H5Pset_istore_k(fcpl_id, 2) < 0)
        TEST_ERROR;
    if ((fapl2_id = H5Pcopy(fapl_id)) < 0)
        TEST_ERROR;
    if (H5Pset_libver_bounds(fapl2_id, H5F_LIBVER_EARLIEST, H5F_LIBVER_LATEST) < 0)
        TEST_ERROR;
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, fcpl_id, fapl2_id)) < 0)
        TEST_ERROR;

    /* Many links in the root group. Soft links do not add groups, so the
     * root group has the only local heap in the file.
     */
    for (i = 0; i < 40; i++) {
        snprintf(name, sizeof(name), "link%02d", i);
        if (H5Lcreate_soft("/chunked", file_id, name, H5P_DEFAULT, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    if ((dset_id = create_chunked_dataset(file_id, "chunked", 2, dims, NULL, chunk, false)) < 0)
        TEST_ERROR;

    /* Variable-length strings are stored in a global heap */
    if ((str_tid = H5Tcopy(H5T_C_S1)) < 0)
        TEST_ERROR;
    if (H5Tset_size(str_tid, H5T_VARIABLE) < 0)
        TEST_ERROR;
    if ((space_id = H5Screate_simple(1, str_dims, NULL)) < 0)
        TEST_ERROR;
    if ((vl_dset_id =
             H5Dcreate2(file_id, "strings", str_tid, space_id, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(vl_dset_id, str_tid, H5S_ALL, H5S_ALL, H5P_DEFAULT, strings) < 0)
        TEST_ERROR;

    if (H5Fflush(file_id, H5F_SCOPE_GLOBAL) < 0)
        TEST_ERROR;

    if ((group_id = H5Gopen2(file_id, "/", H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (NULL == (group = (H5G_t *)H5VL_object_verify(group_id, H5I_GROUP)))
        TEST_ERROR;
    if (NULL == (f = (H5F_t *)H5VL_object_verify(file_id, H5I_FILE)))
        TEST_ERROR;

    if (H5CX_push(&api_ctx) < 0)
        TEST_ERROR;
    api_ctx_pushed = true;
    if (H5AC_ignore_tags(f) < 0)
        TEST_ERROR;

    /* The symbol table message has the addresses of the B-tree and the local heap */
    if (NULL == H5O_msg_read(&group->oloc, H5O_STAB_ID, &stab))
        TEST_ERROR;

    CHECK_DUMP(H5HL_debug(f, stab.heap_addr, out_g, 0, FWIDTH));
    CHECK_OUTPUT("link07");

    /* The root of the B-tree is not a symbol table node, so it is printed as a B-tree node */
    CHECK_DUMP(H5G_node_debug(f, stab.btree_addr, out_g, 0, FWIDTH, stab.heap_addr));

    /* Symbol table nodes, with and without the heap that has the link names */
    if (find_signatures(filename, H5G_NODE_MAGIC, list) < 0)
        TEST_ERROR;
    if (list->count < 2)
        TEST_ERROR;
    for (u = 0; u < list->count; u++)
        CHECK_DUMP(H5G_node_debug(f, list->addrs[u], out_g, 0, FWIDTH, stab.heap_addr));
    CHECK_DUMP(H5G_node_debug(f, list->addrs[0], out_g, 3, FWIDTH, (haddr_t)0));

    /* Global heap collections */
    if (find_signatures(filename, H5HG_MAGIC, list) < 0)
        TEST_ERROR;
    if (list->count < 1)
        TEST_ERROR;
    for (u = 0; u < list->count; u++)
        CHECK_DUMP(H5HG_debug(f, list->addrs[u], out_g, 0, FWIDTH));

    if (dump_chunk_index(f, filename, dset_id) < 0)
        TEST_ERROR;

    H5CX_pop(false);
    api_ctx_pushed = false;

    if (H5Gclose(group_id) < 0)
        TEST_ERROR;
    if (H5Dclose(vl_dset_id) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    if (H5Tclose(str_tid) < 0)
        TEST_ERROR;
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fcpl_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fapl2_id) < 0)
        TEST_ERROR;
    free(list);

    PASSED();
    return 0;

error:
    if (api_ctx_pushed)
        H5CX_pop(false);
    H5E_BEGIN_TRY
    {
        H5Gclose(group_id);
        H5Dclose(vl_dset_id);
        H5Dclose(dset_id);
        H5Sclose(space_id);
        H5Tclose(str_tid);
        H5Fclose(file_id);
        H5Pclose(fcpl_id);
        H5Pclose(fapl2_id);
    }
    H5E_END_TRY
    free(list);
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_new_structures
 *
 * Purpose:     Prints the metadata of the new file format: the fractal
 *              heaps and v2 B-trees of a group and of the attributes of
 *              a dataset, and the v2 B-trees, extensible arrays and fixed
 *              arrays that index the chunks of datasets.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_new_structures(hid_t fapl_id)
{
    static const char *const dset_names[]   = {"earray",          "earray_filtered", "farray",
                                               "farray_filtered", "btree2",          "btree2_filtered"};
    H5CX_node_t              api_ctx        = {{0}, NULL};
    bool                     api_ctx_pushed = false;
    hid_t                    file_id        = H5I_INVALID_HID;
    hid_t                    fapl2_id       = H5I_INVALID_HID;
    hid_t                    gcpl_id        = H5I_INVALID_HID;
    hid_t                    dcpl_id        = H5I_INVALID_HID;
    hid_t                    group_id       = H5I_INVALID_HID;
    hid_t                    small_group_id = H5I_INVALID_HID;
    hid_t                    attr_dset_id   = H5I_INVALID_HID;
    hid_t                    attr_id        = H5I_INVALID_HID;
    hid_t                    space_id       = H5I_INVALID_HID;
    hid_t                    big_space_id   = H5I_INVALID_HID;
    hid_t                    dset_ids[6];
    H5F_t                   *f;
    H5G_t                   *group;
    H5D_t                   *dset;
    H5O_t                   *oh = NULL;
    H5O_linfo_t              linfo;
    H5O_ainfo_t              ainfo;
    hsize_t                  dims1[1]     = {4000};
    hsize_t                  max1[1]      = {H5S_UNLIMITED};
    hsize_t                  chunk1[1]    = {2};
    hsize_t                  dims2[2]     = {60, 60};
    hsize_t                  max2[2]      = {H5S_UNLIMITED, H5S_UNLIMITED};
    hsize_t                  chunk2[2]    = {2, 2};
    hsize_t                  attr_dims[1] = {4};
    hsize_t                  big_dims[1]  = {30000};
    int                      attr_data[4] = {1, 2, 3, 4};
    char                     filename[1024];
    char                     name[64];
    size_t                   u;
    int                      i;

    TESTING("printing heaps, B-trees and chunk indexes in the new file format");

    for (u = 0; u < NELMTS(dset_ids); u++)
        dset_ids[u] = H5I_INVALID_HID;

    h5_fixname(FILENAME[1], fapl_id, filename, sizeof(filename));

    if ((fapl2_id = H5Pcopy(fapl_id)) < 0)
        TEST_ERROR;
    if (H5Pset_libver_bounds(fapl2_id, H5F_LIBVER_LATEST, H5F_LIBVER_LATEST) < 0)
        TEST_ERROR;
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl2_id)) < 0)
        TEST_ERROR;

    /* A group with many links, indexed by name and by creation order */
    if ((gcpl_id = H5Pcreate(H5P_GROUP_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_link_creation_order(gcpl_id, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if (H5Pset_link_phase_change(gcpl_id, 2, 1) < 0)
        TEST_ERROR;
    if ((group_id = H5Gcreate2(file_id, "dense", H5P_DEFAULT, gcpl_id, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    for (i = 0; i < 600; i++) {
        snprintf(name, sizeof(name), "a_link_with_a_rather_long_name_%04d", i);
        if (H5Lcreate_soft("/some/path/that/does/not/exist", group_id, name, H5P_DEFAULT, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    /* A group with a few links, so that the heap and the B-trees have one block each */
    if ((small_group_id = H5Gcreate2(file_id, "small", H5P_DEFAULT, gcpl_id, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    for (i = 0; i < 4; i++) {
        snprintf(name, sizeof(name), "link%d", i);
        if (H5Lcreate_soft("/dense", small_group_id, name, H5P_DEFAULT, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    /* A dataset with many attributes, one of them too large for a heap block */
    if ((space_id = H5Screate_simple(1, attr_dims, NULL)) < 0)
        TEST_ERROR;
    if ((big_space_id = H5Screate_simple(1, big_dims, NULL)) < 0)
        TEST_ERROR;
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_attr_creation_order(dcpl_id, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if ((attr_dset_id = H5Dcreate2(file_id, "attributes", H5T_NATIVE_INT, space_id, H5P_DEFAULT, dcpl_id,
                                   H5P_DEFAULT)) < 0)
        TEST_ERROR;
    for (i = 0; i < 20; i++) {
        snprintf(name, sizeof(name), "attribute%02d", i);
        if ((attr_id = H5Acreate2(attr_dset_id, name, H5T_NATIVE_INT, space_id, H5P_DEFAULT, H5P_DEFAULT)) <
            0)
            TEST_ERROR;
        if (H5Awrite(attr_id, H5T_NATIVE_INT, attr_data) < 0)
            TEST_ERROR;
        if (H5Aclose(attr_id) < 0)
            TEST_ERROR;
    }
    if ((attr_id = H5Acreate2(attr_dset_id, "huge", H5T_NATIVE_INT, big_space_id, H5P_DEFAULT, H5P_DEFAULT)) <
        0)
        TEST_ERROR;
    if (H5Aclose(attr_id) < 0)
        TEST_ERROR;
    attr_id = H5I_INVALID_HID;

    /* Datasets with every chunk index that has its own metadata, with and without a filter */
    for (u = 0; u < 2; u++) {
        if ((dset_ids[u] = create_chunked_dataset(file_id, dset_names[u], 1, dims1, max1, chunk1, u > 0)) < 0)
            TEST_ERROR;
        if ((dset_ids[2 + u] =
                 create_chunked_dataset(file_id, dset_names[2 + u], 1, dims1, NULL, chunk1, u > 0)) < 0)
            TEST_ERROR;
        if ((dset_ids[4 + u] =
                 create_chunked_dataset(file_id, dset_names[4 + u], 2, dims2, max2, chunk2, u > 0)) < 0)
            TEST_ERROR;
    }

    if (H5Fflush(file_id, H5F_SCOPE_GLOBAL) < 0)
        TEST_ERROR;

    if (NULL == (f = (H5F_t *)H5VL_object_verify(file_id, H5I_FILE)))
        TEST_ERROR;

    if (H5CX_push(&api_ctx) < 0)
        TEST_ERROR;
    api_ctx_pushed = true;
    if (H5AC_ignore_tags(f) < 0)
        TEST_ERROR;

    /* The link info messages have the addresses of the heap and the B-trees of a group */
    if (NULL == (group = (H5G_t *)H5VL_object_verify(group_id, H5I_GROUP)))
        TEST_ERROR;
    if (H5G__obj_get_linfo(&group->oloc, &linfo) <= 0)
        TEST_ERROR;
    if (dump_fheap(f, linfo.fheap_addr) < 0)
        TEST_ERROR;
    if (dump_bt2(f, linfo.name_bt2_addr, H5G_BT2_NAME, NO_OBJ_ADDR) < 0)
        TEST_ERROR;
    if (dump_bt2(f, linfo.corder_bt2_addr, H5G_BT2_CORDER, NO_OBJ_ADDR) < 0)
        TEST_ERROR;

    if (NULL == (group = (H5G_t *)H5VL_object_verify(small_group_id, H5I_GROUP)))
        TEST_ERROR;
    if (H5G__obj_get_linfo(&group->oloc, &linfo) <= 0)
        TEST_ERROR;
    if (dump_fheap(f, linfo.fheap_addr) < 0)
        TEST_ERROR;
    if (dump_bt2(f, linfo.name_bt2_addr, H5G_BT2_NAME, NO_OBJ_ADDR) < 0)
        TEST_ERROR;
    if (dump_bt2(f, linfo.corder_bt2_addr, H5G_BT2_CORDER, NO_OBJ_ADDR) < 0)
        TEST_ERROR;

    /* The attribute info message has the addresses of the heap and the B-trees of the attributes */
    if (NULL == (dset = (H5D_t *)H5VL_object_verify(attr_dset_id, H5I_DATASET)))
        TEST_ERROR;
    if (NULL == (oh = H5O_protect(&dset->oloc, H5AC__READ_ONLY_FLAG, false)))
        TEST_ERROR;
    if (H5A__get_ainfo(f, oh, &ainfo) <= 0)
        TEST_ERROR;
    if (H5O_unprotect(&dset->oloc, oh, H5AC__NO_FLAGS_SET) < 0)
        TEST_ERROR;
    oh = NULL;
    if (dump_fheap(f, ainfo.fheap_addr) < 0)
        TEST_ERROR;
    if (dump_bt2(f, ainfo.name_bt2_addr, H5A_BT2_NAME, NO_OBJ_ADDR) < 0)
        TEST_ERROR;
    if (dump_bt2(f, ainfo.corder_bt2_addr, H5A_BT2_CORDER, NO_OBJ_ADDR) < 0)
        TEST_ERROR;

    for (u = 0; u < NELMTS(dset_ids); u++)
        if (dump_chunk_index(f, filename, dset_ids[u]) < 0)
            TEST_ERROR;

    H5CX_pop(false);
    api_ctx_pushed = false;

    for (u = 0; u < NELMTS(dset_ids); u++)
        if (H5Dclose(dset_ids[u]) < 0)
            TEST_ERROR;
    if (H5Dclose(attr_dset_id) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;
    if (H5Sclose(big_space_id) < 0)
        TEST_ERROR;
    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    if (H5Gclose(small_group_id) < 0)
        TEST_ERROR;
    if (H5Gclose(group_id) < 0)
        TEST_ERROR;
    if (H5Pclose(gcpl_id) < 0)
        TEST_ERROR;
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fapl2_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    if (api_ctx_pushed)
        H5CX_pop(false);
    H5E_BEGIN_TRY
    {
        for (u = 0; u < NELMTS(dset_ids); u++)
            H5Dclose(dset_ids[u]);
        H5Aclose(attr_id);
        H5Dclose(attr_dset_id);
        H5Pclose(dcpl_id);
        H5Sclose(big_space_id);
        H5Sclose(space_id);
        H5Gclose(small_group_id);
        H5Gclose(group_id);
        H5Pclose(gcpl_id);
        H5Fclose(file_id);
        H5Pclose(fapl2_id);
    }
    H5E_END_TRY
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_shared_messages
 *
 * Purpose:     Prints the metadata of shared object header messages: the
 *              table of indexes, an index that is a list, an index that
 *              is a v2 B-tree, the heaps that hold the messages, and the
 *              object headers that refer to them.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_shared_messages(hid_t fapl_id)
{
    H5CX_node_t   api_ctx        = {{0}, NULL};
    bool          api_ctx_pushed = false;
    hid_t         file_id        = H5I_INVALID_HID;
    hid_t         fcpl_id        = H5I_INVALID_HID;
    hid_t         space_id       = H5I_INVALID_HID;
    hid_t         type_id        = H5I_INVALID_HID;
    hid_t         dset_id        = H5I_INVALID_HID;
    hid_t         attr_id        = H5I_INVALID_HID;
    H5F_t        *f;
    addr_list_t  *list    = NULL;
    addr_list_t  *objects = NULL;
    hsize_t       dims[1] = {4};
    int           data[4] = {1, 2, 3, 4};
    unsigned char sig[H5_SIZEOF_MAGIC + 2];
    char          filename[1024];
    char          name[32];
    size_t        u;
    size_t        nbtrees = 0;
    int           i;

    TESTING("printing shared object header messages");

    if (NULL == (list = (addr_list_t *)calloc((size_t)1, sizeof(addr_list_t))))
        TEST_ERROR;
    if (NULL == (objects = (addr_list_t *)calloc((size_t)1, sizeof(addr_list_t))))
        TEST_ERROR;

    h5_fixname(FILENAME[2], fapl_id, filename, sizeof(filename));

    /* One index for datatypes and one for attributes. An index is a list
     * until it has more than three messages, then it is a B-tree.
     */
    if ((fcpl_id = H5Pcreate(H5P_FILE_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_shared_mesg_nindexes(fcpl_id, 2) < 0)
        TEST_ERROR;
    if (H5Pset_shared_mesg_index(fcpl_id, 0, H5O_SHMESG_DTYPE_FLAG, 8) < 0)
        TEST_ERROR;
    if (H5Pset_shared_mesg_index(fcpl_id, 1, H5O_SHMESG_ATTR_FLAG, 8) < 0)
        TEST_ERROR;
    if (H5Pset_shared_mesg_phase_change(fcpl_id, 3, 2) < 0)
        TEST_ERROR;
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, fcpl_id, fapl_id)) < 0)
        TEST_ERROR;

    /* Datasets that each have a different datatype and the same two attributes */
    if ((space_id = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    for (i = 0; i < 8; i++) {
        if ((type_id = H5Tcreate(H5T_COMPOUND, (size_t)(8 * (i + 1)))) < 0)
            TEST_ERROR;
        if (H5Tinsert(type_id, "first_member", (size_t)0, H5T_NATIVE_INT) < 0)
            TEST_ERROR;
        if (H5Tinsert(type_id, "second_member", (size_t)4, H5T_NATIVE_INT) < 0)
            TEST_ERROR;
        snprintf(name, sizeof(name), "dset%d", i);
        if ((dset_id = H5Dcreate2(file_id, name, type_id, space_id, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) <
            0)
            TEST_ERROR;
        if ((attr_id = H5Acreate2(dset_id, "units", H5T_NATIVE_INT, space_id, H5P_DEFAULT, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Awrite(attr_id, H5T_NATIVE_INT, data) < 0)
            TEST_ERROR;
        if (H5Aclose(attr_id) < 0)
            TEST_ERROR;
        if ((attr_id = H5Acreate2(dset_id, "scale", H5T_NATIVE_INT, space_id, H5P_DEFAULT, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Awrite(attr_id, H5T_NATIVE_INT, data) < 0)
            TEST_ERROR;
        if (H5Aclose(attr_id) < 0)
            TEST_ERROR;
        if (H5Dclose(dset_id) < 0)
            TEST_ERROR;
        if (H5Tclose(type_id) < 0)
            TEST_ERROR;
    }

    if (H5Fflush(file_id, H5F_SCOPE_GLOBAL) < 0)
        TEST_ERROR;
    if (H5Ovisit3(file_id, H5_INDEX_NAME, H5_ITER_NATIVE, visit_cb, objects, H5O_INFO_BASIC) < 0)
        TEST_ERROR;

    if (NULL == (f = (H5F_t *)H5VL_object_verify(file_id, H5I_FILE)))
        TEST_ERROR;
    if (!H5_addr_defined(f->shared->sohm_addr))
        TEST_ERROR;

    if (H5CX_push(&api_ctx) < 0)
        TEST_ERROR;
    api_ctx_pushed = true;
    if (H5AC_ignore_tags(f) < 0)
        TEST_ERROR;

    /* The table of indexes, with the version and number of indexes of the file */
    CHECK_DUMP(H5SM_table_debug(f, f->shared->sohm_addr, out_g, 0, FWIDTH, UINT_MAX, UINT_MAX));

    /* The index that is a list */
    if (find_signatures(filename, H5SM_LIST_MAGIC, list) < 0)
        TEST_ERROR;
    if (list->count != 1)
        TEST_ERROR;
    CHECK_DUMP(H5SM_list_debug(f, list->addrs[0], out_g, 0, FWIDTH, f->shared->sohm_addr));

    /* The index that is a B-tree. The class of a B-tree is after its signature and version. */
    if (find_signatures(filename, H5B2_HDR_MAGIC, list) < 0)
        TEST_ERROR;
    for (u = 0; u < list->count; u++) {
        if (read_file_bytes(filename, list->addrs[u], sig, sizeof(sig)) < 0)
            TEST_ERROR;
        if (H5B2_SOHM_INDEX_ID == (H5B2_subid_t)sig[H5_SIZEOF_MAGIC + 1]) {
            if (dump_bt2(f, list->addrs[u], H5SM_INDEX, NO_OBJ_ADDR) < 0)
                TEST_ERROR;
            nbtrees++;
        }
    }
    if (nbtrees != 1)
        TEST_ERROR;

    /* The heaps that hold the shared messages */
    if (find_signatures(filename, H5HF_HDR_MAGIC, list) < 0)
        TEST_ERROR;
    if (list->count != 2)
        TEST_ERROR;
    for (u = 0; u < list->count; u++)
        if (dump_fheap(f, list->addrs[u]) < 0)
            TEST_ERROR;

    /* The object headers, which refer to the shared messages */
    for (u = 0; u < objects->count; u++)
        CHECK_DUMP(H5O_debug(f, objects->addrs[u], out_g, 0, FWIDTH));

    H5CX_pop(false);
    api_ctx_pushed = false;

    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fcpl_id) < 0)
        TEST_ERROR;
    free(objects);
    free(list);

    PASSED();
    return 0;

error:
    if (api_ctx_pushed)
        H5CX_pop(false);
    H5E_BEGIN_TRY
    {
        H5Aclose(attr_id);
        H5Dclose(dset_id);
        H5Tclose(type_id);
        H5Sclose(space_id);
        H5Fclose(file_id);
        H5Pclose(fcpl_id);
    }
    H5E_END_TRY
    free(objects);
    free(list);
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_free_space
 *
 * Purpose:     Prints the free-space managers of a file that keeps its
 *              free space when it is closed, and their sections.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_free_space(hid_t fapl_id)
{
    H5CX_node_t   api_ctx        = {{0}, NULL};
    bool          api_ctx_pushed = false;
    hid_t         file_id        = H5I_INVALID_HID;
    hid_t         fcpl_id        = H5I_INVALID_HID;
    hid_t         dset_id        = H5I_INVALID_HID;
    H5F_t        *f;
    H5AC_ring_t   orig_ring = H5AC_RING_INV;
    addr_list_t  *list      = NULL;
    hsize_t       dims[1]   = {1000};
    hsize_t       chunk[1]  = {100};
    unsigned char buf[H5_SIZEOF_MAGIC + 1 + 8];
    char          filename[1024];
    char          name[32];
    size_t        u;
    int           i;

    TESTING("printing free-space managers");

    if (NULL == (list = (addr_list_t *)calloc((size_t)1, sizeof(addr_list_t))))
        TEST_ERROR;

    h5_fixname(FILENAME[3], fapl_id, filename, sizeof(filename));

    if ((fcpl_id = H5Pcreate(H5P_FILE_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_file_space_strategy(fcpl_id, H5F_FSPACE_STRATEGY_FSM_AGGR, true, (hsize_t)1) < 0)
        TEST_ERROR;
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, fcpl_id, fapl_id)) < 0)
        TEST_ERROR;

    /* Deleting every other dataset leaves free space between the ones that are left */
    for (i = 0; i < 8; i++) {
        snprintf(name, sizeof(name), "dset%d", i);
        if ((dset_id = create_chunked_dataset(file_id, name, 1, dims, NULL, chunk, false)) < 0)
            TEST_ERROR;
        if (H5Dclose(dset_id) < 0)
            TEST_ERROR;
    }
    for (i = 0; i < 8; i += 2) {
        snprintf(name, sizeof(name), "dset%d", i);
        if (H5Ldelete(file_id, name, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    /* The free-space managers are written when the file is closed */
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if ((file_id = H5Fopen(filename, H5F_ACC_RDONLY, fapl_id)) < 0)
        TEST_ERROR;

    if (NULL == (f = (H5F_t *)H5VL_object_verify(file_id, H5I_FILE)))
        TEST_ERROR;

    if (H5CX_push(&api_ctx) < 0)
        TEST_ERROR;
    api_ctx_pushed = true;
    if (H5AC_ignore_tags(f) < 0)
        TEST_ERROR;

    /* The free-space managers of a file are in their own metadata cache ring */
    H5AC_set_ring(H5AC_RING_RDFSM, &orig_ring);

    /* The headers */
    if (find_signatures(filename, H5FS_HDR_MAGIC, list) < 0)
        TEST_ERROR;
    if (list->count < 1)
        TEST_ERROR;
    for (u = 0; u < list->count; u++)
        CHECK_DUMP(H5FS_debug(f, list->addrs[u], out_g, 0, FWIDTH));

    /* The sections. The address of the header is after the signature and version. */
    if (find_signatures(filename, H5FS_SINFO_MAGIC, list) < 0)
        TEST_ERROR;
    if (list->count < 1)
        TEST_ERROR;
    for (u = 0; u < list->count; u++) {
        if (read_file_bytes(filename, list->addrs[u], buf, sizeof(buf)) < 0)
            TEST_ERROR;
        CHECK_DUMP(H5FS_sects_debug(f, list->addrs[u], out_g, 0, FWIDTH,
                                    decode_addr(buf + H5_SIZEOF_MAGIC + 1), (haddr_t)0));
    }

    H5AC_set_ring(orig_ring, NULL);

    H5CX_pop(false);
    api_ctx_pushed = false;

    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Pclose(fcpl_id) < 0)
        TEST_ERROR;
    free(list);

    PASSED();
    return 0;

error:
    if (api_ctx_pushed)
        H5CX_pop(false);
    H5E_BEGIN_TRY
    {
        H5Dclose(dset_id);
        H5Fclose(file_id);
        H5Pclose(fcpl_id);
    }
    H5E_END_TRY
    free(list);
    return 1;
}

int
main(void)
{
    hid_t fapl_id = H5I_INVALID_HID;
    int   nerrors = 0;

    h5_test_init();

    /* The files are searched for metadata signatures, so they are single files */
    if ((fapl_id = H5Pcreate(H5P_FILE_ACCESS)) < 0)
        goto error;
    if (H5Pset_fapl_sec2(fapl_id) < 0)
        goto error;

    /* The test reads the files while the library has them open. Where file
     * locks are mandatory, as on Windows, the lock of the library would
     * make those reads fail.
     */
    if (H5Pset_file_locking(fapl_id, false, true) < 0)
        goto error;

    if (NULL == (out_g = fopen(OUTPUT_FILENAME, "w+")))
        goto error;

    nerrors += test_datatypes();
    nerrors += test_object_headers(fapl_id, H5F_LIBVER_EARLIEST);
    nerrors += test_object_headers(fapl_id, H5F_LIBVER_V18);
    nerrors += test_object_headers(fapl_id, H5F_LIBVER_LATEST);
    nerrors += test_old_structures(fapl_id);
    nerrors += test_new_structures(fapl_id);
    nerrors += test_shared_messages(fapl_id);
    nerrors += test_free_space(fapl_id);

    fclose(out_g);
    out_g = NULL;
    HDremove(OUTPUT_FILENAME);

    if (nerrors)
        goto error;

    h5_cleanup(FILENAME, fapl_id);

    puts("All metadata debugging tests passed.");

    exit(EXIT_SUCCESS);

error:
    printf("***** %d FAILURE%s! *****\n", nerrors, 1 == nerrors ? "" : "S");
    if (out_g)
        fclose(out_g);
    exit(EXIT_FAILURE);
}
