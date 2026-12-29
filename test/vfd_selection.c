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
 * Purpose: Tests the routines that a file driver uses to carry out vector
 *          and selection I/O requests: the ones that sort a request by
 *          address, and the ones that turn a selection I/O request into
 *          vector or scalar I/O calls of the driver.
 *
 *          No driver for serial I/O has vector or selection callbacks, so
 *          the test has a driver of its own that has them. It keeps the
 *          file in memory and counts the calls of each kind.
 */

#include "H5private.h"
#include "H5FDprivate.h"

#include "h5test.h"

static const char *FILENAME[] = {"vfd_selection", NULL};

/* The number of requests in the sorting tests */
#define NREQS 5

/* The size of the file data in the I/O tests, in elements */
#define NELMTS_FILE 64

/* The address of the data in the file in the I/O tests */
#define DATA_ADDR 16

/* The public I/O routines under test */
typedef herr_t (*write_func_t)(H5FD_t *file, H5FD_mem_t type, hid_t dxpl_id, uint32_t count,
                               hid_t mem_space_ids[], hid_t file_space_ids[], haddr_t offsets[],
                               size_t element_sizes[], const void *bufs[]);
typedef herr_t (*read_func_t)(H5FD_t *file, H5FD_mem_t type, hid_t dxpl_id, uint32_t count,
                              hid_t mem_space_ids[], hid_t file_space_ids[], haddr_t offsets[],
                              size_t element_sizes[], void *bufs[]);

/* The number of calls of each kind that the test driver received */
typedef struct io_counts_t {
    unsigned nselection;   /* Selection I/O calls */
    unsigned nvector;      /* Vector I/O calls */
    unsigned nvector_reqs; /* Requests in the vector I/O calls */
    unsigned nscalar;      /* Scalar I/O calls */
} io_counts_t;

/* The file of the test driver. There is one file at a time. */
#define MEM_FILE_SIZE 1024

static unsigned char mem_file_g[MEM_FILE_SIZE];
static haddr_t       mem_file_eoa_g;
static io_counts_t   counts_g;

/*-------------------------------------------------------------------------
 * The callbacks of the test driver
 *-------------------------------------------------------------------------
 */
static H5FD_t *
mem_vfd_open(const char H5_ATTR_UNUSED *name, unsigned H5_ATTR_UNUSED flags, hid_t H5_ATTR_UNUSED fapl_id,
             haddr_t H5_ATTR_UNUSED maxaddr)
{
    memset(mem_file_g, 0, sizeof(mem_file_g));
    mem_file_eoa_g = 0;

    return (H5FD_t *)calloc(1, sizeof(H5FD_t));
}

static herr_t
mem_vfd_close(H5FD_t *file)
{
    free(file);
    return SUCCEED;
}

static haddr_t
mem_vfd_get_eoa(const H5FD_t H5_ATTR_UNUSED *file, H5FD_mem_t H5_ATTR_UNUSED type)
{
    return mem_file_eoa_g;
}

static herr_t
mem_vfd_set_eoa(H5FD_t H5_ATTR_UNUSED *file, H5FD_mem_t H5_ATTR_UNUSED type, haddr_t addr)
{
    if (addr > MEM_FILE_SIZE)
        return FAIL;
    mem_file_eoa_g = addr;
    return SUCCEED;
}

static haddr_t
mem_vfd_get_eof(const H5FD_t H5_ATTR_UNUSED *file, H5FD_mem_t H5_ATTR_UNUSED type)
{
    return MEM_FILE_SIZE;
}

static herr_t
mem_vfd_read(H5FD_t H5_ATTR_UNUSED *file, H5FD_mem_t H5_ATTR_UNUSED type, hid_t H5_ATTR_UNUSED dxpl_id,
             haddr_t addr, size_t size, void *buf)
{
    if (addr > MEM_FILE_SIZE || size > MEM_FILE_SIZE - addr)
        return FAIL;
    memcpy(buf, mem_file_g + addr, size);
    counts_g.nscalar++;
    return SUCCEED;
}

static herr_t
mem_vfd_write(H5FD_t H5_ATTR_UNUSED *file, H5FD_mem_t H5_ATTR_UNUSED type, hid_t H5_ATTR_UNUSED dxpl_id,
              haddr_t addr, size_t size, const void *buf)
{
    if (addr > MEM_FILE_SIZE || size > MEM_FILE_SIZE - addr)
        return FAIL;
    memcpy(mem_file_g + addr, buf, size);
    counts_g.nscalar++;
    return SUCCEED;
}

