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
 * Purpose:     Tests library paths that are valid but that no other test
 *              reaches: removal by index from deep indexes of links and
 *              attributes, the optimized I/O for a compound type that is a
 *              leading subset of another, selections with no elements and
 *              the metadata cache's report of automatic size changes.
 */

#include "h5test.h"

static const char *FILENAME[] = {"rare_paths", NULL};

#define NLINKS 3000
#define NATTRS 1500
#define NRECS  64

/* The file type and a memory type with only its leading members */
typedef struct {
    int    a;
    float  b;
    double c;
    long   d;
} full_t;

typedef struct {
    int   a;
    float b;
} part_t;

/*-------------------------------------------------------------------------
 * Function:    remove_links
 *
 * Purpose:     Creates NLINKS links in a group and removes them all by
 *              position in the given index, from the front, the back and
 *              the middle in turn.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
remove_links(hid_t file_id, const char *group_name, H5_index_t idx_type, H5_iter_order_t order)
{
    hid_t      gcpl_id  = H5I_INVALID_HID;
    hid_t      group_id = H5I_INVALID_HID;
    H5G_info_t info;
    char       name[32];
    hsize_t    left;
    unsigned   u;

    if ((gcpl_id = H5Pcreate(H5P_GROUP_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_link_creation_order(gcpl_id, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if ((group_id = H5Gcreate2(file_id, group_name, H5P_DEFAULT, gcpl_id, H5P_DEFAULT)) < 0)
        TEST_ERROR;

    for (u = 0; u < NLINKS; u++) {
        snprintf(name, sizeof(name), "link_%05u", u);
        if (H5Lcreate_soft("/nowhere", group_id, name, H5P_DEFAULT, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    for (left = NLINKS; left > 0; left--) {
        hsize_t n;

        switch (left % 3) {
            case 0:
                n = 0;
                break;
            case 1:
                n = left - 1;
                break;
            default:
                n = left / 2;
                break;
        }
        if (H5Ldelete_by_idx(group_id, ".", idx_type, order, n, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    if (H5Gget_info(group_id, &info) < 0)
        TEST_ERROR;
    if (info.nlinks != 0)
        TEST_ERROR;

    if (H5Gclose(group_id) < 0)
        TEST_ERROR;
    if (H5Pclose(gcpl_id) < 0)
        TEST_ERROR;

    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Gclose(group_id);
        H5Pclose(gcpl_id);
    }
    H5E_END_TRY
    return 1;
} /* end remove_links() */

/*-------------------------------------------------------------------------
 * Function:    test_remove_links
 *
 * Purpose:     Removes links by position from groups with enough links
 *              for the indexes to have internal nodes.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_remove_links(hid_t fapl_id)
{
    hid_t file_id = H5I_INVALID_HID;
    char  filename[1024];

    TESTING("removing links by index from a deep index");

    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) < 0)
        TEST_ERROR;

    if (remove_links(file_id, "name_inc", H5_INDEX_NAME, H5_ITER_INC))
        TEST_ERROR;
    if (remove_links(file_id, "name_dec", H5_INDEX_NAME, H5_ITER_DEC))
        TEST_ERROR;
    if (remove_links(file_id, "order_inc", H5_INDEX_CRT_ORDER, H5_ITER_INC))
        TEST_ERROR;
    if (remove_links(file_id, "order_dec", H5_INDEX_CRT_ORDER, H5_ITER_DEC))
        TEST_ERROR;

    if (H5Fclose(file_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Fclose(file_id);
    }
    H5E_END_TRY
    return 1;
} /* end test_remove_links() */

