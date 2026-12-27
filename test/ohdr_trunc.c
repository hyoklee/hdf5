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
 * Purpose:     Tests that truncated object header messages are rejected.
 *
 *              Each message of each object header in a file is shortened in
 *              turn, with the cut-off part turned into a null message so that
 *              the rest of the header stays valid.  The message's decoder
 *              then runs out of bytes part way through.  Opening and
 *              inspecting the object may fail or succeed, but must not crash
 *              or read past the end of the message.
 */

#include "h5test.h"

#include "H5CXprivate.h" /* API Contexts                             */
#include "H5VLprivate.h" /* Virtual Object Layer                     */

/*
 * This file needs to access private datatypes from the H5O package.
 */
#define H5O_FRIEND /* suppress error about including H5Opkg */
#include "H5Opkg.h"

#define H5F_FRIEND /* suppress error about including H5Fpkg */
#include "H5Fpkg.h"

static const char *FILENAME[] = {"ohdr_trunc", "ohdr_trunc_ext", "ohdr_trunc_fsinfo", NULL};

/* Maximum number of messages tracked for one object header */
#define MAX_SITES 40

/* Where one object header message is in the file */
typedef struct {
    haddr_t  oh_addr;    /* Address of the object header */
    haddr_t  chunk_addr; /* Address of the chunk holding the message */
    size_t   chunk_size; /* Size of that chunk, with any checksum */
    size_t   hdr_off;    /* Offset of the message's header in the chunk */
    size_t   raw_size;   /* Size of the message's data */
    unsigned hdr_size;   /* Size of a message header */
    unsigned type_id;    /* Type of the message */
    bool     checksum;   /* Whether the chunk ends with a checksum */
    bool     aligned;    /* Whether message sizes are multiples of 8 */
} msg_site_t;

/* The objects whose headers are tested */
static const char *OBJ_NAMES[] = {"/",          "/grp",         "/grp/sub",        "/ctype",
                                  "/chunked",   "/compact",     "/contig",         "/external",
                                  "/committed", "/grp/virtual", "/grp/sub/scalar", NULL};

/* Counts of what happened to the damaged files */
static unsigned long n_rejected_g = 0;
static unsigned long n_accepted_g = 0;

/*-------------------------------------------------------------------------
 * Function:    attr_cb
 *
 * Purpose:     Attribute iteration callback: open the attribute and look at
 *              its datatype and dataspace.
 *-------------------------------------------------------------------------
 */
static herr_t
attr_cb(hid_t loc_id, const char *name, const H5A_info_t H5_ATTR_UNUSED *ainfo, void *_ok)
{
    bool *ok  = (bool *)_ok;
    hid_t aid = H5I_INVALID_HID;
    hid_t tid = H5I_INVALID_HID;
    hid_t sid = H5I_INVALID_HID;

    if ((aid = H5Aopen(loc_id, name, H5P_DEFAULT)) < 0)
        *ok = false;
    else {
        if ((tid = H5Aget_type(aid)) < 0)
            *ok = false;
        else {
            if (0 == H5Tget_size(tid))
                *ok = false;
            H5Tclose(tid);
        }
        if ((sid = H5Aget_space(aid)) < 0)
            *ok = false;
        else {
            if (H5Sget_simple_extent_npoints(sid) < 0)
                *ok = false;
            H5Sclose(sid);
        }
        H5Aclose(aid);
    }

    return H5_ITER_CONT;
} /* end attr_cb() */

/*-------------------------------------------------------------------------
 * Function:    link_cb
 *
 * Purpose:     Link iteration callback: read the link's value, if it has one.
 *-------------------------------------------------------------------------
 */
static herr_t
link_cb(hid_t loc_id, const char *name, const H5L_info2_t *linfo, void *_ok)
{
    bool *ok = (bool *)_ok;
    char  val[256];

    if (linfo->type != H5L_TYPE_HARD && linfo->u.val_size <= sizeof(val))
        if (H5Lget_val(loc_id, name, val, sizeof(val), H5P_DEFAULT) < 0)
            *ok = false;

    return H5_ITER_CONT;
} /* end link_cb() */

/*-------------------------------------------------------------------------
 * Function:    exercise_object
 *
 * Purpose:     Open the file and the named object and make the library
 *              decode as many of the object header's messages as possible.
 *
 * Return:      true if every call succeeded, false otherwise
 *-------------------------------------------------------------------------
 */