static herr_t
mem_vfd_read_vector(H5FD_t H5_ATTR_UNUSED *file, hid_t H5_ATTR_UNUSED dxpl_id, uint32_t count,
                    H5FD_mem_t H5_ATTR_UNUSED types[], haddr_t addrs[], size_t sizes[], void *bufs[])
{
    size_t   size = 0;
    uint32_t u;

    for (u = 0; u < count; u++) {
        /* A size of 0 means that the size before it is that of the requests that follow */
        if (0 == u || sizes[u] != 0)
            size = sizes[u];
        else
            break;
        if (addrs[u] > MEM_FILE_SIZE || size > MEM_FILE_SIZE - addrs[u])
            return FAIL;
        memcpy(bufs[u], mem_file_g + addrs[u], size);
    }
    for (; u < count; u++) {
        if (addrs[u] > MEM_FILE_SIZE || size > MEM_FILE_SIZE - addrs[u])
            return FAIL;
        memcpy(bufs[u], mem_file_g + addrs[u], size);
    }
    counts_g.nvector++;
    counts_g.nvector_reqs += count;
    return SUCCEED;
}

static herr_t
mem_vfd_write_vector(H5FD_t H5_ATTR_UNUSED *file, hid_t H5_ATTR_UNUSED dxpl_id, uint32_t count,
                     H5FD_mem_t H5_ATTR_UNUSED types[], haddr_t addrs[], size_t sizes[], const void *bufs[])
{
    size_t   size = 0;
    uint32_t u;

    for (u = 0; u < count; u++) {
        /* A size of 0 means that the size before it is that of the requests that follow */
        if (0 == u || sizes[u] != 0)
            size = sizes[u];
        else
            break;
        if (addrs[u] > MEM_FILE_SIZE || size > MEM_FILE_SIZE - addrs[u])
            return FAIL;
        memcpy(mem_file_g + addrs[u], bufs[u], size);
    }
    for (; u < count; u++) {
        if (addrs[u] > MEM_FILE_SIZE || size > MEM_FILE_SIZE - addrs[u])
            return FAIL;
        memcpy(mem_file_g + addrs[u], bufs[u], size);
    }
    counts_g.nvector++;
    counts_g.nvector_reqs += count;
    return SUCCEED;
}

/* The selection callbacks do what the routines under test are for: they
 * have the library turn the request into a vector I/O request */
static herr_t
mem_vfd_read_selection(H5FD_t *file, H5FD_mem_t type, hid_t dxpl_id, size_t count, hid_t mem_space_ids[],
                       hid_t file_space_ids[], haddr_t offsets[], size_t element_sizes[], void *bufs[])
{
    counts_g.nselection++;
    return H5FDread_vector_from_selection(file, type, dxpl_id, (uint32_t)count, mem_space_ids, file_space_ids,
                                          offsets, element_sizes, bufs);
}

static herr_t
mem_vfd_write_selection(H5FD_t *file, H5FD_mem_t type, hid_t dxpl_id, size_t count, hid_t mem_space_ids[],
                        hid_t file_space_ids[], haddr_t offsets[], size_t element_sizes[], const void *bufs[])
{
    counts_g.nselection++;
    return H5FDwrite_vector_from_selection(file, type, dxpl_id, (uint32_t)count, mem_space_ids,
                                           file_space_ids, offsets, element_sizes, bufs);
}

static const H5FD_class_t mem_vfd_class_g = {
    H5FD_CLASS_VERSION,       /* struct version        */
    (H5FD_class_value_t)300,  /* value                 */
    "vfd_selection_test_vfd", /* name                  */
    HADDR_MAX,                /* maxaddr               */
    H5F_CLOSE_SEMI,           /* fc_degree             */
    NULL,                     /* terminate             */
    NULL,                     /* sb_size               */
    NULL,                     /* sb_encode             */
    NULL,                     /* sb_decode             */
    0,                        /* fapl_size             */
    NULL,                     /* fapl_get              */
    NULL,                     /* fapl_copy             */
    NULL,                     /* fapl_free             */
    0,                        /* dxpl_size             */
    NULL,                     /* dxpl_copy             */
    NULL,                     /* dxpl_free             */
    mem_vfd_open,             /* open                  */
    mem_vfd_close,            /* close                 */
    NULL,                     /* cmp                   */
    NULL,                     /* query                 */
    NULL,                     /* get_type_map          */
    NULL,                     /* alloc                 */
    NULL,                     /* free                  */
    mem_vfd_get_eoa,          /* get_eoa               */
    mem_vfd_set_eoa,          /* set_eoa               */
    mem_vfd_get_eof,          /* get_eof               */
    NULL,                     /* get_handle            */
    mem_vfd_read,             /* read                  */
    mem_vfd_write,            /* write                 */
    mem_vfd_read_vector,      /* read_vector           */
    mem_vfd_write_vector,     /* write_vector          */
    mem_vfd_read_selection,   /* read_selection        */
    mem_vfd_write_selection,  /* write_selection       */
    NULL,                     /* flush                 */
    NULL,                     /* truncate              */
    NULL,                     /* lock                  */
    NULL,                     /* unlock                */
    NULL,                     /* del                   */
    NULL,                     /* ctl                   */
    H5FD_FLMAP_DICHOTOMY      /* fl_map                */
};