/*-------------------------------------------------------------------------
 * Function:    remove_attrs
 *
 * Purpose:     Creates NATTRS attributes on a group and removes them all by
 *              position in the given index.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
remove_attrs(hid_t file_id, const char *group_name, H5_index_t idx_type, H5_iter_order_t order)
{
    hid_t       gcpl_id  = H5I_INVALID_HID;
    hid_t       group_id = H5I_INVALID_HID;
    hid_t       space_id = H5I_INVALID_HID;
    hid_t       attr_id  = H5I_INVALID_HID;
    H5O_info2_t info;
    char        name[32];
    hsize_t     left;
    unsigned    u;

    if ((gcpl_id = H5Pcreate(H5P_GROUP_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_attr_creation_order(gcpl_id, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if ((group_id = H5Gcreate2(file_id, group_name, H5P_DEFAULT, gcpl_id, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if ((space_id = H5Screate(H5S_SCALAR)) < 0)
        TEST_ERROR;

    for (u = 0; u < NATTRS; u++) {
        snprintf(name, sizeof(name), "attr_%05u", u);
        if ((attr_id = H5Acreate2(group_id, name, H5T_NATIVE_UINT, space_id, H5P_DEFAULT, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Awrite(attr_id, H5T_NATIVE_UINT, &u) < 0)
            TEST_ERROR;
        if (H5Aclose(attr_id) < 0)
            TEST_ERROR;
    }

    for (left = NATTRS; left > 0; left--) {
        hsize_t n;

        switch (left % 3) {
            case 0:
                n = 0;
                break;
            case 1:
                n = left - 1;
                break;
            default:
                n = left / 2;
                break;
        }
        if (H5Adelete_by_idx(group_id, ".", idx_type, order, n, H5P_DEFAULT) < 0)
            TEST_ERROR;
    }

    if (H5Oget_info3(group_id, &info, H5O_INFO_NUM_ATTRS) < 0)
        TEST_ERROR;
    if (info.num_attrs != 0)
        TEST_ERROR;

    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    if (H5Gclose(group_id) < 0)
        TEST_ERROR;
    if (H5Pclose(gcpl_id) < 0)
        TEST_ERROR;

    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Aclose(attr_id);
        H5Sclose(space_id);
        H5Gclose(group_id);
        H5Pclose(gcpl_id);
    }
    H5E_END_TRY
    return 1;
} /* end remove_attrs() */

/*-------------------------------------------------------------------------
 * Function:    test_remove_attrs
 *
 * Purpose:     Removes attributes by position from objects with enough
 *              attributes for the indexes to have internal nodes.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_remove_attrs(hid_t fapl_id)
{
    hid_t file_id = H5I_INVALID_HID;
    char  filename[1024];

    TESTING("removing attributes by index from a deep index");

    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) < 0)
        TEST_ERROR;

    if (remove_attrs(file_id, "name_inc", H5_INDEX_NAME, H5_ITER_INC))
        TEST_ERROR;
    if (remove_attrs(file_id, "name_dec", H5_INDEX_NAME, H5_ITER_DEC))
        TEST_ERROR;
    if (remove_attrs(file_id, "order_inc", H5_INDEX_CRT_ORDER, H5_ITER_INC))
        TEST_ERROR;
    if (remove_attrs(file_id, "order_dec", H5_INDEX_CRT_ORDER, H5_ITER_DEC))
        TEST_ERROR;

    if (H5Fclose(file_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Fclose(file_id);
    }
    H5E_END_TRY
    return 1;
} /* end test_remove_attrs() */