static bool
exercise_object(const char *filename, hid_t fapl, const char *name)
{
    H5O_info2_t        oinfo;
    H5O_native_info_t  ninfo;
    H5G_info_t         ginfo;
    H5D_space_status_t space_status;
    char               comment[64];
    hid_t              fid = H5I_INVALID_HID;
    hid_t              oid = H5I_INVALID_HID;
    hid_t              tid = H5I_INVALID_HID;
    hid_t              sid = H5I_INVALID_HID;
    hid_t              pid = H5I_INVALID_HID;
    bool               ok  = true;

    H5E_BEGIN_TRY
    {
        if ((fid = H5Fopen(filename, H5F_ACC_RDONLY, fapl)) < 0)
            ok = false;
        else if ((oid = H5Oopen(fid, name, H5P_DEFAULT)) < 0)
            ok = false;
        else {
            if (H5Oget_info3(oid, &oinfo, H5O_INFO_ALL) < 0)
                ok = false;
            if (H5Oget_native_info(oid, &ninfo, H5O_NATIVE_INFO_ALL) < 0)
                ok = false;
            if (H5Oget_comment(oid, comment, sizeof(comment)) < 0)
                ok = false;
            if (H5Aiterate2(oid, H5_INDEX_NAME, H5_ITER_NATIVE, NULL, attr_cb, &ok) < 0)
                ok = false;

            switch (H5Iget_type(oid)) {
                case H5I_GROUP:
                    if (H5Gget_info(oid, &ginfo) < 0)
                        ok = false;
                    if (H5Literate2(oid, H5_INDEX_NAME, H5_ITER_NATIVE, NULL, link_cb, &ok) < 0)
                        ok = false;
                    if ((pid = H5Gget_create_plist(oid)) < 0)
                        ok = false;
                    break;

                case H5I_DATATYPE:
                    if (0 == H5Tget_size(oid))
                        ok = false;
                    if (H5Tget_nmembers(oid) < 0)
                        ok = false;
                    if ((pid = H5Tget_create_plist(oid)) < 0)
                        ok = false;
                    break;

                case H5I_DATASET:
                    if ((tid = H5Dget_type(oid)) < 0)
                        ok = false;
                    if ((sid = H5Dget_space(oid)) < 0)
                        ok = false;
                    if ((pid = H5Dget_create_plist(oid)) < 0)
                        ok = false;
                    if (H5Dget_space_status(oid, &space_status) < 0)
                        ok = false;
                    (void)H5Dget_storage_size(oid);
                    break;

                case H5I_UNINIT:
                case H5I_BADID:
                case H5I_FILE:
                case H5I_DATASPACE:
                case H5I_MAP:
                case H5I_ATTR:
                case H5I_VFL:
                case H5I_VOL:
                case H5I_GENPROP_CLS:
                case H5I_GENPROP_LST:
                case H5I_ERROR_CLASS:
                case H5I_ERROR_MSG:
                case H5I_ERROR_STACK:
                case H5I_SPACE_SEL_ITER:
                case H5I_EVENTSET:
                case H5I_NTYPES:
                default:
                    ok = false;
                    break;
            } /* end switch */
        }     /* end else */

        H5Pclose(pid);
        H5Sclose(sid);
        H5Tclose(tid);
        H5Oclose(oid);
        H5Fclose(fid);
    }
    H5E_END_TRY

    return ok;
} /* end exercise_object() */

