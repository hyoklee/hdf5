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
 * Purpose: Tests H5LTdtype_to_text() with datatypes of every class, and
 *          that H5LTtext_to_dtype() makes the same datatype from the text.
 *          Also tests the H5LT routines that get information about a
 *          dataset, and H5IMunlink_palette().
 */

#include "h5hltest.h"
#include "H5LTpublic.h"
#include "H5IMpublic.h"

#define FILE_NAME "test_lite_types.h5"

/*-------------------------------------------------------------------------
 * Function:    dtype_text
 *
 * Purpose:     Gets the text of a datatype in a buffer of the size that
 *              H5LTdtype_to_text() asks for.
 *
 * Return:      The text, to be freed by the caller, or NULL on failure
 *-------------------------------------------------------------------------
 */
static char *
dtype_text(hid_t type_id)
{
    char  *text = NULL;
    size_t len  = 0;

    if (H5LTdtype_to_text(type_id, NULL, H5LT_DDL, &len) < 0)
        return NULL;
    if (0 == len)
        return NULL;
    if (NULL == (text = (char *)calloc(1, len)))
        return NULL;
    if (H5LTdtype_to_text(type_id, text, H5LT_DDL, &len) < 0) {
        free(text);
        return NULL;
    }

    /* The length is that of the text and its terminator */
    if (strlen(text) + 1 != len) {
        printf("    the length of \"%s\" was returned as %zu\n", text, len);
        free(text);
        return NULL;
    }

    return text;
}

/*-------------------------------------------------------------------------
 * Function:    check_text
 *
 * Purpose:     Checks the text of a datatype: it is the expected text if
 *              there is one, it has each of the given parts, and
 *              H5LTtext_to_dtype() makes an equal datatype from it if
 *              round_trip is set.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
check_text(hid_t type_id, const char *expected, const char *const *parts, size_t nparts, bool round_trip)
{
    char  *text     = NULL;
    hid_t  type2_id = H5I_INVALID_HID;
    htri_t equal;
    size_t u;

    if (NULL == (text = dtype_text(type_id))) {
        printf("    cannot get the text of the datatype (expected \"%s\")\n", expected ? expected : "");
        goto error;
    }
    if (expected && strcmp(text, expected) != 0) {
        printf("    the text is \"%s\", expected \"%s\"\n", text, expected);
        goto error;
    }
    for (u = 0; u < nparts; u++)
        if (NULL == strstr(text, parts[u])) {
            printf("    \"%s\" is not in the text:\n%s\n", parts[u], text);
            goto error;
        }

    if (round_trip) {
        if ((type2_id = H5LTtext_to_dtype(text, H5LT_DDL)) < 0) {
            printf("    cannot make a datatype from the text:\n%s\n", text);
            goto error;
        }
        if ((equal = H5Tequal(type_id, type2_id)) < 0)
            goto error;
        if (!equal) {
            printf("    the datatype made from the text is not the same:\n%s\n", text);
            goto error;
        }
        if (H5Tclose(type2_id) < 0)
            goto error;
    }

    free(text);
    return 0;

error:
    free(text);
    H5E_BEGIN_TRY
    {
        H5Tclose(type2_id);
    }
    H5E_END_TRY
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_atomic_types
 *
 * Purpose:     Tests the text of the integer and floating-point types.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_atomic_types(void)
{
    hid_t  type_id = H5I_INVALID_HID;
    size_t u;

    /* The types are not constants, so the table is filled at run time */
    struct {
        hid_t       type_id;
        const char *name;
    } types[32];
    size_t ntypes = 0;