/*-------------------------------------------------------------------------
 * Function:    subset_io
 *
 * Purpose:     Writes a dataset of a compound type, then reads and writes
 *              it with a memory type that has only the leading members,
 *              through whole and partial selections.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
subset_io(hid_t file_id, const char *dset_name, hid_t dcpl_id, hid_t dxpl_id)
{
    hid_t   full_id   = H5I_INVALID_HID;
    hid_t   part_id   = H5I_INVALID_HID;
    hid_t   space_id  = H5I_INVALID_HID;
    hid_t   mspace_id = H5I_INVALID_HID;
    hid_t   dset_id   = H5I_INVALID_HID;
    hsize_t dims[1]   = {NRECS};
    hsize_t start[1]  = {1};
    hsize_t stride[1] = {4};
    hsize_t count[1]  = {NRECS / 4};
    hsize_t block[1]  = {2};
    full_t  full[NRECS];
    part_t  part[NRECS];
    int     i;

    if ((full_id = H5Tcreate(H5T_COMPOUND, sizeof(full_t))) < 0)
        TEST_ERROR;
    if (H5Tinsert(full_id, "a", HOFFSET(full_t, a), H5T_NATIVE_INT) < 0)
        TEST_ERROR;
    if (H5Tinsert(full_id, "b", HOFFSET(full_t, b), H5T_NATIVE_FLOAT) < 0)
        TEST_ERROR;
    if (H5Tinsert(full_id, "c", HOFFSET(full_t, c), H5T_NATIVE_DOUBLE) < 0)
        TEST_ERROR;
    if (H5Tinsert(full_id, "d", HOFFSET(full_t, d), H5T_NATIVE_LONG) < 0)
        TEST_ERROR;

    if ((part_id = H5Tcreate(H5T_COMPOUND, sizeof(part_t))) < 0)
        TEST_ERROR;
    if (H5Tinsert(part_id, "a", HOFFSET(part_t, a), H5T_NATIVE_INT) < 0)
        TEST_ERROR;
    if (H5Tinsert(part_id, "b", HOFFSET(part_t, b), H5T_NATIVE_FLOAT) < 0)
        TEST_ERROR;

    if ((space_id = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, dset_name, full_id, space_id, H5P_DEFAULT, dcpl_id, H5P_DEFAULT)) < 0)
        TEST_ERROR;

    for (i = 0; i < NRECS; i++) {
        full[i].a = i;
        full[i].b = (float)i / 2.0F;
        full[i].c = (double)i / 4.0;
        full[i].d = 100L + i;
    }
    if (H5Dwrite(dset_id, full_id, H5S_ALL, H5S_ALL, dxpl_id, full) < 0)
        TEST_ERROR;

    /* Read the leading members of every element */
    memset(part, 0, sizeof(part));
    if (H5Dread(dset_id, part_id, H5S_ALL, H5S_ALL, dxpl_id, part) < 0)
        TEST_ERROR;
    for (i = 0; i < NRECS; i++)
        if (part[i].a != i || !H5_FLT_ABS_EQUAL(part[i].b, (float)i / 2.0F))
            TEST_ERROR;

    /* Read them again through a selection of separate blocks */
    if (H5Sselect_hyperslab(space_id, H5S_SELECT_SET, start, stride, count, block) < 0)
        TEST_ERROR;
    dims[0] = (hsize_t)(NRECS / 2);
    if ((mspace_id = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    memset(part, 0, sizeof(part));
    if (H5Dread(dset_id, part_id, mspace_id, space_id, dxpl_id, part) < 0)
        TEST_ERROR;
    for (i = 0; i < NRECS / 2; i++) {
        int elmt = 1 + 4 * (i / 2) + (i % 2);

        if (part[i].a != elmt || !H5_FLT_ABS_EQUAL(part[i].b, (float)elmt / 2.0F))
            TEST_ERROR;
    }

    /* Write new values for the leading members of the selected elements */
    for (i = 0; i < NRECS / 2; i++) {
        part[i].a = -1 - i;
        part[i].b = -1.0F;
    }
    if (H5Dwrite(dset_id, part_id, mspace_id, space_id, dxpl_id, part) < 0)
        TEST_ERROR;

    /* The other members keep their values */
    memset(full, 0, sizeof(full));
    if (H5Dread(dset_id, full_id, H5S_ALL, H5S_ALL, dxpl_id, full) < 0)
        TEST_ERROR;
    for (i = 0; i < NRECS; i++) {
        bool selected = (i % 4 == 1 || i % 4 == 2);

        if (!H5_DBL_ABS_EQUAL(full[i].c, (double)i / 4.0) || full[i].d != 100L + i)
            TEST_ERROR;
        if (selected) {
            int n = 2 * ((i - 1) / 4) + ((i - 1) % 4);

            if (full[i].a != -1 - n || !H5_FLT_ABS_EQUAL(full[i].b, -1.0F))
                TEST_ERROR;
        }
        else if (full[i].a != i || !H5_FLT_ABS_EQUAL(full[i].b, (float)i / 2.0F))
            TEST_ERROR;
    }

    /* Write the leading members of every element */
    for (i = 0; i < NRECS; i++) {
        part[i].a = 2 * i;
        part[i].b = 3.0F;
    }
    if (H5Dwrite(dset_id, part_id, H5S_ALL, H5S_ALL, dxpl_id, part) < 0)
        TEST_ERROR;
    memset(full, 0, sizeof(full));
    if (H5Dread(dset_id, full_id, H5S_ALL, H5S_ALL, dxpl_id, full) < 0)
        TEST_ERROR;
    for (i = 0; i < NRECS; i++)
        if (full[i].a != 2 * i || !H5_FLT_ABS_EQUAL(full[i].b, 3.0F) ||
            !H5_DBL_ABS_EQUAL(full[i].c, (double)i / 4.0) || full[i].d != 100L + i)
            TEST_ERROR;

    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Sclose(mspace_id) < 0)
        TEST_ERROR;
    if (H5Sclose(space_id) < 0)
        TEST_ERROR;
    if (H5Tclose(part_id) < 0)
        TEST_ERROR;
    if (H5Tclose(full_id) < 0)
        TEST_ERROR;

    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Dclose(dset_id);
        H5Sclose(mspace_id);
        H5Sclose(space_id);
        H5Tclose(part_id);
        H5Tclose(full_id);
    }
    H5E_END_TRY
    return 1;
} /* end subset_io() */