/*-------------------------------------------------------------------------
 * Function:    build_file
 *
 * Purpose:     Create a file with a variety of object header messages.
 *
 * Return:      SUCCEED/FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
build_file(const char *filename, const char *ext_filename, hid_t fapl, bool new_format)
{
    hid_t         fid = H5I_INVALID_HID, gid = H5I_INVALID_HID, gid2 = H5I_INVALID_HID;
    hid_t         did = H5I_INVALID_HID, aid = H5I_INVALID_HID, sid = H5I_INVALID_HID;
    hid_t         dcpl = H5I_INVALID_HID, gcpl = H5I_INVALID_HID, vsid = H5I_INVALID_HID;
    hid_t         ctype = H5I_INVALID_HID, inner = H5I_INVALID_HID, tid = H5I_INVALID_HID;
    hsize_t       dims[2]    = {4, 6};
    hsize_t       maxdims[2] = {H5S_UNLIMITED, 6};
    hsize_t       chunk[2]   = {2, 3};
    hsize_t       adims[1]   = {3};
    hsize_t       start[2]   = {0, 0};
    hsize_t       count[2]   = {2, 6};
    int           fill       = -7;
    int           data[4][6];
    unsigned char cdata[2 * 64];
    int           enum_val;
    unsigned      u, v;

    for (u = 0; u < 4; u++)
        for (v = 0; v < 6; v++)
            data[u][v] = (int)(u * 10 + v);
    memset(cdata, 0, sizeof(cdata));

    if ((fid = H5Fcreate(filename, H5F_ACC_TRUNC, H5P_DEFAULT, fapl)) < 0)
        TEST_ERROR;

    /* Groups: creation order tracking, links of each kind, a comment */
    if ((gcpl = H5Pcreate(H5P_GROUP_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_link_creation_order(gcpl, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if (H5Pset_attr_creation_order(gcpl, H5P_CRT_ORDER_TRACKED) < 0)
        TEST_ERROR;
    if (H5Pset_est_link_info(gcpl, 4, 12) < 0)
        TEST_ERROR;
    if ((gid = H5Gcreate2(fid, "grp", H5P_DEFAULT, gcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if ((gid2 = H5Gcreate2(gid, "sub", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Lcreate_soft("/contig", gid, "soft", H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;
    if (H5Lcreate_external("other.h5", "/somewhere", gid, "ext", H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;
    if (H5Oset_comment(gid, "a comment") < 0)
        TEST_ERROR;

    /* Compound datatype with one member of each interesting class */
    if ((inner = H5Tcreate(H5T_COMPOUND, 12)) < 0)
        TEST_ERROR;
    if (H5Tinsert(inner, "x", 0, H5T_STD_I32LE) < 0)
        TEST_ERROR;
    if (H5Tinsert(inner, "y", 4, H5T_IEEE_F64BE) < 0)
        TEST_ERROR;
    if ((ctype = H5Tcreate(H5T_COMPOUND, 64)) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "inner", 0, inner) < 0)
        TEST_ERROR;
    if ((tid = H5Tarray_create2(H5T_STD_U16LE, 1, adims)) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "array", 12, tid) < 0)
        TEST_ERROR;
    if (H5Tclose(tid) < 0)
        TEST_ERROR;
    if ((tid = H5Tenum_create(H5T_STD_I32LE)) < 0)
        TEST_ERROR;
    enum_val = 0;
    if (H5Tenum_insert(tid, "RED", &enum_val) < 0)
        TEST_ERROR;
    enum_val = 1;
    if (H5Tenum_insert(tid, "GREEN", &enum_val) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "enum", 18, tid) < 0)
        TEST_ERROR;
    if (H5Tclose(tid) < 0)
        TEST_ERROR;
    if ((tid = H5Tcopy(H5T_C_S1)) < 0)
        TEST_ERROR;
    if (H5Tset_size(tid, 10) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "string", 22, tid) < 0)
        TEST_ERROR;
    if (H5Tclose(tid) < 0)
        TEST_ERROR;
    if ((tid = H5Tcreate(H5T_OPAQUE, 4)) < 0)
        TEST_ERROR;
    if (H5Tset_tag(tid, "an opaque tag") < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "opaque", 32, tid) < 0)
        TEST_ERROR;
    if (H5Tclose(tid) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "bitfield", 36, H5T_STD_B32LE) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "objref", 40, H5T_STD_REF_OBJ) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "time", 48, H5T_UNIX_D32LE) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "float", 52, H5T_IEEE_F32LE) < 0)
        TEST_ERROR;
    if (H5Tinsert(ctype, "last", 56, H5T_STD_I64BE) < 0)
        TEST_ERROR;

    /* Committed copy of the datatype, with an attribute */
    if ((tid = H5Tcopy(ctype)) < 0)
        TEST_ERROR;
    if (H5Tcommit2(fid, "ctype", tid, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;
    if ((sid = H5Screate(H5S_SCALAR)) < 0)
        TEST_ERROR;
    if ((aid = H5Acreate2(tid, "note", H5T_STD_I16BE, sid, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Aclose(aid) < 0)
        TEST_ERROR;

    /* Dataset of the committed datatype (shared datatype message) */
    if ((did = H5Dcreate2(fid, "committed", tid, sid, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if ((did = H5Dcreate2(gid2, "scalar", H5T_NATIVE_DOUBLE, sid, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if (H5Sclose(sid) < 0)
        TEST_ERROR;
    if (H5Tclose(tid) < 0)
        TEST_ERROR;

    /* Chunked, filtered, extensible dataset with a fill value and attributes */
    if ((sid = H5Screate_simple(2, dims, maxdims)) < 0)
        TEST_ERROR;
    if ((dcpl = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_chunk(dcpl, 2, chunk) < 0)
        TEST_ERROR;
    if (H5Pset_shuffle(dcpl) < 0)
        TEST_ERROR;
    if (H5Pset_fletcher32(dcpl) < 0)
        TEST_ERROR;
    if (H5Pset_fill_value(dcpl, H5T_NATIVE_INT, &fill) < 0)
        TEST_ERROR;
    if (H5Pset_attr_creation_order(dcpl, H5P_CRT_ORDER_TRACKED | H5P_CRT_ORDER_INDEXED) < 0)
        TEST_ERROR;
    if ((did = H5Dcreate2(fid, "chunked", H5T_STD_I32LE, sid, H5P_DEFAULT, dcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(did, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Sclose(sid) < 0)
        TEST_ERROR;
    if ((sid = H5Screate_simple(1, adims, NULL)) < 0)
        TEST_ERROR;
    if ((aid = H5Acreate2(did, "compound attribute", ctype, sid, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Aclose(aid) < 0)
        TEST_ERROR;
    if ((tid = H5Tcopy(H5T_C_S1)) < 0)
        TEST_ERROR;
    if (H5Tset_size(tid, H5T_VARIABLE) < 0)
        TEST_ERROR;
    if ((aid = H5Acreate2(did, "string attribute", tid, sid, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Aclose(aid) < 0)
        TEST_ERROR;
    if (H5Tclose(tid) < 0)
        TEST_ERROR;
    if (H5Sclose(sid) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl) < 0)
        TEST_ERROR;

    /* Compact dataset of the compound datatype */
    if ((sid = H5Screate_simple(1, count, NULL)) < 0)
        TEST_ERROR;
    if ((dcpl = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_layout(dcpl, H5D_COMPACT) < 0)
        TEST_ERROR;
    if ((did = H5Dcreate2(fid, "compact", ctype, sid, H5P_DEFAULT, dcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(did, ctype, H5S_ALL, H5S_ALL, H5P_DEFAULT, cdata) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl) < 0)
        TEST_ERROR;
    if (H5Sclose(sid) < 0)
        TEST_ERROR;

    /* Contiguous dataset */
    if ((sid = H5Screate_simple(2, dims, NULL)) < 0)
        TEST_ERROR;
    if ((did = H5Dcreate2(fid, "contig", H5T_STD_I32BE, sid, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dwrite(did, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if (H5Lcreate_hard(fid, "contig", gid, "hard", H5P_DEFAULT, H5P_DEFAULT) < 0)
        TEST_ERROR;

    /* Dataset stored in external files */
    if ((dcpl = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_external(dcpl, ext_filename, (off_t)0, (hsize_t)48) < 0)
        TEST_ERROR;
    if (H5Pset_external(dcpl, "ohdr_trunc_missing.data", (off_t)16, (hsize_t)48) < 0)
        TEST_ERROR;
    if ((did = H5Dcreate2(fid, "external", H5T_STD_I32LE, sid, H5P_DEFAULT, dcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl) < 0)
        TEST_ERROR;

    /* Virtual dataset, or a plain stand-in where the file format has none */
    if ((dcpl = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        TEST_ERROR;
    if (new_format) {
        if ((vsid = H5Screate_simple(2, dims, NULL)) < 0)
            TEST_ERROR;
        if (H5Sselect_hyperslab(vsid, H5S_SELECT_SET, start, NULL, count, NULL) < 0)
            TEST_ERROR;
        if (H5Sselect_hyperslab(sid, H5S_SELECT_SET, start, NULL, count, NULL) < 0)
            TEST_ERROR;
        if (H5Pset_virtual(dcpl, vsid, ".", "/contig", sid) < 0)
            TEST_ERROR;
        if (H5Sselect_all(sid) < 0)
            TEST_ERROR;
        if (H5Sclose(vsid) < 0)
            TEST_ERROR;
    } /* end if */
    if ((did = H5Dcreate2(gid, "virtual", H5T_STD_I32LE, sid, H5P_DEFAULT, dcpl, H5P_DEFAULT)) < 0)
        TEST_ERROR;
    if (H5Dclose(did) < 0)
        TEST_ERROR;
    if (H5Pclose(dcpl) < 0)
        TEST_ERROR;
    if (H5Sclose(sid) < 0)
        TEST_ERROR;

    if (H5Tclose(ctype) < 0)
        TEST_ERROR;
    if (H5Tclose(inner) < 0)
        TEST_ERROR;
    if (H5Pclose(gcpl) < 0)
        TEST_ERROR;
    if (H5Gclose(gid2) < 0)
        TEST_ERROR;
    if (H5Gclose(gid) < 0)
        TEST_ERROR;
    if (H5Fclose(fid) < 0)
        TEST_ERROR;

    return SUCCEED;

error:
    H5E_BEGIN_TRY
    {
        H5Aclose(aid);
        H5Dclose(did);
        H5Sclose(sid);
        H5Sclose(vsid);
        H5Pclose(dcpl);
        H5Pclose(gcpl);
        H5Tclose(tid);
        H5Tclose(ctype);
        H5Tclose(inner);
        H5Gclose(gid2);
        H5Gclose(gid);
        H5Fclose(fid);
    }
    H5E_END_TRY
    return FAIL;
} /* end build_file() */

/*-------------------------------------------------------------------------
 * Function:    find_messages
 *
 * Purpose:     Record where each message of an object's header is in the
 *              file. A NULL name stands for the superblock extension.
 *
 * Return:      SUCCEED/FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
find_messages(const char *filename, hid_t fapl, const char *name, msg_site_t *sites, unsigned *nsites)
{
    hid_t       fid = H5I_INVALID_HID;
    H5F_t      *f   = NULL;
    H5O_t      *oh  = NULL;
    H5O_loc_t   loc;
    H5O_info2_t oinfo;
    haddr_t     addr      = HADDR_UNDEF;
    H5AC_ring_t orig_ring = H5AC_RING_INV;
    unsigned    u;

    *nsites = 0;
    memset(&loc, 0, sizeof(loc));

    if ((fid = H5Fopen(filename, H5F_ACC_RDONLY, fapl)) < 0)
        TEST_ERROR;
    if (NULL == (f = (H5F_t *)H5VL_object(fid)))
        TEST_ERROR;
    if (H5AC_ignore_tags(f) < 0)
        TEST_ERROR;
    if (name) {
        if (H5Oget_info_by_name3(fid, name, &oinfo, H5O_INFO_BASIC, H5P_DEFAULT) < 0)
            TEST_ERROR;
        if (H5VLnative_token_to_addr(fid, oinfo.token, &addr) < 0)
            TEST_ERROR;
    } /* end if */
    else if (!H5_addr_defined(addr = f->shared->sblock->ext_addr))
        TEST_ERROR;

    /* The superblock extension is in a metadata cache ring of its own */
    if (!name)
        H5AC_set_ring(H5AC_RING_SBE, &orig_ring);

    loc.file = f;
    loc.addr = addr;
    if (NULL == (oh = H5O_protect(&loc, H5AC__READ_ONLY_FLAG, false)))
        FAIL_STACK_ERROR;

    for (u = 0; u < oh->nmesgs && *nsites < MAX_SITES; u++) {
        const H5O_mesg_t  *mesg  = &oh->mesg[u];
        const H5O_chunk_t *chunk = &oh->chunk[mesg->chunkno];
        msg_site_t        *site  = &sites[*nsites];

        /* Null messages have nothing to decode */
        if (mesg->type->id == H5O_NULL_ID)
            continue;

        site->hdr_size   = H5O_SIZEOF_MSGHDR_OH(oh);
        site->type_id    = mesg->type->id;
        site->oh_addr    = addr;
        site->chunk_addr = chunk->addr;
        site->chunk_size = chunk->size;
        site->hdr_off    = (size_t)(mesg->raw - chunk->image) - site->hdr_size;
        site->raw_size   = mesg->raw_size;
        site->checksum   = (oh->version > H5O_VERSION_1);
        site->aligned    = (oh->version == H5O_VERSION_1);
        (*nsites)++;
    } /* end for */

    if (H5O_unprotect(&loc, oh, H5AC__NO_FLAGS_SET) < 0)
        TEST_ERROR;
    oh = NULL;
    if (orig_ring != H5AC_RING_INV)
        H5AC_set_ring(orig_ring, NULL);
    orig_ring = H5AC_RING_INV;
    if (H5Fclose(fid) < 0)
        TEST_ERROR;

    return SUCCEED;

error:
    H5E_BEGIN_TRY
    {
        if (oh)
            H5O_unprotect(&loc, oh, H5AC__NO_FLAGS_SET);
        if (orig_ring != H5AC_RING_INV)
            H5AC_set_ring(orig_ring, NULL);
        H5Fclose(fid);
    }
    H5E_END_TRY
    return FAIL;
} /* end find_messages() */

/*-------------------------------------------------------------------------
 * Function:    write_chunk
 *
 * Purpose:     Overwrite an object header chunk in the file.
 *
 * Return:      SUCCEED/FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
write_chunk(const char *filename, const msg_site_t *site, const uint8_t *image)
{
    int fd = -1;

    if ((fd = HDopen(filename, O_RDWR, H5_POSIX_CREATE_MODE_RW)) < 0)
        TEST_ERROR;
    if (HDlseek(fd, (HDoff_t)site->chunk_addr, SEEK_SET) < 0)
        TEST_ERROR;
    if (HDwrite(fd, image, (h5_posix_io_t)site->chunk_size) != (ssize_t)site->chunk_size)
        TEST_ERROR;
    if (HDclose(fd) < 0)
        TEST_ERROR;

    return SUCCEED;

error:
    if (fd >= 0)
        HDclose(fd);
    return FAIL;
} /* end write_chunk() */

/*-------------------------------------------------------------------------
 * Function:    read_chunk
 *
 * Purpose:     Read an object header chunk from the file.
 *
 * Return:      SUCCEED/FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
read_chunk(const char *filename, const msg_site_t *site, uint8_t *image)
{
    int fd = -1;

    if ((fd = HDopen(filename, O_RDONLY)) < 0)
        TEST_ERROR;
    if (HDlseek(fd, (HDoff_t)site->chunk_addr, SEEK_SET) < 0)
        TEST_ERROR;
    if (HDread(fd, image, (h5_posix_io_t)site->chunk_size) != (ssize_t)site->chunk_size)
        TEST_ERROR;
    if (HDclose(fd) < 0)
        TEST_ERROR;

    return SUCCEED;

error:
    if (fd >= 0)
        HDclose(fd);
    return FAIL;
} /* end read_chunk() */

/*-------------------------------------------------------------------------
 * Function:    adjust_nmesgs
 *
 * Purpose:     Add `delta` to the number of messages stored in the prefix
 *              of a version 1 object header, which has to account for the
 *              null message that truncating a message adds.
 *
 * Return:      SUCCEED/FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
adjust_nmesgs(const char *filename, const msg_site_t *site, int delta)
{
    uint8_t        buf[2];
    uint8_t       *p;
    const uint8_t *q;
    uint16_t       nmesgs;
    int            fd = -1;

    /* The count follows the version and a reserved byte */
    if ((fd = HDopen(filename, O_RDWR, H5_POSIX_CREATE_MODE_RW)) < 0)
        TEST_ERROR;
    if (HDlseek(fd, (HDoff_t)(site->oh_addr + 2), SEEK_SET) < 0)
        TEST_ERROR;
    if (HDread(fd, buf, (h5_posix_io_t)sizeof(buf)) != (ssize_t)sizeof(buf))
        TEST_ERROR;
    q = buf;
    UINT16DECODE(q, nmesgs);
    nmesgs = (uint16_t)(nmesgs + delta);
    p      = buf;
    UINT16ENCODE(p, nmesgs);
    if (HDlseek(fd, (HDoff_t)(site->oh_addr + 2), SEEK_SET) < 0)
        TEST_ERROR;
    if (HDwrite(fd, buf, (h5_posix_io_t)sizeof(buf)) != (ssize_t)sizeof(buf))
        TEST_ERROR;
    if (HDclose(fd) < 0)
        TEST_ERROR;

    return SUCCEED;

error:
    if (fd >= 0)
        HDclose(fd);
    return FAIL;
} /* end adjust_nmesgs() */

/*-------------------------------------------------------------------------
 * Function:    truncate_message
 *
 * Purpose:     Shorten the message at `site` to `new_size` bytes in a copy
 *              of its chunk, and turn the rest into a null message.
 *-------------------------------------------------------------------------
 */
static void
truncate_message(const msg_site_t *site, const uint8_t *orig, uint8_t *image, size_t new_size)
{
    uint8_t *hdr       = image + site->hdr_off;
    uint8_t *null_hdr  = hdr + site->hdr_size + new_size;
    size_t   null_size = site->raw_size - new_size - site->hdr_size;
    uint8_t *p;

    memcpy(image, orig, site->chunk_size);

    /* The message's size follows its type, which takes 2 bytes or 1 */
    p = hdr + (site->aligned ? 2 : 1);
    UINT16ENCODE(p, new_size);

    /* Null message header: type 0, size, no flags */
    memset(null_hdr, 0, site->hdr_size);
    p = null_hdr + (site->aligned ? 2 : 1);
    UINT16ENCODE(p, null_size);

    if (site->checksum) {
        uint32_t chksum = H5_checksum_metadata(image, site->chunk_size - H5O_SIZEOF_CHKSUM, 0);

        p = image + site->chunk_size - H5O_SIZEOF_CHKSUM;
        UINT32ENCODE(p, chksum);
    } /* end if */
} /* end truncate_message() */

/*-------------------------------------------------------------------------
 * Function:    test_truncated_messages
 *
 * Purpose:     Truncate every message of every object header to every
 *              shorter length and check that the object can still be
 *              inspected without crashing.
 *
 * Return:      SUCCEED/FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
test_truncated_messages(hid_t fapl, bool new_format)
{
    hid_t      my_fapl = H5I_INVALID_HID;
    char       filename[1024];
    char       ext_filename[1024];
    msg_site_t sites[MAX_SITES];
    unsigned   nsites;
    uint8_t   *orig  = NULL;
    uint8_t   *image = NULL;
    unsigned   u, v;

    if (new_format)
        TESTING("truncated object header messages (w/new file format)");
    else
        TESTING("truncated object header messages");

    if ((my_fapl = H5Pcopy(fapl)) < 0)
        TEST_ERROR;
    if (new_format)
        if (H5Pset_libver_bounds(my_fapl, H5F_LIBVER_LATEST, H5F_LIBVER_LATEST) < 0)
            TEST_ERROR;

    h5_fixname(FILENAME[0], my_fapl, filename, sizeof(filename));
    h5_fixname_no_suffix(FILENAME[1], my_fapl, ext_filename, sizeof(ext_filename));

    if (build_file(filename, ext_filename, my_fapl, new_format) < 0)
        TEST_ERROR;

    for (u = 0; OBJ_NAMES[u]; u++) {
        /* The undamaged object must be readable */
        if (!exercise_object(filename, my_fapl, OBJ_NAMES[u]))
            FAIL_PUTS_ERROR("couldn't read undamaged object");

        if (find_messages(filename, my_fapl, OBJ_NAMES[u], sites, &nsites) < 0)
            TEST_ERROR;
        if (0 == nsites)
            TEST_ERROR;

        for (v = 0; v < nsites; v++) {
            const msg_site_t *site = &sites[v];
            size_t            step = site->aligned ? 8 : 1;
            size_t            new_size;

            /* There must be room for the null message's header */
            if (site->raw_size < site->hdr_size)
                continue;

            if (NULL == (orig = (uint8_t *)malloc(site->chunk_size)))
                TEST_ERROR;
            if (NULL == (image = (uint8_t *)malloc(site->chunk_size)))
                TEST_ERROR;
            if (read_chunk(filename, site, orig) < 0)
                TEST_ERROR;
            if (site->aligned && adjust_nmesgs(filename, site, 1) < 0)
                TEST_ERROR;

            for (new_size = 0; new_size + site->hdr_size <= site->raw_size; new_size += step) {
                truncate_message(site, orig, image, new_size);
                if (write_chunk(filename, site, image) < 0)
                    TEST_ERROR;

                if (exercise_object(filename, my_fapl, OBJ_NAMES[u]))
                    n_accepted_g++;
                else
                    n_rejected_g++;
            } /* end for */

            /* Put the chunk back as it was */
            if (write_chunk(filename, site, orig) < 0)
                TEST_ERROR;
            if (site->aligned && adjust_nmesgs(filename, site, -1) < 0)
                TEST_ERROR;
            free(orig);
            free(image);
            orig = image = NULL;
        } /* end for */

        /* The restored object must be readable again */
        if (!exercise_object(filename, my_fapl, OBJ_NAMES[u]))
            FAIL_PUTS_ERROR("couldn't read restored object");
    } /* end for */

    /* Truncating a message must be noticed at least some of the time */
    if (0 == n_rejected_g)
        FAIL_PUTS_ERROR("no truncated message was rejected");

    if (H5Pclose(my_fapl) < 0)
        TEST_ERROR;

    PASSED();
    return SUCCEED;

error:
    free(orig);
    free(image);
    H5E_BEGIN_TRY
    {
        H5Pclose(my_fapl);
    }
    H5E_END_TRY
    return FAIL;
} /* end test_truncated_messages() */

/*-------------------------------------------------------------------------
 * Function:    test_fsinfo_version
 *
 * Purpose:     Check that a file space info message with a version the
 *              library doesn't know is rejected when the file is opened.
 *
 * Return:      SUCCEED/FAIL
 *-------------------------------------------------------------------------
 */
static herr_t
test_fsinfo_version(hid_t fapl)
{
    hid_t             fid  = H5I_INVALID_HID;
    hid_t             fcpl = H5I_INVALID_HID;
    char              filename[1024];
    msg_site_t        sites[MAX_SITES];
    const msg_site_t *site = NULL;
    unsigned          nsites;
    uint8_t          *orig  = NULL;
    uint8_t          *image = NULL;
    uint8_t          *p;
    unsigned          u;

    TESTING("file space info message with an unknown version");

    h5_fixname(FILENAME[2], fapl, filename, sizeof(filename));

    /* A file space strategy that isn't the default is stored in a file
     * space info message, in the superblock extension.
     */
    if ((fcpl = H5Pcreate(H5P_FILE_CREATE)) < 0)
        TEST_ERROR;
    if (H5Pset_file_space_strategy(fcpl, H5F_FSPACE_STRATEGY_PAGE, false, (hsize_t)1) < 0)
        TEST_ERROR;
    if ((fid = H5Fcreate(filename, H5F_ACC_TRUNC, fcpl, fapl)) < 0)
        TEST_ERROR;
    if (H5Pclose(fcpl) < 0)
        TEST_ERROR;
    if (H5Fclose(fid) < 0)
        TEST_ERROR;

    if (find_messages(filename, fapl, NULL, sites, &nsites) < 0)
        TEST_ERROR;
    for (u = 0; u < nsites; u++)
        if (sites[u].type_id == H5O_FSINFO_ID)
            site = &sites[u];
    if (NULL == site || 0 == site->raw_size)
        FAIL_PUTS_ERROR("no file space info message in the superblock extension");

    if (NULL == (orig = (uint8_t *)malloc(site->chunk_size)))
        TEST_ERROR;
    if (NULL == (image = (uint8_t *)malloc(site->chunk_size)))
        TEST_ERROR;
    if (read_chunk(filename, site, orig) < 0)
        TEST_ERROR;

    /* The version is the message's first byte */
    memcpy(image, orig, site->chunk_size);
    p = image + site->hdr_off + site->hdr_size;
    if (*p != H5O_FSINFO_VERSION_LATEST)
        FAIL_PUTS_ERROR("unexpected file space info message version");
    *p = H5O_FSINFO_VERSION_LATEST + 1;
    if (site->checksum) {
        uint32_t chksum = H5_checksum_metadata(image, site->chunk_size - H5O_SIZEOF_CHKSUM, 0);

        p = image + site->chunk_size - H5O_SIZEOF_CHKSUM;
        UINT32ENCODE(p, chksum);
    } /* end if */
    if (write_chunk(filename, site, image) < 0)
        TEST_ERROR;

    H5E_BEGIN_TRY
    {
        fid = H5Fopen(filename, H5F_ACC_RDONLY, fapl);
    }
    H5E_END_TRY
    if (fid >= 0)
        FAIL_PUTS_ERROR("opened a file with an unknown file space info message version");

    /* The restored file must open again */
    if (write_chunk(filename, site, orig) < 0)
        TEST_ERROR;
    if ((fid = H5Fopen(filename, H5F_ACC_RDONLY, fapl)) < 0)
        TEST_ERROR;
    if (H5Fclose(fid) < 0)
        TEST_ERROR;

    free(orig);
    free(image);

    PASSED();
    return SUCCEED;

error:
    free(orig);
    free(image);
    H5E_BEGIN_TRY
    {
        H5Pclose(fcpl);
        H5Fclose(fid);
    }
    H5E_END_TRY
    return FAIL;
} /* end test_fsinfo_version() */

/*-------------------------------------------------------------------------
 * Function:    main
 *
 * Return:      EXIT_SUCCESS/EXIT_FAILURE
 *-------------------------------------------------------------------------
 */
int
main(void)
{
    hid_t       fapl           = H5I_INVALID_HID;
    H5CX_node_t api_ctx        = {{0}, NULL}; /* API context node to push */
    bool        api_ctx_pushed = false;       /* Whether API context pushed */
    int         nerrors        = 0;

    h5_test_init();
    fapl = h5_fileaccess();

    /* The test patches the file with POSIX I/O, which needs a plain file */
    if (!h5_using_default_driver(NULL)) {
        puts("Truncated object header message tests skipped: not supported with the current VFD.");
        h5_cleanup(FILENAME, fapl);
        return EXIT_SUCCESS;
    }

    /* Push API context */
    if (H5CX_push(&api_ctx) < 0)
        FAIL_STACK_ERROR;
    api_ctx_pushed = true;

    nerrors += test_truncated_messages(fapl, false) < 0 ? 1 : 0;
    nerrors += test_truncated_messages(fapl, true) < 0 ? 1 : 0;
    nerrors += test_fsinfo_version(fapl) < 0 ? 1 : 0;

    /* Pop API context */
    if (api_ctx_pushed && H5CX_pop(false) < 0)
        FAIL_STACK_ERROR;
    api_ctx_pushed = false;

    if (nerrors)
        goto error;

    printf("%lu damaged headers rejected, %lu accepted.\n", n_rejected_g, n_accepted_g);
    puts("All truncated object header message tests passed.");
    h5_cleanup(FILENAME, fapl);

    return EXIT_SUCCESS;

error:
    puts("*** TESTS FAILED ***");
    if (api_ctx_pushed)
        H5CX_pop(false);

    return EXIT_FAILURE;
} /* end main() */