/* Checks the number of calls that the test driver received */
static bool
counts_match(const io_counts_t *expected)
{
    if (counts_g.nselection != expected->nselection || counts_g.nvector != expected->nvector ||
        counts_g.nvector_reqs != expected->nvector_reqs || counts_g.nscalar != expected->nscalar) {
        H5_FAILED();
        printf("    driver calls: %u selection, %u vector with %u requests, %u scalar\n", counts_g.nselection,
               counts_g.nvector, counts_g.nvector_reqs, counts_g.nscalar);
        printf("    expected:     %u selection, %u vector with %u requests, %u scalar\n", expected->nselection,
               expected->nvector, expected->nvector_reqs, expected->nscalar);
        return false;
    }
    return true;
}

/*-------------------------------------------------------------------------
 * Function:    test_sort_vector
 *
 * Purpose:     Tests H5FD_sort_vector_io_req().
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_sort_vector(void)
{
    H5FD_mem_t               types[NREQS];
    haddr_t                  addrs[NREQS];
    size_t                   sizes[NREQS];
    H5_flexible_const_ptr_t  bufs[NREQS];
    char                     data[NREQS];
    H5FD_mem_t              *s_types = NULL;
    haddr_t                 *s_addrs = NULL;
    size_t                  *s_sizes = NULL;
    H5_flexible_const_ptr_t *s_bufs  = NULL;
    bool                     was_sorted;
    herr_t                   ret;
    size_t                   i;

    /* The order of the requests by address */
    static const size_t order[NREQS] = {3, 1, 4, 0, 2};

    TESTING("sorting a vector I/O request");

    /* A request that is in order is returned as it is */
    for (i = 0; i < NREQS; i++) {
        types[i]    = H5FD_MEM_DRAW;
        addrs[i]    = 100 * (i + 1);
        sizes[i]    = 10 + i;
        bufs[i].cvp = &data[i];
    }
    was_sorted = false;
    if (H5FD_sort_vector_io_req(&was_sorted, NREQS, types, addrs, sizes, bufs, &s_types, &s_addrs, &s_sizes,
                                &s_bufs) < 0)
        TEST_ERROR;
    if (!was_sorted)
        TEST_ERROR;
    if (s_types != types || s_addrs != addrs || s_sizes != sizes || s_bufs != bufs)
        TEST_ERROR;
    s_types = NULL;
    s_addrs = NULL;
    s_sizes = NULL;
    s_bufs  = NULL;

    /* An empty request is in order */
    was_sorted = false;
    if (H5FD_sort_vector_io_req(&was_sorted, 0, types, addrs, sizes, bufs, &s_types, &s_addrs, &s_sizes,
                                &s_bufs) < 0)
        TEST_ERROR;
    if (!was_sorted)
        TEST_ERROR;
    s_types = NULL;
    s_addrs = NULL;
    s_sizes = NULL;
    s_bufs  = NULL;

    /* A request that is not in order is copied in order, and each address
     * keeps its type, size and buffer */
    for (i = 0; i < NREQS; i++) {
        types[order[i]]    = (i % 2) ? H5FD_MEM_DRAW : H5FD_MEM_BTREE;
        addrs[order[i]]    = 100 * (i + 1);
        sizes[order[i]]    = 10 + i;
        bufs[order[i]].cvp = &data[i];
    }
    was_sorted = true;
    if (H5FD_sort_vector_io_req(&was_sorted, NREQS, types, addrs, sizes, bufs, &s_types, &s_addrs, &s_sizes,
                                &s_bufs) < 0)
        TEST_ERROR;
    if (was_sorted)
        TEST_ERROR;
    if (s_types == types || s_addrs == addrs || s_sizes == sizes || s_bufs == bufs)
        TEST_ERROR;
    for (i = 0; i < NREQS; i++) {
        if (s_addrs[i] != 100 * (i + 1))
            TEST_ERROR;
        if (s_types[i] != ((i % 2) ? H5FD_MEM_DRAW : H5FD_MEM_BTREE))
            TEST_ERROR;
        if (s_sizes[i] != 10 + i)
            TEST_ERROR;
        if (s_bufs[i].cvp != &data[i])
            TEST_ERROR;
    }
    free(s_types);
    free(s_addrs);
    free(s_sizes);
    free(s_bufs);
    s_types = NULL;
    s_addrs = NULL;
    s_sizes = NULL;
    s_bufs  = NULL;

    /* The arrays of sizes and of types can be cut short: a size of 0 and a
     * type of H5FD_MEM_NOLIST mean that the value before them is that of
     * all the requests that follow. The copies are not cut short. */
    types[0] = H5FD_MEM_OHDR;
    types[1] = H5FD_MEM_LHEAP;
    types[2] = H5FD_MEM_NOLIST;
    sizes[0] = 7;
    sizes[1] = 8;
    sizes[2] = 9;
    sizes[3] = 0;
    was_sorted = true;
    if (H5FD_sort_vector_io_req(&was_sorted, NREQS, types, addrs, sizes, bufs, &s_types, &s_addrs, &s_sizes,
                                &s_bufs) < 0)
        TEST_ERROR;
    if (was_sorted)
        TEST_ERROR;
    for (i = 0; i < NREQS; i++) {
        size_t orig = order[i]; /* Index of the request before it was sorted */

        if (s_addrs[i] != 100 * (i + 1))
            TEST_ERROR;
        if (s_types[i] != (0 == orig ? H5FD_MEM_OHDR : H5FD_MEM_LHEAP))
            TEST_ERROR;
        if (s_sizes[i] != (orig < 2 ? 7 + orig : 9))
            TEST_ERROR;
        if (s_bufs[i].cvp != &data[i])
            TEST_ERROR;
    }
    free(s_types);
    free(s_addrs);
    free(s_sizes);
    free(s_bufs);
    s_types = NULL;
    s_addrs = NULL;
    s_sizes = NULL;
    s_bufs  = NULL;

    /* Two requests at one address are an error, next to each other or not */
    for (i = 0; i < NREQS; i++) {
        types[i] = H5FD_MEM_DRAW;
        addrs[i] = 100 * (i + 1);
        sizes[i] = 10;
    }
    addrs[2] = addrs[1];
    H5E_BEGIN_TRY
    {
        ret = H5FD_sort_vector_io_req(&was_sorted, NREQS, types, addrs, sizes, bufs, &s_types, &s_addrs,
                                      &s_sizes, &s_bufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    if (s_types || s_addrs || s_sizes || s_bufs)
        TEST_ERROR;

    addrs[0] = 300;
    addrs[1] = 100;
    addrs[2] = 300;
    H5E_BEGIN_TRY
    {
        ret = H5FD_sort_vector_io_req(&was_sorted, NREQS, types, addrs, sizes, bufs, &s_types, &s_addrs,
                                      &s_sizes, &s_bufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    if (s_types || s_addrs || s_sizes || s_bufs)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_sort_selection
 *
 * Purpose:     Tests H5FD_sort_selection_io_req(). The routine does not
 *              look at the dataspaces, so their IDs are only numbers.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_sort_selection(void)
{
    hid_t                    mem_space_ids[NREQS];
    hid_t                    file_space_ids[NREQS];
    haddr_t                  offsets[NREQS];
    size_t                   element_sizes[NREQS];
    H5_flexible_const_ptr_t  bufs[NREQS];
    char                     data[NREQS];
    hid_t                   *s_mem_space_ids  = NULL;
    hid_t                   *s_file_space_ids = NULL;
    haddr_t                 *s_offsets        = NULL;
    size_t                  *s_element_sizes  = NULL;
    H5_flexible_const_ptr_t *s_bufs           = NULL;
    bool                     was_sorted;
    herr_t                   ret;
    size_t                   i;

    /* The order of the requests by offset */
    static const size_t order[NREQS] = {2, 4, 0, 3, 1};

    TESTING("sorting a selection I/O request");

    /* A request that is in order is returned as it is */
    for (i = 0; i < NREQS; i++) {
        mem_space_ids[i]  = (hid_t)(1000 + i);
        file_space_ids[i] = (hid_t)(2000 + i);
        offsets[i]        = 100 * (i + 1);
        element_sizes[i]  = 1 + i;
        bufs[i].cvp       = &data[i];
    }
    was_sorted = false;
    if (H5FD_sort_selection_io_req(&was_sorted, NREQS, mem_space_ids, file_space_ids, offsets, element_sizes,
                                   bufs, &s_mem_space_ids, &s_file_space_ids, &s_offsets, &s_element_sizes,
                                   &s_bufs) < 0)
        TEST_ERROR;
    if (!was_sorted)
        TEST_ERROR;
    if (s_mem_space_ids != mem_space_ids || s_file_space_ids != file_space_ids || s_offsets != offsets ||
        s_element_sizes != element_sizes || s_bufs != bufs)
        TEST_ERROR;
    s_mem_space_ids  = NULL;
    s_file_space_ids = NULL;
    s_offsets        = NULL;
    s_element_sizes  = NULL;
    s_bufs           = NULL;

    /* A request that is not in order is copied in order, and each offset
     * keeps its dataspaces, element size and buffer */
    for (i = 0; i < NREQS; i++) {
        mem_space_ids[order[i]]  = (hid_t)(1000 + i);
        file_space_ids[order[i]] = (hid_t)(2000 + i);
        offsets[order[i]]        = 100 * (i + 1);
        element_sizes[order[i]]  = 1 + i;
        bufs[order[i]].cvp       = &data[i];
    }
    was_sorted = true;
    if (H5FD_sort_selection_io_req(&was_sorted, NREQS, mem_space_ids, file_space_ids, offsets, element_sizes,
                                   bufs, &s_mem_space_ids, &s_file_space_ids, &s_offsets, &s_element_sizes,
                                   &s_bufs) < 0)
        TEST_ERROR;
    if (was_sorted)
        TEST_ERROR;
    if (s_mem_space_ids == mem_space_ids || s_file_space_ids == file_space_ids || s_offsets == offsets ||
        s_element_sizes == element_sizes || s_bufs == bufs)
        TEST_ERROR;
    for (i = 0; i < NREQS; i++) {
        if (s_offsets[i] != 100 * (i + 1))
            TEST_ERROR;
        if (s_mem_space_ids[i] != (hid_t)(1000 + i) || s_file_space_ids[i] != (hid_t)(2000 + i))
            TEST_ERROR;
        if (s_element_sizes[i] != 1 + i)
            TEST_ERROR;
        if (s_bufs[i].cvp != &data[i])
            TEST_ERROR;
    }
    free(s_mem_space_ids);
    free(s_file_space_ids);
    free(s_offsets);
    free(s_element_sizes);
    free(s_bufs);
    s_mem_space_ids  = NULL;
    s_file_space_ids = NULL;
    s_offsets        = NULL;
    s_element_sizes  = NULL;
    s_bufs           = NULL;

    /* The arrays of element sizes and of buffers can be cut short: a size
     * of 0 and a null buffer mean that the value before them is that of
     * all the requests that follow. The copies are not cut short. */
    element_sizes[0] = 4;
    element_sizes[1] = 8;
    element_sizes[2] = 0;
    bufs[0].cvp      = &data[0];
    bufs[1].cvp      = &data[1];
    bufs[2].cvp      = &data[2];
    bufs[3].cvp      = NULL;
    was_sorted       = true;
    if (H5FD_sort_selection_io_req(&was_sorted, NREQS, mem_space_ids, file_space_ids, offsets, element_sizes,
                                   bufs, &s_mem_space_ids, &s_file_space_ids, &s_offsets, &s_element_sizes,
                                   &s_bufs) < 0)
        TEST_ERROR;
    if (was_sorted)
        TEST_ERROR;
    for (i = 0; i < NREQS; i++) {
        size_t orig = order[i]; /* Index of the request before it was sorted */

        if (s_offsets[i] != 100 * (i + 1))
            TEST_ERROR;
        if (s_mem_space_ids[i] != (hid_t)(1000 + i) || s_file_space_ids[i] != (hid_t)(2000 + i))
            TEST_ERROR;
        if (s_element_sizes[i] != (0 == orig ? 4 : 8))
            TEST_ERROR;
        if (s_bufs[i].cvp != &data[MIN(orig, 2)])
            TEST_ERROR;
    }
    free(s_mem_space_ids);
    free(s_file_space_ids);
    free(s_offsets);
    free(s_element_sizes);
    free(s_bufs);
    s_mem_space_ids  = NULL;
    s_file_space_ids = NULL;
    s_offsets        = NULL;
    s_element_sizes  = NULL;
    s_bufs           = NULL;

    /* Two requests at one offset are an error, next to each other or not */
    for (i = 0; i < NREQS; i++) {
        offsets[i]       = 100 * (i + 1);
        element_sizes[i] = 1;
        bufs[i].cvp      = &data[i];
    }
    offsets[4] = offsets[3];
    H5E_BEGIN_TRY
    {
        ret = H5FD_sort_selection_io_req(&was_sorted, NREQS, mem_space_ids, file_space_ids, offsets,
                                         element_sizes, bufs, &s_mem_space_ids, &s_file_space_ids, &s_offsets,
                                         &s_element_sizes, &s_bufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    if (s_mem_space_ids || s_file_space_ids || s_offsets || s_element_sizes || s_bufs)
        TEST_ERROR;

    offsets[0] = 500;
    offsets[1] = 200;
    offsets[4] = 500;
    H5E_BEGIN_TRY
    {
        ret = H5FD_sort_selection_io_req(&was_sorted, NREQS, mem_space_ids, file_space_ids, offsets,
                                         element_sizes, bufs, &s_mem_space_ids, &s_file_space_ids, &s_offsets,
                                         &s_element_sizes, &s_bufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    if (s_mem_space_ids || s_file_space_ids || s_offsets || s_element_sizes || s_bufs)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_from_selection
 *
 * Purpose:     Writes data with selections through a public routine for
 *              selection I/O, and reads it back through the matching
 *              routine and with plain reads. With the test driver, the
 *              number of driver calls of each kind that the write and the
 *              read must make is checked.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_from_selection(hid_t fapl_id, const char *name, write_func_t write_func, read_func_t read_func,
                    const io_counts_t *expected_counts)
{
    H5FD_t     *file = NULL;
    char        filename[1024];
    hid_t       mem_space_ids[3]  = {H5I_INVALID_HID, H5I_INVALID_HID, H5I_INVALID_HID};
    hid_t       file_space_ids[3] = {H5I_INVALID_HID, H5I_INVALID_HID, H5I_INVALID_HID};
    haddr_t     offsets[3];
    size_t      element_sizes[3];
    const void *wbufs[3];
    void       *rbufs[3];
    int32_t     wdata_all[NELMTS_FILE];  /* First request: every element */
    int32_t     wdata_rows[4][8];        /* Second request: columns of a 2-D buffer */
    int32_t     wdata_pts[NELMTS_FILE];  /* Third request: points */
    int32_t     rdata_all[NELMTS_FILE];
    int32_t     rdata_rows[4][8];
    int32_t     rdata_pts[NELMTS_FILE];
    int32_t     expected[3][NELMTS_FILE]; /* The file data of each request */
    int32_t     file_data[NELMTS_FILE];
    hsize_t     dims[1]       = {NELMTS_FILE};
    hsize_t     dims2[2]      = {4, 8};
    hsize_t     start[2], stride[2], count[2], block[2];
    hsize_t     points[4]     = {50, 3, 17, 9}; /* Not in order */
    haddr_t     request_addr[3];
    herr_t      ret;
    int         i, j;
    unsigned    u;

    TESTING(name);

    h5_fixname(FILENAME[0], fapl_id, filename, sizeof(filename));

    if (NULL == (file = H5FDopen(filename, H5F_ACC_RDWR | H5F_ACC_CREAT | H5F_ACC_TRUNC, fapl_id, HADDR_UNDEF)))
        TEST_ERROR;

    /* The data of the three requests are one after the other in the file */
    for (u = 0; u < 3; u++)
        request_addr[u] = DATA_ADDR + u * NELMTS_FILE * sizeof(int32_t);
    if (H5FDset_eoa(file, H5FD_MEM_DRAW, DATA_ADDR + 3 * NELMTS_FILE * sizeof(int32_t)) < 0)
        TEST_ERROR;

    /* Fill the file with a value that the test does not write */
    for (i = 0; i < NELMTS_FILE; i++)
        file_data[i] = -1;
    for (u = 0; u < 3; u++)
        if (H5FDwrite(file, H5FD_MEM_DRAW, H5P_DEFAULT, request_addr[u], sizeof(file_data), file_data) < 0)
            TEST_ERROR;

    for (u = 0; u < 3; u++)
        for (i = 0; i < NELMTS_FILE; i++)
            expected[u][i] = -1;

    /* First request: every element of the memory buffer to every element
     * of the file data */
    if ((mem_space_ids[0] = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    if ((file_space_ids[0] = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    for (i = 0; i < NELMTS_FILE; i++) {
        wdata_all[i]   = 1000 + i;
        expected[0][i] = 1000 + i;
    }

    /* Second request: columns 1, 3, 5 and 7 of a 2-D memory buffer to every
     * third element of the file data from element 1, which are 16 runs of
     * one element in both */
    if ((mem_space_ids[1] = H5Screate_simple(2, dims2, NULL)) < 0)
        TEST_ERROR;
    start[0]  = 0;
    start[1]  = 1;
    stride[0] = 1;
    stride[1] = 2;
    count[0]  = 4;
    count[1]  = 4;
    block[0]  = 1;
    block[1]  = 1;
    if (H5Sselect_hyperslab(mem_space_ids[1], H5S_SELECT_SET, start, stride, count, block) < 0)
        TEST_ERROR;
    if ((file_space_ids[1] = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    start[0]  = 1;
    stride[0] = 3;
    count[0]  = 16;
    block[0]  = 1;
    if (H5Sselect_hyperslab(file_space_ids[1], H5S_SELECT_SET, start, stride, count, block) < 0)
        TEST_ERROR;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 8; j++)
            wdata_rows[i][j] = 2000 + 10 * i + j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            expected[1][1 + 3 * (4 * i + j)] = wdata_rows[i][2 * j + 1];

    /* Third request: the first 4 elements of the memory buffer to 4 points
     * of the file data, which are not in order */
    if ((mem_space_ids[2] = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    start[0]  = 0;
    stride[0] = 1;
    count[0]  = 4;
    block[0]  = 1;
    if (H5Sselect_hyperslab(mem_space_ids[2], H5S_SELECT_SET, start, stride, count, block) < 0)
        TEST_ERROR;
    if ((file_space_ids[2] = H5Screate_simple(1, dims, NULL)) < 0)
        TEST_ERROR;
    if (H5Sselect_elements(file_space_ids[2], H5S_SELECT_SET, 4, points) < 0)
        TEST_ERROR;
    for (i = 0; i < NELMTS_FILE; i++)
        wdata_pts[i] = 3000 + i;
    for (i = 0; i < 4; i++)
        expected[2][points[i]] = 3000 + i;

    /* Write the three requests in one call. The requests are not in the
     * order of their offsets, and the array of element sizes is cut short. */
    offsets[0]       = request_addr[1];
    offsets[1]       = request_addr[0];
    offsets[2]       = request_addr[2];
    element_sizes[0] = sizeof(int32_t);
    element_sizes[1] = 0;
    element_sizes[2] = 0;
    wbufs[0]         = wdata_rows;
    wbufs[1]         = wdata_all;
    wbufs[2]         = wdata_pts;
    {
        hid_t mspaces[3] = {mem_space_ids[1], mem_space_ids[0], mem_space_ids[2]};
        hid_t fspaces[3] = {file_space_ids[1], file_space_ids[0], file_space_ids[2]};

        memset(&counts_g, 0, sizeof(counts_g));
        if (write_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 3, mspaces, fspaces, offsets, element_sizes, wbufs) <
            0)
            TEST_ERROR;
        if (expected_counts && !counts_match(expected_counts))
            goto error;
    }

    /* A request for nothing does nothing */
    if (write_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 0, NULL, NULL, NULL, NULL, NULL) < 0)
        TEST_ERROR;

    /* Read the file data with plain reads */
    for (u = 0; u < 3; u++) {
        memset(file_data, 0, sizeof(file_data));
        if (H5FDread(file, H5FD_MEM_DRAW, H5P_DEFAULT, request_addr[u], sizeof(file_data), file_data) < 0)
            TEST_ERROR;
        for (i = 0; i < NELMTS_FILE; i++)
            if (file_data[i] != expected[u][i]) {
                H5_FAILED();
                printf("    request %u, element %d of the file data: read %d, expected %d\n", u, i,
                       (int)file_data[i], (int)expected[u][i]);
                goto error;
            }
    }

    /* Read the three requests back with the same selections, in the order
     * of their offsets and with a data transfer property list */
    for (i = 0; i < NELMTS_FILE; i++) {
        rdata_all[i] = -2;
        rdata_pts[i] = -2;
    }
    for (i = 0; i < 4; i++)
        for (j = 0; j < 8; j++)
            rdata_rows[i][j] = -2;
    for (u = 0; u < 3; u++) {
        offsets[u]       = request_addr[u];
        element_sizes[u] = sizeof(int32_t);
    }
    rbufs[0] = rdata_all;
    rbufs[1] = rdata_rows;
    rbufs[2] = rdata_pts;
    {
        hid_t dxpl_id = H5I_INVALID_HID;

        if ((dxpl_id = H5Pcreate(H5P_DATASET_XFER)) < 0)
            TEST_ERROR;
        memset(&counts_g, 0, sizeof(counts_g));
        ret = read_func(file, H5FD_MEM_DRAW, dxpl_id, 3, mem_space_ids, file_space_ids, offsets,
                        element_sizes, rbufs);
        if (H5Pclose(dxpl_id) < 0)
            TEST_ERROR;
        if (ret < 0)
            TEST_ERROR;
        if (expected_counts && !counts_match(expected_counts))
            goto error;
    }
    if (read_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 0, NULL, NULL, NULL, NULL, NULL) < 0)
        TEST_ERROR;

    /* The selected elements have the data that was written, and the others
     * were not changed */
    for (i = 0; i < NELMTS_FILE; i++) {
        if (rdata_all[i] != wdata_all[i])
            TEST_ERROR;
        if (rdata_pts[i] != (i < 4 ? wdata_pts[i] : -2))
            TEST_ERROR;
    }
    for (i = 0; i < 4; i++)
        for (j = 0; j < 8; j++) {
            bool selected = (1 == j % 2);

            if (rdata_rows[i][j] != (selected ? wdata_rows[i][j] : -2))
                TEST_ERROR;
        }

    /* Arguments that are not valid */
    H5E_BEGIN_TRY
    {
        ret = read_func(NULL, H5FD_MEM_DRAW, H5P_DEFAULT, 3, mem_space_ids, file_space_ids, offsets,
                        element_sizes, rbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    H5E_BEGIN_TRY
    {
        ret = write_func(NULL, H5FD_MEM_DRAW, H5P_DEFAULT, 3, mem_space_ids, file_space_ids, offsets,
                         element_sizes, wbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;

    /* Each array is needed when there are requests */
    for (u = 0; u < 5; u++) {
        H5E_BEGIN_TRY
        {
            ret = read_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 3, 0 == u ? NULL : mem_space_ids,
                            1 == u ? NULL : file_space_ids, 2 == u ? NULL : offsets,
                            3 == u ? NULL : element_sizes, 4 == u ? NULL : rbufs);
        }
        H5E_END_TRY
        if (ret >= 0)
            TEST_ERROR;
        H5E_BEGIN_TRY
        {
            ret = write_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 3, 0 == u ? NULL : mem_space_ids,
                             1 == u ? NULL : file_space_ids, 2 == u ? NULL : offsets,
                             3 == u ? NULL : element_sizes, 4 == u ? NULL : wbufs);
        }
        H5E_END_TRY
        if (ret >= 0)
            TEST_ERROR;
    }

    /* The first element size and the first buffer cannot be left out */
    element_sizes[0] = 0;
    H5E_BEGIN_TRY
    {
        ret = read_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 3, mem_space_ids, file_space_ids, offsets,
                        element_sizes, rbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    H5E_BEGIN_TRY
    {
        ret = write_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 3, mem_space_ids, file_space_ids, offsets,
                         element_sizes, wbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    element_sizes[0] = sizeof(int32_t);

    rbufs[0] = NULL;
    wbufs[0] = NULL;
    H5E_BEGIN_TRY
    {
        ret = read_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 3, mem_space_ids, file_space_ids, offsets,
                        element_sizes, rbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    H5E_BEGIN_TRY
    {
        ret = write_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 3, mem_space_ids, file_space_ids, offsets,
                         element_sizes, wbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    rbufs[0] = rdata_all;
    wbufs[0] = wdata_all;

    /* The property list must be a data transfer property list */
    H5E_BEGIN_TRY
    {
        ret = read_func(file, H5FD_MEM_DRAW, fapl_id, 3, mem_space_ids, file_space_ids, offsets,
                        element_sizes, rbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    H5E_BEGIN_TRY
    {
        ret = write_func(file, H5FD_MEM_DRAW, fapl_id, 3, mem_space_ids, file_space_ids, offsets,
                         element_sizes, wbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;

    /* The selections of a request must have the same number of elements */
    H5E_BEGIN_TRY
    {
        ret = read_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 1, &mem_space_ids[0], &file_space_ids[1], offsets,
                        element_sizes, rbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;
    H5E_BEGIN_TRY
    {
        ret = write_func(file, H5FD_MEM_DRAW, H5P_DEFAULT, 1, &mem_space_ids[0], &file_space_ids[1], offsets,
                         element_sizes, wbufs);
    }
    H5E_END_TRY
    if (ret >= 0)
        TEST_ERROR;

    for (u = 0; u < 3; u++) {
        if (H5Sclose(mem_space_ids[u]) < 0)
            TEST_ERROR;
        mem_space_ids[u] = H5I_INVALID_HID;
        if (H5Sclose(file_space_ids[u]) < 0)
            TEST_ERROR;
        file_space_ids[u] = H5I_INVALID_HID;
    }
    if (H5FDclose(file) < 0)
        TEST_ERROR;
    file = NULL;

    /* The file has no HDF5 metadata, so it is not one that h5_cleanup() can
     * delete. The test driver does not make a file. */
    if (!expected_counts && HDremove(filename) < 0)
        TEST_ERROR;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        for (u = 0; u < 3; u++) {
            H5Sclose(mem_space_ids[u]);
            H5Sclose(file_space_ids[u]);
        }
        if (file)
            H5FDclose(file);
    }
    H5E_END_TRY
    return 1;
}

int
main(void)
{
    hid_t fapl_id     = H5I_INVALID_HID;
    hid_t mem_fapl_id = H5I_INVALID_HID;
    hid_t mem_vfd_id  = H5I_INVALID_HID;
    int   nerrors     = 0;

    /* The three requests of the I/O tests are 1, 16 and 4 runs of elements.
     * The test driver gets them as one selection I/O call that it has
     * turned into one vector I/O call, as one vector I/O call, or as a
     * scalar I/O call for each run. */
    static const io_counts_t selection_counts = {1, 1, 21, 0};
    static const io_counts_t vector_counts    = {0, 1, 21, 0};
    static const io_counts_t scalar_counts    = {0, 0, 0, 21};

    h5_test_init();

    /* The driver calls are made directly, so the test picks the driver */
    if ((fapl_id = H5Pcreate(H5P_FILE_ACCESS)) < 0)
        goto error;
    if (H5Pset_fapl_sec2(fapl_id) < 0)
        goto error;

    if ((mem_vfd_id = H5FDregister(&mem_vfd_class_g)) < 0)
        goto error;
    if ((mem_fapl_id = H5Pcreate(H5P_FILE_ACCESS)) < 0)
        goto error;
    if (H5Pset_driver(mem_fapl_id, mem_vfd_id, NULL) < 0)
        goto error;

    nerrors += test_sort_vector();
    nerrors += test_sort_selection();

    /* A driver that has only scalar I/O callbacks */
    nerrors += test_from_selection(fapl_id, "selection I/O, scalar driver", H5FDwrite_selection,
                                   H5FDread_selection, NULL);
    nerrors += test_from_selection(fapl_id, "selection I/O as vector I/O, scalar driver",
                                   H5FDwrite_vector_from_selection, H5FDread_vector_from_selection, NULL);
    nerrors += test_from_selection(fapl_id, "selection I/O as scalar I/O, scalar driver",
                                   H5FDwrite_from_selection, H5FDread_from_selection, NULL);

    /* A driver that has all the callbacks */
    nerrors += test_from_selection(mem_fapl_id, "selection I/O, driver with all callbacks", H5FDwrite_selection,
                                   H5FDread_selection, &selection_counts);
    nerrors += test_from_selection(mem_fapl_id, "selection I/O as vector I/O, driver with all callbacks",
                                   H5FDwrite_vector_from_selection, H5FDread_vector_from_selection,
                                   &vector_counts);
    nerrors += test_from_selection(mem_fapl_id, "selection I/O as scalar I/O, driver with all callbacks",
                                   H5FDwrite_from_selection, H5FDread_from_selection, &scalar_counts);

    if (nerrors)
        goto error;

    if (H5Pclose(mem_fapl_id) < 0)
        goto error;
    if (H5FDunregister(mem_vfd_id) < 0)
        goto error;

    if (H5Pclose(fapl_id) < 0)
        goto error;

    puts("All file driver selection I/O tests passed.");

    exit(EXIT_SUCCESS);

error:
    printf("***** %d FAILURE%s! *****\n", nerrors, 1 == nerrors ? "" : "S");
    exit(EXIT_FAILURE);
}