/*-------------------------------------------------------------------------
 * Function:    test_subset_io
 *
 * Purpose:     Reads and writes the leading members of a compound type in
 *              contiguous and chunked datasets, with the default transfer
 *              buffer and with one that holds only a few elements.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_subset_io(hid_t fapl_id)
{
    hid_t   file_id  = H5I_INVALID_HID;
    hid_t   dcpl_id  = H5I_INVALID_HID;
    hid_t   dxpl_id  = H5I_INVALID_HID;
    hsize_t chunk[1] = {10};
    char    filename[1024];

    TESTING("I/O on the leading members of a compound type");

    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) < 0)
        TEST_ERROR;
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl_id, 1, chunk) < 0)
        TEST_ERROR;
    if ((dxpl_id = H5Pcreate(H5P_DATASET_XFER)) < 0)
        TEST_ERROR;
    if (H5Pset_buffer(dxpl_id, 5 * sizeof(full_t), NULL, NULL) < 0)
        TEST_ERROR;

    /* The library converts compound types with a function that works on a
     * whole buffer at once and so never needs the I/O that copies only
     * the leading members.  Remove that function for the rest of the
     * program, so that the general conversion function is chosen.
     */
    if (H5Tunregister(H5T_PERS_SOFT, "struct(opt)", H5I_INVALID_HID, H5I_INVALID_HID, NULL) < 0)
        TEST_ERROR;

    if (subset_io(file_id, "contiguous", H5P_DEFAULT, H5P_DEFAULT))
        TEST_ERROR;
    if (subset_io(file_id, "chunked", dcpl_id, H5P_DEFAULT))
        TEST_ERROR;
    if (subset_io(file_id, "contiguous_small_buffer", H5P_DEFAULT, dxpl_id))
        TEST_ERROR;
    if (subset_io(file_id, "chunked_small_buffer", dcpl_id, dxpl_id))
        TEST_ERROR;

    /* The same with selection I/O */
    if (H5Pset_selection_io(dxpl_id, H5D_SELECTION_IO_MODE_ON) < 0)
        TEST_ERROR;
    if (subset_io(file_id, "contiguous_selection_io", H5P_DEFAULT, dxpl_id))
        TEST_ERROR;
    if (subset_io(file_id, "chunked_selection_io", dcpl_id, dxpl_id))
        TEST_ERROR;

    if (H5Pclose(dxpl_id) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl_id) < 0)
        TEST_ERROR;
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Pclose(dxpl_id);
        H5Pclose(dcpl_id);
        H5Fclose(file_id);
    }
    H5E_END_TRY
    return 1;
} /* end test_subset_io() */

/* Counts the elements that H5Diterate() visits */
static herr_t
count_cb(void H5_ATTR_UNUSED *elem, hid_t H5_ATTR_UNUSED type_id, unsigned H5_ATTR_UNUSED ndim,
         const hsize_t H5_ATTR_UNUSED *point, void *op_data)
{
    (*(int *)op_data)++;
    return 0;
}