#define ADD_TYPE(T)                                                                                          \
    do {                                                                                                     \
        types[ntypes].type_id = T;                                                                           \
        types[ntypes].name    = #T;                                                                          \
        ntypes++;                                                                                            \
    } while (0)

    HL_TESTING2("text of integer and floating-point datatypes");

    ADD_TYPE(H5T_STD_I8BE);
    ADD_TYPE(H5T_STD_I8LE);
    ADD_TYPE(H5T_STD_I16BE);
    ADD_TYPE(H5T_STD_I16LE);
    ADD_TYPE(H5T_STD_I32BE);
    ADD_TYPE(H5T_STD_I32LE);
    ADD_TYPE(H5T_STD_I64BE);
    ADD_TYPE(H5T_STD_I64LE);
    ADD_TYPE(H5T_STD_U8BE);
    ADD_TYPE(H5T_STD_U8LE);
    ADD_TYPE(H5T_STD_U16BE);
    ADD_TYPE(H5T_STD_U16LE);
    ADD_TYPE(H5T_STD_U32BE);
    ADD_TYPE(H5T_STD_U32LE);
    ADD_TYPE(H5T_STD_U64BE);
    ADD_TYPE(H5T_STD_U64LE);
    ADD_TYPE(H5T_IEEE_F16BE);
    ADD_TYPE(H5T_IEEE_F16LE);
    ADD_TYPE(H5T_IEEE_F32BE);
    ADD_TYPE(H5T_IEEE_F32LE);
    ADD_TYPE(H5T_IEEE_F64BE);
    ADD_TYPE(H5T_IEEE_F64LE);
    ADD_TYPE(H5T_FLOAT_BFLOAT16BE);
    ADD_TYPE(H5T_FLOAT_BFLOAT16LE);
    ADD_TYPE(H5T_FLOAT_F8E4M3);
    ADD_TYPE(H5T_FLOAT_F8E5M2);
    ADD_TYPE(H5T_FLOAT_F6E2M3);
    ADD_TYPE(H5T_FLOAT_F6E3M2);
    ADD_TYPE(H5T_FLOAT_F4E2M1);

    for (u = 0; u < ntypes; u++)
        if (check_text(types[u].type_id, types[u].name, NULL, 0, true))
            goto error;

    /* A native type has the name of the standard type that it is equal to,
     * if there is one. A long double is equal to none on some platforms. */
    if (check_text(H5T_NATIVE_INT, NULL, NULL, 0, true))
        goto error;
    if (check_text(H5T_NATIVE_ULLONG, NULL, NULL, 0, true))
        goto error;
    if (check_text(H5T_NATIVE_DOUBLE, NULL, NULL, 0, true))
        goto error;
    if (!H5Tequal(H5T_NATIVE_LDOUBLE, H5T_IEEE_F64BE) && !H5Tequal(H5T_NATIVE_LDOUBLE, H5T_IEEE_F64LE))
        if (check_text(H5T_NATIVE_LDOUBLE, "H5T_NATIVE_LDOUBLE", NULL, 0, true))
            goto error;

    /* Types that are equal to no type with a name */
    if ((type_id = H5Tcopy(H5T_STD_I32LE)) < 0)
        goto error;
    if (H5Tset_precision(type_id, 24) < 0)
        goto error;
    if (check_text(type_id, "undefined integer", NULL, 0, false))
        goto error;
    if (H5Tclose(type_id) < 0)
        goto error;
    type_id = H5I_INVALID_HID;

    if (check_text(H5T_VAX_F32, "undefined float", NULL, 0, false))
        goto error;

    /* Classes whose text is not a datatype description */
    if (check_text(H5T_UNIX_D32LE, "H5T_TIME: not yet implemented", NULL, 0, false))
        goto error;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Tclose(type_id);
    }
    H5E_END_TRY
    H5_FAILED();
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_string_types
 *
 * Purpose:     Tests the text of string types with each kind of padding
 *              and each character set, of fixed and of variable length.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_string_types(void)
{
    hid_t  type_id = H5I_INVALID_HID;
    size_t u, v, w;

    static const struct {
        H5T_str_t   pad;
        const char *text;
    } pads[] = {{H5T_STR_NULLTERM, "STRPAD H5T_STR_NULLTERM;"},
                {H5T_STR_NULLPAD, "STRPAD H5T_STR_NULLPAD;"},
                {H5T_STR_SPACEPAD, "STRPAD H5T_STR_SPACEPAD;"}};
    static const struct {
        H5T_cset_t  cset;
        const char *text;
    } csets[] = {{H5T_CSET_ASCII, "CSET H5T_CSET_ASCII;"}, {H5T_CSET_UTF8, "CSET H5T_CSET_UTF8;"}};

    HL_TESTING2("text of string datatypes");

    for (u = 0; u < NELMTS(pads); u++)
        for (v = 0; v < NELMTS(csets); v++)
            for (w = 0; w < 2; w++) {
                const char *parts[4];

                if ((type_id = H5Tcopy(H5T_C_S1)) < 0)
                    goto error;
                if (H5Tset_size(type_id, 0 == w ? (size_t)12 : H5T_VARIABLE) < 0)
                    goto error;
                if (H5Tset_strpad(type_id, pads[u].pad) < 0)
                    goto error;
                if (H5Tset_cset(type_id, csets[v].cset) < 0)
                    goto error;

                parts[0] = "H5T_STRING {";
                parts[1] = 0 == w ? "STRSIZE 12;" : "STRSIZE H5T_VARIABLE;";
                parts[2] = pads[u].text;
                parts[3] = csets[v].text;
                if (check_text(type_id, NULL, parts, 4, true))
                    goto error;

                if (H5Tclose(type_id) < 0)
                    goto error;
                type_id = H5I_INVALID_HID;
            }

    /* The C and the Fortran string types */
    {
        const char *c_parts[] = {"STRSIZE 1;", "CTYPE H5T_C_S1;"};
        /* The text of the Fortran type has the C type, since the library
         * cannot tell a C string type with the padding of Fortran from it */
        const char *fortran_parts[] = {"STRSIZE 1;", "STRPAD H5T_STR_SPACEPAD;"};

        if (check_text(H5T_C_S1, NULL, c_parts, NELMTS(c_parts), true))
            goto error;
        if (check_text(H5T_FORTRAN_S1, NULL, fortran_parts, NELMTS(fortran_parts), true))
            goto error;
    }

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Tclose(type_id);
    }
    H5E_END_TRY
    H5_FAILED();
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_composite_types
 *
 * Purpose:     Tests the text of opaque, enumeration, variable-length,
 *              array, compound and complex number types, by themselves
 *              and inside each other.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_composite_types(void)
{
    hid_t   opaque_id   = H5I_INVALID_HID;
    hid_t   enum_id     = H5I_INVALID_HID;
    hid_t   vlen_id     = H5I_INVALID_HID;
    hid_t   array_id    = H5I_INVALID_HID;
    hid_t   inner_id    = H5I_INVALID_HID;
    hid_t   compound_id = H5I_INVALID_HID;
    hid_t   str_id      = H5I_INVALID_HID;
    hsize_t dims[2]     = {3, 4};
    size_t  offset;

    HL_TESTING2("text of composite datatypes");

    /* Opaque, with a tag and without */
    {
        const char *tag_parts[]    = {"H5T_OPAQUE {", "OPQ_SIZE 7;", "OPQ_TAG \"a tag\";"};
        const char *no_tag_parts[] = {"H5T_OPAQUE {", "OPQ_SIZE 7;", "OPQ_TAG \"\";"};

        if ((opaque_id = H5Tcreate(H5T_OPAQUE, 7)) < 0)
            goto error;
        if (check_text(opaque_id, NULL, no_tag_parts, NELMTS(no_tag_parts), false))
            goto error;
        if (H5Tset_tag(opaque_id, "a tag") < 0)
            goto error;
        if (check_text(opaque_id, NULL, tag_parts, NELMTS(tag_parts), true))
            goto error;
    }

    /* Enumerations with base types of several sizes. The values fit in an
     * int, which is what the text routines are made for. H5LTtext_to_dtype()
     * does not read negative values, so the text of a type with one is
     * checked, and the type made from the text is not. */
    {
        const char   *parts[]       = {"H5T_ENUM {", "\"low\"", "\"high\"", "-5;", "100;"};
        const char   *short_parts[] = {"H5T_ENUM {", "H5T_STD_U16BE;", "\"one\"", "1;"};
        const char   *uchar_parts[] = {"H5T_ENUM {", "\"seven\"", "7;", "\"two hundred\"", "200;"};
        const char   *small_parts[] = {"H5T_ENUM {", "\"small\"", "12345;"};
        signed char   schar_value;
        unsigned char uchar_value;
        uint16_t      u16_value;
        long long     llong_value;

        if ((enum_id = H5Tenum_create(H5T_NATIVE_SCHAR)) < 0)
            goto error;
        schar_value = -5;
        if (H5Tenum_insert(enum_id, "low", &schar_value) < 0)
            goto error;
        schar_value = 100;
        if (H5Tenum_insert(enum_id, "high", &schar_value) < 0)
            goto error;
        if (check_text(enum_id, NULL, parts, NELMTS(parts), false))
            goto error;
        if (H5Tclose(enum_id) < 0)
            goto error;

        if ((enum_id = H5Tenum_create(H5T_NATIVE_UCHAR)) < 0)
            goto error;
        uchar_value = 7;
        if (H5Tenum_insert(enum_id, "seven", &uchar_value) < 0)
            goto error;
        uchar_value = 200;
        if (H5Tenum_insert(enum_id, "two hundred", &uchar_value) < 0)
            goto error;
        if (check_text(enum_id, NULL, uchar_parts, NELMTS(uchar_parts), true))
            goto error;
        if (H5Tclose(enum_id) < 0)
            goto error;

        /* A base type that is not in the native byte order on any platform:
         * the value is given in the byte order of the type */
        if ((enum_id = H5Tenum_create(H5T_STD_U16BE)) < 0)
            goto error;
        ((unsigned char *)&u16_value)[0] = 0;
        ((unsigned char *)&u16_value)[1] = 1;
        if (H5Tenum_insert(enum_id, "one", &u16_value) < 0)
            goto error;
        if (check_text(enum_id, NULL, short_parts, NELMTS(short_parts), true))
            goto error;
        if (H5Tclose(enum_id) < 0)
            goto error;

        /* This one stays open, as a member of the compound type below */
        if ((enum_id = H5Tenum_create(H5T_NATIVE_LLONG)) < 0)
            goto error;
        llong_value = 12345;
        if (H5Tenum_insert(enum_id, "small", &llong_value) < 0)
            goto error;
        if (check_text(enum_id, NULL, small_parts, NELMTS(small_parts), true))
            goto error;
    }

    /* Variable-length sequence of an opaque type */
    {
        const char *parts[] = {"H5T_VLEN {", "H5T_OPAQUE {", "OPQ_TAG \"a tag\";"};

        if ((vlen_id = H5Tvlen_create(opaque_id)) < 0)
            goto error;
        if (check_text(vlen_id, NULL, parts, NELMTS(parts), true))
            goto error;
    }

    /* Array of variable-length sequences */
    {
        const char *parts[] = {"H5T_ARRAY {", "[3][4]", "H5T_VLEN {", "H5T_OPAQUE {"};

        if ((array_id = H5Tarray_create2(vlen_id, 2, dims)) < 0)
            goto error;
        if (check_text(array_id, NULL, parts, NELMTS(parts), true))
            goto error;
    }

    /* Compound with a member of each class, one of which is a compound */
    {
        const char *parts[] = {"H5T_COMPOUND {", "H5T_STD_I16BE \"short\" : 0;",
                               "\"enum\" : ",    "\"array\" : ",
                               "\"inner\" : ",   "H5T_IEEE_F64LE \"x\" : 0;",
                               "\"string\" : ",  "STRSIZE H5T_VARIABLE;",
                               "H5T_ENUM {",     "H5T_ARRAY {",
                               "H5T_VLEN {",     "H5T_OPAQUE {"};

        if ((str_id = H5Tcopy(H5T_C_S1)) < 0)
            goto error;
        if (H5Tset_size(str_id, H5T_VARIABLE) < 0)
            goto error;

        if ((inner_id = H5Tcreate(H5T_COMPOUND, 16)) < 0)
            goto error;
        if (H5Tinsert(inner_id, "x", 0, H5T_IEEE_F64LE) < 0)
            goto error;
        if (H5Tinsert(inner_id, "y", 8, H5T_STD_U64BE) < 0)
            goto error;

        if ((compound_id = H5Tcreate(H5T_COMPOUND, 2 + H5Tget_size(enum_id) + H5Tget_size(array_id) + 16 +
                                                       H5Tget_size(str_id))) < 0)
            goto error;
        offset = 0;
        if (H5Tinsert(compound_id, "short", offset, H5T_STD_I16BE) < 0)
            goto error;
        offset += 2;
        if (H5Tinsert(compound_id, "enum", offset, enum_id) < 0)
            goto error;
        offset += H5Tget_size(enum_id);
        if (H5Tinsert(compound_id, "array", offset, array_id) < 0)
            goto error;
        offset += H5Tget_size(array_id);
        if (H5Tinsert(compound_id, "inner", offset, inner_id) < 0)
            goto error;
        offset += 16;
        if (H5Tinsert(compound_id, "string", offset, str_id) < 0)
            goto error;

        if (check_text(compound_id, NULL, parts, NELMTS(parts), true))
            goto error;
    }

    /* Complex numbers */
    {
        const char *parts[] = {"H5T_COMPLEX {", "H5T_IEEE_F32BE"};

        if (check_text(H5T_COMPLEX_IEEE_F32BE, NULL, parts, NELMTS(parts), true))
            goto error;
    }

    if (H5Tclose(opaque_id) < 0)
        goto error;
    if (H5Tclose(enum_id) < 0)
        goto error;
    if (H5Tclose(vlen_id) < 0)
        goto error;
    if (H5Tclose(array_id) < 0)
        goto error;
    if (H5Tclose(inner_id) < 0)
        goto error;
    if (H5Tclose(compound_id) < 0)
        goto error;
    if (H5Tclose(str_id) < 0)
        goto error;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Tclose(opaque_id);
        H5Tclose(enum_id);
        H5Tclose(vlen_id);
        H5Tclose(array_id);
        H5Tclose(inner_id);
        H5Tclose(compound_id);
        H5Tclose(str_id);
    }
    H5E_END_TRY
    H5_FAILED();
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_text_errors
 *
 * Purpose:     Tests the failures of H5LTdtype_to_text().
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_text_errors(void)
{
    char   text[64];
    size_t len;
    herr_t ret;

    HL_TESTING2("failures of H5LTdtype_to_text");

    /* Only the HDF5 data description language is there */
    len = sizeof(text);
    H5E_BEGIN_TRY
    {
        ret = H5LTdtype_to_text(H5T_STD_I32LE, text, H5LT_C, &len);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;
    H5E_BEGIN_TRY
    {
        ret = H5LTdtype_to_text(H5T_STD_I32LE, text, H5LT_LANG_ERR, &len);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;

    /* Not a datatype */
    H5E_BEGIN_TRY
    {
        ret = H5LTdtype_to_text(H5I_INVALID_HID, text, H5LT_DDL, &len);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;

    /* A buffer that is too small gets the start of the text */
    memset(text, 'x', sizeof(text));
    len = 8;
    if (H5LTdtype_to_text(H5T_STD_I32LE, text, H5LT_DDL, &len) < 0)
        goto error;
    if (strcmp(text, "H5T_STD") != 0)
        goto error;

    PASSED();
    return 0;

error:
    H5_FAILED();
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_text_sequences
 *
 * Purpose:     Tests that H5LTtext_to_dtype() makes a datatype from the
 *              text that it is given and nothing else: after a text that
 *              ends in a name that is the start of a longer name, after
 *              a text that is not valid, and for a text that is longer
 *              than what the scanner reads at one time.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_text_sequences(void)
{
    hid_t  type_id     = H5I_INVALID_HID;
    hid_t  compound_id = H5I_INVALID_HID;
    htri_t equal;
    size_t u;

    /* H5T_NATIVE_FLOAT is the start of H5T_NATIVE_FLOAT16 and of
     * H5T_NATIVE_FLOAT_COMPLEX, and so on for the others */
    static const char *const names[] = {"H5T_NATIVE_FLOAT", "H5T_NATIVE_DOUBLE", "H5T_NATIVE_LDOUBLE"};

    /* The number of members of a compound type whose text is long */
#define NMEMBERS 1000

    HL_TESTING2("datatypes from one text after another");

    for (u = 0; u < NELMTS(names); u++) {
        if ((type_id = H5LTtext_to_dtype(names[u], H5LT_DDL)) < 0)
            goto error;
        if (H5Tget_class(type_id) != H5T_FLOAT)
            goto error;
        if (H5Tclose(type_id) < 0)
            goto error;

        /* The next text makes its own type */
        if ((type_id = H5LTtext_to_dtype("H5T_STD_U16BE", H5LT_DDL)) < 0)
            goto error;
        if ((equal = H5Tequal(type_id, H5T_STD_U16BE)) < 0)
            goto error;
        if (!equal) {
            printf("    H5T_STD_U16BE after %s is a type of size %zu\n", names[u], H5Tget_size(type_id));
            goto error;
        }
        if (H5Tclose(type_id) < 0)
            goto error;
        type_id = H5I_INVALID_HID;
    }

    /* A text that is not valid fails, and the next text makes its own type */
    H5E_BEGIN_TRY
    {
        type_id = H5LTtext_to_dtype("H5T_STD_I32LE H5T_NO_SUCH_TYPE", H5LT_DDL);
    }
    H5E_END_TRY
    if (type_id >= 0 && H5Tclose(type_id) < 0)
        goto error;
    if ((type_id = H5LTtext_to_dtype("H5T_IEEE_F64BE", H5LT_DDL)) < 0)
        goto error;
    if ((equal = H5Tequal(type_id, H5T_IEEE_F64BE)) < 0)
        goto error;
    if (!equal)
        goto error;
    if (H5Tclose(type_id) < 0)
        goto error;
    type_id = H5I_INVALID_HID;

    /* A compound type with many members, whose text is tens of thousands of characters */
    if ((compound_id = H5Tcreate(H5T_COMPOUND, 4 * NMEMBERS)) < 0)
        goto error;
    for (u = 0; u < NMEMBERS; u++) {
        char name[32];

        snprintf(name, sizeof(name), "member %zu", u);
        if (H5Tinsert(compound_id, name, 4 * u, (u % 2) ? H5T_STD_I32BE : H5T_IEEE_F32LE) < 0)
            goto error;
    }
    if (check_text(compound_id, NULL, NULL, 0, true))
        goto error;
    if (H5Tclose(compound_id) < 0)
        goto error;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Tclose(type_id);
        H5Tclose(compound_id);
    }
    H5E_END_TRY
    H5_FAILED();
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_dataset_info
 *
 * Purpose:     Tests H5LTget_dataset_ndims(), H5LTget_dataset_info() and
 *              H5LTfind_dataset().
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_dataset_info(hid_t file_id)
{
    hid_t       group_id = H5I_INVALID_HID;
    hsize_t     dims[3]  = {2, 3, 4};
    hsize_t     dims_out[3];
    double      data[24];
    int         rank;
    H5T_class_t type_class;
    size_t      type_size;
    herr_t      ret;
    int         i;

    HL_TESTING2("dataset information");

    for (i = 0; i < 24; i++)
        data[i] = i;

    if ((group_id = H5Gcreate2(file_id, "group", H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto error;
    if (H5LTmake_dataset_double(group_id, "doubles", 3, dims, data) < 0)
        goto error;
    if (H5LTmake_dataset_string(group_id, "string", "some text") < 0)
        goto error;

    /* By a name in the group and by a path from the file */
    rank = -1;
    if (H5LTget_dataset_ndims(group_id, "doubles", &rank) < 0)
        goto error;
    if (rank != 3)
        goto error;
    rank = -1;
    if (H5LTget_dataset_ndims(file_id, "/group/doubles", &rank) < 0)
        goto error;
    if (rank != 3)
        goto error;

    memset(dims_out, 0, sizeof(dims_out));
    type_class = H5T_NO_CLASS;
    type_size  = 0;
    if (H5LTget_dataset_info(file_id, "group/doubles", dims_out, &type_class, &type_size) < 0)
        goto error;
    if (dims_out[0] != 2 || dims_out[1] != 3 || dims_out[2] != 4)
        goto error;
    if (type_class != H5T_FLOAT || type_size != sizeof(double))
        goto error;

    /* Each piece of information can be left out */
    if (H5LTget_dataset_info(group_id, "doubles", NULL, NULL, NULL) < 0)
        goto error;
    type_class = H5T_NO_CLASS;
    if (H5LTget_dataset_info(group_id, "doubles", NULL, &type_class, NULL) < 0)
        goto error;
    if (type_class != H5T_FLOAT)
        goto error;

    /* A scalar dataset has no dimensions */
    rank = -1;
    if (H5LTget_dataset_ndims(group_id, "string", &rank) < 0)
        goto error;
    if (rank != 0)
        goto error;
    type_class = H5T_NO_CLASS;
    type_size  = 0;
    if (H5LTget_dataset_info(group_id, "string", dims_out, &type_class, &type_size) < 0)
        goto error;
    if (type_class != H5T_STRING || type_size != strlen("some text") + 1)
        goto error;

    /* H5LTfind_dataset() looks at the names in one group */
    if (H5LTfind_dataset(group_id, "doubles") != 1)
        goto error;
    if (H5LTfind_dataset(group_id, "string") != 1)
        goto error;
    if (H5LTfind_dataset(group_id, "none") != 0)
        goto error;
    if (H5LTfind_dataset(file_id, "group") != 1)
        goto error;
    if (H5LTfind_dataset(file_id, "doubles") != 0)
        goto error;

    /* Failures */
    H5E_BEGIN_TRY
    {
        ret = H5LTget_dataset_ndims(group_id, "none", &rank);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;
    H5E_BEGIN_TRY
    {
        ret = H5LTget_dataset_ndims(group_id, NULL, &rank);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;
    H5E_BEGIN_TRY
    {
        ret = H5LTget_dataset_info(group_id, "none", dims_out, &type_class, &type_size);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;
    H5E_BEGIN_TRY
    {
        ret = H5LTget_dataset_info(group_id, NULL, dims_out, &type_class, &type_size);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;

    if (H5Gclose(group_id) < 0)
        goto error;

    PASSED();
    return 0;

error:
    H5E_BEGIN_TRY
    {
        H5Gclose(group_id);
    }
    H5E_END_TRY
    H5_FAILED();
    return 1;
}

/*-------------------------------------------------------------------------
 * Function:    test_unlink_palette
 *
 * Purpose:     Tests H5IMunlink_palette(): after it, the image has no
 *              palette, and the palette is still there.
 *
 * Return:      0 on success, 1 on failure
 *-------------------------------------------------------------------------
 */
static int
test_unlink_palette(hid_t file_id)
{
    unsigned char image[4 * 6];
    unsigned char palette[3 * 3] = {0, 0, 0, 128, 128, 128, 255, 255, 255};
    unsigned char palette_out[3 * 3];
    hsize_t       pal_dims[2] = {3, 3};
    hsize_t       pal_dims_out[2];
    hssize_t      npals;
    herr_t        ret;
    size_t        u;

    HL_TESTING2("unlinking a palette");

    for (u = 0; u < sizeof(image); u++)
        image[u] = (unsigned char)(u % 3);

    if (H5IMmake_image_8bit(file_id, "image", 6, 4, image) < 0)
        goto error;
    if (H5IMmake_image_8bit(file_id, "plain image", 6, 4, image) < 0)
        goto error;
    if (H5IMmake_palette(file_id, "palette", pal_dims, palette) < 0)
        goto error;
    if (H5IMlink_palette(file_id, "image", "palette") < 0)
        goto error;

    npals = -1;
    if (H5IMget_npalettes(file_id, "image", &npals) < 0)
        goto error;
    if (npals != 1)
        goto error;
    if (H5IMget_palette_info(file_id, "image", 0, pal_dims_out) < 0)
        goto error;
    if (pal_dims_out[0] != 3 || pal_dims_out[1] != 3)
        goto error;

    /* Failures: no names, a palette that is not there, an image that has no palette */
    H5E_BEGIN_TRY
    {
        ret = H5IMunlink_palette(file_id, NULL, "palette");
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;
    H5E_BEGIN_TRY
    {
        ret = H5IMunlink_palette(file_id, "image", NULL);
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;
    H5E_BEGIN_TRY
    {
        ret = H5IMunlink_palette(file_id, "image", "no palette");
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;
    H5E_BEGIN_TRY
    {
        ret = H5IMunlink_palette(file_id, "plain image", "palette");
    }
    H5E_END_TRY
    if (ret >= 0)
        goto error;

    if (H5IMunlink_palette(file_id, "image", "palette") < 0)
        goto error;

    /* The image has no palette now */
    npals = -1;
    if (H5IMget_npalettes(file_id, "image", &npals) < 0)
        goto error;
    if (npals != 0)
        goto error;

    /* The palette was not changed */
    if (H5IMis_palette(file_id, "palette") != 1)
        goto error;
    memset(palette_out, 0, sizeof(palette_out));
    if (H5LTread_dataset(file_id, "palette", H5T_NATIVE_UCHAR, palette_out) < 0)
        goto error;
    if (memcmp(palette, palette_out, sizeof(palette)) != 0)
        goto error;

    /* It can be linked again */
    if (H5IMlink_palette(file_id, "image", "palette") < 0)
        goto error;
    if (H5IMget_npalettes(file_id, "image", &npals) < 0)
        goto error;
    if (npals != 1)
        goto error;

    PASSED();
    return 0;

error:
    H5_FAILED();
    return 1;
}

int
main(void)
{
    hid_t file_id = H5I_INVALID_HID;
    int   nerrors = 0;

    nerrors += test_atomic_types();
    nerrors += test_string_types();
    nerrors += test_composite_types();
    nerrors += test_text_errors();
    nerrors += test_text_sequences();

    if ((file_id = H5Fcreate(FILE_NAME, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto error;
    nerrors += test_dataset_info(file_id);
    nerrors += test_unlink_palette(file_id);
    if (H5Fclose(file_id) < 0)
        goto error;

    if (nerrors)
        goto error;

    HDremove(FILE_NAME);

    puts("All datatype text and dataset information tests passed.");
    return EXIT_SUCCESS;

error:
    printf("***** %d FAILURE%s! *****\n", nerrors, 1 == nerrors ? "" : "S");
    return EXIT_FAILURE;
}