/*-------------------------------------------------------------------------
 * Function:    test_none_selection
 *
 * Purpose:     Uses a selection with no elements where a selection is
 *              iterated over.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_none_selection(hid_t fapl_id)
{
    hid_t   file_id  = H5I_INVALID_HID;
    hid_t   space_id = H5I_INVALID_HID;
    hid_t   copy_id  = H5I_INVALID_HID;
    hid_t   iter_id  = H5I_INVALID_HID;
    hid_t   dset_id  = H5I_INVALID_HID;
    hsize_t dims[2]  = {4, 6};
    hsize_t start[2];
    hsize_t end[2];
    hsize_t offs[4];
    size_t  lens[4];
    size_t  nseq   = 99;
    size_t  nelmts = 99;
    int     data[4][6];
    int     fill    = 7;
    int     visited = 0;
    int     i, j;
    char    filename[1024];

    TESTING("selections with no elements");

    if ((space_id = H5Screate_simple(2, dims, NULL)) < 0)
        TEST_ERROR;
    if (H5Sselect_none(space_id) < 0)
        TEST_ERROR;

    if (H5Sget_select_npoints(space_id) != 0)
        TEST_ERROR;
    if (H5Sget_select_type(space_id) != H5S_SEL_NONE)
        TEST_ERROR;
    if (H5Sselect_valid(space_id) <= 0)
        TEST_ERROR;

    /* There are no bounds for nothing */
    H5E_BEGIN_TRY
    {
        if (H5Sget_select_bounds(space_id, start, end) >= 0)
            TEST_ERROR;
    }
    H5E_END_TRY

    /* A copy still selects nothing */
    if ((copy_id = H5Scopy(space_id)) < 0)
        TEST_ERROR;
    if (H5Sget_select_type(copy_id) != H5S_SEL_NONE)
        TEST_ERROR;
    if (H5Sselect_shape_same(space_id, copy_id) <= 0)
        TEST_ERROR;
    if (H5Sselect_copy(copy_id, space_id) < 0)
        TEST_ERROR;
    if (H5Sclose(copy_id) < 0)
        TEST_ERROR;

    /* Projecting nothing onto another dataspace selects nothing there */
    if ((copy_id = H5Sselect_project_intersection(space_id, space_id, space_id)) < 0)
        TEST_ERROR;
    if (H5Sget_select_npoints(copy_id) != 0)
        TEST_ERROR;
    if (H5Sclose(copy_id) < 0)
        TEST_ERROR;

    /* An iterator has no sequences to return */
    if ((iter_id = H5Ssel_iter_create(space_id, sizeof(int), 0)) < 0)
        TEST_ERROR;
    if (H5Ssel_iter_get_seq_list(iter_id, 4, 1024, &nseq, &nelmts, offs, lens) < 0)
        TEST_ERROR;
    if (nseq != 0 || nelmts != 0)
        TEST_ERROR;
    if (H5Ssel_iter_reset(iter_id, space_id) < 0)
        TEST_ERROR;
    if (H5Ssel_iter_close(iter_id) < 0)
        TEST_ERROR;

    /* Nothing is visited and nothing is filled */
    memset(data, 0, sizeof(data));
    if (H5Diterate(data, H5T_NATIVE_INT, space_id, count_cb, &visited) < 0)
        TEST_ERROR;
    if (visited != 0)
        TEST_ERROR;
    if (H5Dfill(&fill, H5T_NATIVE_INT, data, H5T_NATIVE_INT, space_id) < 0)
        TEST_ERROR;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 6; j++)
            if (data[i][j] != 0)
                TEST_ERROR;

    /* Nothing is read or written */
    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) < 0)
        TEST_ERROR;
    if ((dset_id = H5Dcreate2(file_id, "dset", H5T_NATIVE_INT, space_id, H5P_DEFAULT, H5P_DEFAULT,
                              H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(dset_id, H5T_NATIVE_INT, space_id, space_id, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dread(dset_id, H5T_NATIVE_SHORT, space_id, space_id, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dclose(dset_id) < 0)
        TEST_ERROR;
    if (H5Fclose(file_id) < 0)
        TEST_ERROR;

    if (H5Sclose(space_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Dclose(dset_id);
        H5Fclose(file_id);
        H5Ssel_iter_close(iter_id);
        H5Sclose(copy_id);
        H5Sclose(space_id);
    }
    H5E_END_TRY
    return 1;
} /* end test_none_selection() */

/*-------------------------------------------------------------------------
 * Function:    test_cache_report
 *
 * Purpose:     Turns on the metadata cache's report of automatic size
 *              changes and creates enough objects for the cache to grow.
 *              The report goes to the standard output.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_cache_report(hid_t fapl_id)
{
    hid_t               file_id  = H5I_INVALID_HID;
    hid_t               copy_id  = H5I_INVALID_HID;
    hid_t               group_id = H5I_INVALID_HID;
    H5AC_cache_config_t config;
    char                filename[1024];
    char                name[32];
    unsigned            u;

    TESTING("the metadata cache's report of size changes");
    printf("\n");

    if ((copy_id = H5Pcopy(fapl_id)) < 0)
        TEST_ERROR;
    config.version = H5AC__CURR_CACHE_CONFIG_VERSION;
    if (H5Pget_mdc_config(copy_id, &config) < 0)
        TEST_ERROR;

    /* Start with the smallest cache, look at the hit rate often, and grow
     * and shrink on almost any hit rate
     */
    config.rpt_fcn_enabled        = true;
    config.set_initial_size       = true;
    config.initial_size           = 1024 * 1024;
    config.min_size               = 512 * 1024;
    config.epoch_length           = 4000;
    config.incr_mode              = H5C_incr__threshold;
    config.lower_hr_threshold     = 0.99;
    config.flash_incr_mode        = H5C_flash_incr__add_space;
    config.decr_mode              = H5C_decr__age_out_with_threshold;
    config.upper_hr_threshold     = 0.995;
    config.epochs_before_eviction = 1;
    if (H5Pset_mdc_config(copy_id, &config) < 0)
        TEST_ERROR;

    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));
    if ((file_id = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, copy_id)) < 0)
        TEST_ERROR;

    for (u = 0; u < 4000; u++) {
        snprintf(name, sizeof(name), "group_%05u", u);
        if ((group_id = H5Gcreate2(file_id, name, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Gclose(group_id) < 0)
            TEST_ERROR;
    }
    if (H5Fflush(file_id, H5F_SCOPE_GLOBAL) < 0)
        TEST_ERROR;

    /* Open them all again, which the cache cannot do without misses, and
     * then a few of them repeatedly, which it can
     */
    for (u = 0; u < 8000; u++) {
        snprintf(name, sizeof(name), "group_%05u", u < 4000 ? u : u % 40);
        if ((group_id = H5Gopen2(file_id, name, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Gclose(group_id) < 0)
            TEST_ERROR;
    }

    /* Turn the size changes off, which is also reported */
    config.version = H5AC__CURR_CACHE_CONFIG_VERSION;
    if (H5Fget_mdc_config(file_id, &config) < 0)
        TEST_ERROR;
    config.incr_mode       = H5C_incr__off;
    config.flash_incr_mode = H5C_flash_incr__off;
    config.decr_mode       = H5C_decr__off;
    if (H5Fset_mdc_config(file_id, &config) < 0)
        TEST_ERROR;
    for (u = 0; u < 2000; u++) {
        snprintf(name, sizeof(name), "group_%05u", u);
        if ((group_id = H5Gopen2(file_id, name, H5P_DEFAULT)) < 0)
            TEST_ERROR;
        if (H5Gclose(group_id) < 0)
            TEST_ERROR;
    }

    if (H5Fclose(file_id) < 0)
        TEST_ERROR;
    if (H5Pclose(copy_id) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Gclose(group_id);
        H5Fclose(file_id);
        H5Pclose(copy_id);
    }
    H5E_END_TRY
    return 1;
} /* end test_cache_report() */

int
main(void)
{
    hid_t fapl_id = H5I_INVALID_HID;
    int   nerrors = 0;

    h5_test_init();
    if ((fapl_id = h5_fileaccess()) < 0)
        TEST_ERROR;

    nerrors += test_remove_links(fapl_id);
    nerrors += test_remove_attrs(fapl_id);
    nerrors += test_none_selection(fapl_id);
    nerrors += test_cache_report(fapl_id);

    /* This test changes how compound types are converted and comes last */
    nerrors += test_subset_io(fapl_id);

    if (nerrors)
        goto error;

    h5_cleanup(FILENAME, fapl_id);

    printf("All tests of rarely used paths passed.\n");
    return EXIT_SUCCESS;

error:
    printf("***** %d TEST%s OF RARELY USED PATHS FAILED! *****\n", nerrors, 1 == nerrors ? "" : "S");
    return EXIT_FAILURE;
} /* end main() */
