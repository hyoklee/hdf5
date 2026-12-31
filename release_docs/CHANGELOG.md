v2.4.0 --- November X , 2026

# 🔺 HDF5 Changelog
All notable changes to this project will be documented in this file. This document describes the differences between this release and the previous
HDF5 release, platforms tested, and known problems in this release.

For releases prior to version 2.0.0, please see the release.txt file and for more details check the HISTORY*.txt files in the HDF5 source.

# 🔗 Quick Links
* [HDF5 documentation](https://support.hdfgroup.org/documentation/hdf5/latest/)
* [Official HDF5 releases](https://support.hdfgroup.org/downloads/index.html)
* [Changes from Release to Release and New Features in the HDF5-2.x.y](https://support.hdfgroup.org/releases/hdf5/documentation/release_specific_info.md)
* [Getting help, questions, or comments](https://github.com/HDFGroup/hdf5#help-and-support)

## 📖 Contents
* [Executive Summary](CHANGELOG.md#execsummary)
* [Breaking Changes](CHANGELOG.md#%EF%B8%8F-breaking-changes)
* [Deprecations](CHANGELOG.md#-deprecations)
* [New Features & Improvements](CHANGELOG.md#-new-features--improvements)
* [Bug Fixes](CHANGELOG.md#-bug-fixes)
* [Support for new platforms and languages](CHANGELOG.md#-support-for-new-platforms-and-languages)
* [Platforms Tested](CHANGELOG.md#%EF%B8%8F-platforms-tested)
* [Known Problems](CHANGELOG.md#-known-problems)

# 🔆 Executive Summary: HDF5 Version 2.4.0

## Performance Enhancements:

## Significant Advancements:

## Enhanced Features:

## Java Enhancements:

- Added platform-classified Maven artifacts that bundle the native libraries: `hdf5-native` (`libhdf5`, plus zlib and libaec when `libhdf5` links them as shared libraries) and `hdf5-jni-native` (the JNI bridge). `hdf5-java-jni` requires both; for `hdf5-java-ffm`, `hdf5-native` is optional. With these JARs on the classpath, `hdf5-java-jni` and `hdf5-java-ffm` load the bundled libraries, so no system HDF5 install or `java.library.path` setup is needed, and the built-in deflate/GZIP and SZIP filters work. Set `-Dhdf.hdf5lib.Hdf5NativeLoader.skip=true` to use a system install instead.

## Acknowledgements:

We would like to thank the many HDF5 community members who contributed to this release of HDF5.

# ⚠️ Breaking Changes

# 🪦 Deprecations

# 🚀 New Features & Improvements

### Added a Linux ARM64 binary that runs on glibc 2.28 and newer

   Releases now also carry `hdf5-<version>-linux-aarch64_gcc.tar.gz`, the ARM64 (aarch64)
   counterpart of `hdf5-<version>-linux-x86_64_gcc.tar.gz`. It is built the same way, in an
   AlmaLinux 8 container with gcc-toolset-14, natively on an ARM64 runner, and has the same
   **glibc 2.28** requirement, which CI checks just as it does for x86_64.

## Configuration

## Library

### Added a policy to restrict external raw data files opened from untrusted HDF5 files

   Added `H5Pset_efile_flags()` / `H5Pget_efile_flags()` on the dataset access property list to restrict which external raw data files a dataset is permitted to open. A dataset stored with the External File List (see `H5Pset_external()`) declares that its raw data lives at a local path; when reading an untrusted HDF5 file this lets a malicious file name an arbitrary path such as `/proc/self/environ` and have the library disclose its contents on read. Setting `H5D_EFILE_REJECT_ABSOLUTE` blocks absolute external paths and `H5D_EFILE_REJECT_TRAVERSAL` blocks names containing a `..` component; combined with `H5Pset_efile_prefix()` set to `${ORIGIN}`, external files are confined to the directory of the HDF5 file itself. The policy can also be enabled globally, without changing application code, via the `HDF5_EFILE_FLAGS` environment variable. The default (`H5D_EFILE_ALLOW_ALL`) preserves the historical behavior. C++ (`DSetAccPropList::setEfileFlags()` / `getEfileFlags()`), Fortran (`h5pset_efile_flags_f` / `h5pget_efile_flags_f`), and Java (`H5.H5Pset_efile_flags()` / `H5Pget_efile_flags()`) bindings are provided.

## Parallel Library

## Fortran Library

## C++ Library

## Java Library

## Tools

## High-Level APIs

## C Packet Table API

## Internal header file

## Documentation

### Added instructions for the HDF Group's Linux package repositories

   The HDF Group publishes HDF5 packages for openSUSE, Fedora, RHEL-compatible distributions
   (AlmaLinux, Rocky, RHEL), Debian and Ubuntu through the openSUSE Build Service. They
   replace the distribution's HDF5 with the current release and keep programs built against
   the distribution's HDF5 working. [INSTALL_Linux_Packages.md](https://github.com/HDFGroup/hdf5/blob/develop/docs/INSTALL_Linux_Packages.md)
   explains how to add the repositories, verify the signing key, and upgrade or install.

# 🪲 Bug Fixes

## Library

### Fixed `H5Tget_member_index()` for a null member name

   `H5Tget_member_index()` checked the name with an assertion only, so a null
   name crashed the application, also in a production build. The function now
   fails with an error.

### Fixed a crash in `H5Pset_fapl_splitter()` with a null configuration

   `H5Pset_fapl_splitter()` read the configuration that it was given without
   checking the pointer, so a null pointer crashed the application. The
   function now fails with an error.

### Fixed the check for duplicate addresses in sorted vector and selection I/O requests

   `H5FD_sort_vector_io_req()` and `H5FD_sort_selection_io_req()`, which the
   MPI-IO driver uses, are meant to fail for a request with two entries at
   one address. For a request that was not in order, the check compared the
   entries of the unsorted array, so it only found duplicates that were next
   to each other there. Other duplicates failed an assertion in debug builds
   and were not detected in production builds. The sorted entries are now
   compared.

### Fixed `H5Dfill()` reporting success for an invalid datatype or dataspace

   When the fill datatype, the buffer datatype or the dataspace was not a
   valid identifier, `H5Dfill()` pushed an error but returned 0, which means
   success, and left the buffer unchanged. It now returns a negative value.

### Fixed a division by zero when opening a chunked dataset with a zero-sized chunk dimension

   `H5D__chunk_set_info_real()` computed the number of chunks in each dimension by dividing
   by the chunk dimension before validating that it was non-zero, and the existing validation
   was only reached in the branch where the maximum dimension was not `H5S_UNLIMITED`. A
   corrupted file that encoded a zero-sized chunk dimension therefore triggered an integer
   division by zero (a floating point exception) while the dataset was being opened. The
   dimension is now validated before the divisions, covering both the limited and unlimited
   cases, so such a dataset is rejected with an error instead of crashing. One-dimensional
   datasets were reachable because `H5D__chunk_init()` validates the chunk dimensions only
   for datasets with more than one dimension.

   See also GitHub issues #578 and #583.

### Fixed crashes when a connector or driver name is a null pointer

   `H5VLis_connector_registered_by_name()`, `H5VLget_connector_id_by_name()`
   and `H5FDis_driver_registered_by_name()` used the name without checking
   it, so a null pointer crashed the application. They now fail with an
   error.

### Fixed H5Drefresh() on virtual datasets forgetting printf gap and virtual view

Fixed a bug where calling H5Drefresh() on a virtual dataset in a file opened
with read-only access would reset the printf gap (H5Pset_virtual_printf_gap())
and virtual view (H5Pset_virtual_view()) settings.

Fixes GitHub issues #6993 and #6994

### Fixed a crash in `H5LTfind_dataset()` with a null dataset name

   `H5LTfind_dataset()` compared the names in the group with the name it
   was given without checking it, so a null pointer crashed the application.
   It now returns a negative value.

### Fixed validation and bounds-checking issues in v2 B-trees

   Opening malformed files crashed due to issues such as divide-by-zero, out-of-bounds
   read, and heap-buffer-overflow related to v2 B-trees.
   This group of issues was fixed by validating v2 B-tree header creation parameters
   at runtime instead of with assertions, bounding decoded record counts and checksum
   spans against node capacities and image lengths, and fixing a double-free on
   initialization failure in H5B2__hdr_init().

   Addresses 16 advisories
   
### Honored the SZIP encoding option when registering the filter

   When `HDF5_ENABLE_SZIP_ENCODING` was disabled, the SZIP filter could still
   advertise its encoder if the linked libaec library supported encoding. The
   filter now registers as decode-only when encoding is disabled.

### Fixed a buffer overflow in `H5Rget_obj_name()` with a buffer of one byte

   When the name of a referenced object was requested with a buffer size of 1,
   the library wrote the whole object name into the buffer instead of only a
   null terminator, overflowing it. The Fortran wrapper `h5rget_obj_name_f`
   always calls `H5Rget_obj_name()` this way when `name_len` is present, which
   crashed with allocators that detect heap overflows, such as musl's on Alpine
   Linux. The name is now always truncated to the given buffer size.

### Fixed `_Float16`-to-integer conversions skipping range and truncation checks

   Conversions from `_Float16` to `unsigned short`, `int`, `unsigned int`, `long`,
   `unsigned long`, `long long` and `unsigned long long` used a plain C cast on the
   assumption that a wide enough integer cannot overflow. Out-of-range values,
   such as infinities and negative values for unsigned types, were cast with
   undefined, platform-dependent results (on x86-64, -1 gave `UINT_MAX` but +Inf
   gave 0), and a registered conversion exception callback was never called. These
   conversions now saturate out-of-range values and report range and truncation
   exceptions to the callback, like the other floating-point to integer conversions.

### Fixed float-to-integer conversion of values that round up to the integer maximum

   An integer type's maximum rounds up to the next power of two when stored in a
   floating-point type with fewer mantissa bits, such as `INT_MAX` in a `float` or
   `LLONG_MAX` in a `double`. Converting that value to the integer type without a
   conversion exception callback cast it out of range instead of saturating it,
   giving `INT_MIN` for a `float` of 2^31 on x86-64. Floating-point and complex
   values at or above the converted maximum now saturate, as they already did when
   a callback was set.

### Fixed virtual dataset I/O when a mapping selects elements outside its source dataset

A virtual dataset mapping can select elements outside the extent of its source
dataset: the source selection can be made that way, the source dataset can
shrink after the mapping is created, or a source dataset found through a
printf-style name can be smaller than its block of the mapping. Reads and
writes of source datasets through a virtual dataset did not check this, so I/O
touching those elements failed with misleading errors such as "can't insert
duplicate key", silently read or wrote the wrong elements, or hung, depending
on the source dataset's layout and chunk size.

The library now checks the elements accessed in each source dataset against the
source dataset's current extent, and fails the read or write with an error
naming the source dataset. I/O on the parts of a virtual dataset that map to
elements inside the source dataset's extent is unchanged.

For printf-style mappings, reading a virtual dataset whose source datasets are
smaller than their blocks previously succeeded and returned undefined values for
the missing elements. It now fails, so applications that relied on the old
behavior must limit the selection to elements that exist in the source datasets.

Reads and writes also now fail, instead of crashing, when a mapping's source
selection has a different rank than its source dataset, such as a 2-D selection
on a scalar or 3-D source dataset.

Fixes GitHub issue #6893.

### Fixed a crash when using a file ID after closing the file failed

   If an I/O error occurred while a file was being closed, for example because
   the disk holding it became unavailable, `H5Fclose()` returned an error but
   left the file ID registered even though the file had already been torn down.
   Any later call that used that ID, such as `H5Iget_name()`, could crash.

   When closing a file fails after the file has been torn down, the file ID is
   now removed, so later calls that use it fail with an invalid ID error. A
   close that is refused, for example because objects are still open with the
   `H5F_CLOSE_SEMI` close degree, still leaves the file ID valid.

   This applies to files opened directly with the native VOL connector. Files
   opened through another VOL connector, including a pass-through connector
   stacked on the native one, behave as before.

   Fixes GitHub issue #6928.

### Fixed assertion failures and undefined behavior when opening malformed files

   Several malformed files triggered assertion failures in debug builds, or undefined behavior, while being opened or closed:

   - `H5O__dtype_encode_helper()` passed a NULL value array to `memcpy()` when encoding an enumeration datatype with no members. The values are now only copied when there are members.
   - `H5O__cache_deserialize()` freed a partially decoded object header without forcing the free, so messages dirtied during the decode triggered an assertion in `H5O__free()`.
   - `H5O__shared_decode()` asserted that a shared message stored in the shared object header message heap had message version 3 or later. It now fails with a version error.
   - A local heap with a zero-length data block was loaded as if it had a separate data block. It is now treated like the empty heap `H5HL_create()` makes.
   - `H5F_addr_decode_len()` checked the wrong byte when an address was wider than `haddr_t`. Such addresses are now decoded as `HADDR_UNDEF`.
   - `H5F__dest()` asserted that the metadata cache was clean even when no flush was requested, e.g. after a failed open, or when the flush failed.
   - `H5HL_protect()` asserted that the local heap address was defined, although `H5G__stab_valid()` calls it to check whether the address in a symbol table message is valid. It now fails with an error.

   Fixes GitHub issues #6621, #6623, #6625, #6626, #6627, #6628 and #6629. #6622 was already fixed, and #6624 is addressed by the removal of `H5C_MAX_ENTRY_SIZE` described below.

### Fixed a hang in other AWS libraries' shutdown after the ROS3 VFD was used

   The ROS3 VFD's AWS event loop group and host resolver were released only in an
   atexit() handler on non-Windows platforms. Their threads are "managed"
   aws-c-common threads, so another aws-c-* user in the same process that joins all
   managed threads during its own shutdown, such as Aws::ShutdownAPI() in the AWS C++
   SDK, would wait forever for them. OPeNDAP BES hits this when unloading its modules.
   H5close() now releases the event loop group and host resolver so that their threads
   exit. aws_s3_library_clean_up() still runs from the atexit() handler, as it also
   joins threads owned by other aws-c-* users, and the ROS3 VFD can be used again after
   H5close().

### Fixed independent MPI-IO transfers larger than 2 GiB with pre-MPI-4 libraries

   MPI libraries older than MPI-4 have no large-count I/O routines, so the MPI-IO
   VFD described a single independent read or write larger than `INT_MAX` bytes
   with a derived datatype. Some of those libraries mishandle that transfer: with
   Open MPI 3.x, ROMIO rejects it with `MPI_ERR_COUNT` and ompio performs a short
   write, so `H5Dwrite()` failed with "file write failed" (seen in `t_bigio`).

   When the MPI library reports a version older than MPI-4, the MPI-IO VFD now
   splits such independent transfers into chunks of at most 1 GiB. MPI-4
   libraries continue to use the derived-datatype path.

   Fixes GitHub issue #6862

### Fixed MPI-IO hints being shortened on every file open with MS-MPI

   After opening a file, the MPI-IO VFD copies the hints that the MPI library
   actually used back into the file access property list. When that list already
   held an info object, each hint value was fetched with `MPI_Info_get()` using
   the exact length reported by `MPI_Info_get_valuelen()`. MS-MPI counts the NUL
   terminator in that length and dropped the last character of every value, so a
   FAPL reused across several `H5Fcreate()` / `H5Fopen()` calls accumulated
   shortened hints (`cb_config_list` went from `*:1` to `*:` to an empty string)
   until `MPI_File_open()` failed with "Other I/O error ... No aggregators match".
   This broke `t_filters_parallel`, `t_pmulti_dset` and `t_select_io_dset` on
   Windows with MS-MPI. The VFD now offers the full value buffer to
   `MPI_Info_get()`, which is correct with every MPI implementation.

### Fixed MPI-IO transfers with non-contiguous memory buffers on MS-MPI

   MS-MPI's ROMIO cannot perform file I/O with a non-contiguous memory
   datatype. HDF5 describes hyperslab and point selections with such datatypes,
   and on Windows with MS-MPI the resulting transfers failed in several ways:
   collective writes failed with "The supplied user buffer is not valid for the
   requested operation" (data sieving disabled) or corrupted memory and hung
   (data sieving enabled), and reads crashed with an access violation or hung.
   This broke `t_bigio`, `testphdf5 -o cchunk3` and `testphdf5 -o tldsc`,
   among others.

   On MS-MPI the MPI-IO VFD now stages every transfer whose memory datatype is
   derived through a contiguous buffer: writes gather the data into it with
   `MPI_Sendrecv()` on `MPI_COMM_SELF` and write it as `MPI_BYTE`, and reads
   read `MPI_BYTE` into it and scatter the result back the same way. Other MPI
   implementations are not affected.

### Fixed integer conversions that change byte order and precision or signedness

   Integer conversions with equal storage sizes could select a byte-swap converter even
   when precision or signedness differed. This could turn negative values into positive
   values or skip a range exception callback. Both byte-swap converters now require
   matching integer precision and signedness, allowing the general integer converter
   to handle these cases correctly.

### Fixed thread-enabled builds on platforms without pthread cancellation support

   CMake now checks whether the pthread cancellation APIs can be compiled and
   linked. On platforms without these APIs, such as Android, the library uses
   its existing no-op cancellation path while retaining thread synchronization
   and thread-safe support. The existing cancellation behavior is unchanged
   on platforms where the check succeeds.

   The thread cancellation test is only enabled when the required pthread
   cancellation APIs are available.

   Addresses GitHub issue #4987.

### Fixed an uninitialized pointer read in H5Pget_fapl_ros3_token()

`H5Pget_fapl_ros3_token()` declared its source pointer without an initializer
and assigned it only when the file access property list actually carried a
session token property. When no token had been set with
`H5Pset_fapl_ros3_token()`, the function still dereferenced that pointer,
reading uninitialized stack memory.

The function now matches `H5Pget_fapl_ros3_endpoint()`: when no token is set,
the destination buffer is zeroed and the call succeeds. Both getters also handle
a NULL stored value, which previously left the caller's buffer untouched in
`H5Pget_fapl_ros3_endpoint()`. The existing behavior of silently truncating a
token value that does not fit the caller's buffer is unchanged, but is now
documented.

Fixes GitHub issue #6757.

### Fixed `H5Fcreate()` emptying a file that another process has locked

When another process had a file open, `H5Fcreate()` with `H5F_ACC_TRUNC` failed
with a file locking error as expected, but only after it had already discarded
the file's contents. The library now acquires the file lock before truncating
the file, so a create that fails because of a conflicting lock leaves the
existing file intact. This applies to every file driver that supports file
locking.

Fixes GitHub issue #6919.

### Fixed a buffer overflow when decoding a chunked layout from an encoded property list

   The dataset creation property list decoder read the number of chunk dimensions from an
   encoded property list as a single byte and only rejected a count of zero, then wrote that
   many dimensions into a fixed-size array holding `H5S_MAX_RANK + 1` entries. A crafted buffer
   passed to `H5Pdecode()` with a larger count overran that array and read past the end of the
   input buffer. `H5P__dcrt_layout_dec()` now rejects a count greater than `H5O_LAYOUT_NDIMS`,
   the bound the object header layout message decoder already enforces.

### Fixed a heap buffer overflow when reading a corrupted version 2 B-tree node

   The record count for a version 2 B-tree node is read from the file and was not checked against the node's capacity. A corrupted file could declare more records than a node can hold, causing reads past the end of the node image. The library now rejects such a node when it is loaded.

### Fixed heap buffer overflows and memory exhaustion when building attribute and link tables from corrupted files

   Attribute and link tables for dense storage were sized directly from the stored record count before the index was read, and their fill loops checked table capacity only with debug assertions. A corrupted file could declare a count smaller than the number of records in the index to write past the end of the table, declare a count larger than the number of records to pass `NULL` link names to `qsort()`, or declare a huge count to trigger an unbounded allocation or integer wraparound. The library now grows attribute and link tables incrementally as records are decoded, guards table growth against integer overflow, and rejects any mismatch between the stored record count and the records found.

### Fixed a heap buffer overflow when opening a virtual dataset with a corrupted mapping count

   The number of source mappings in a virtual dataset's layout is read from the file and was used to size the mapping list without being checked. A corrupted file could declare a count large enough to overflow the allocation size, so a small buffer was allocated while the library still read and wrote the full number of entries, writing past the end of the buffer when the dataset was opened. The library now rejects a mapping count that would overflow the allocation or that is larger than the global heap block holding the mappings. `H5Pdecode()` likewise rejects an encoded dataset creation property list whose virtual mapping count would overflow, and no longer leaks the partially decoded mappings when decoding fails.

### Fixed conversion of small negative floating-point values to signed integers

   The software floating-point to integer conversion, used for example for big-endian
   data on a little-endian machine, converted negative values with a magnitude below 0.5,
   such as -0.25, to the minimum value of a signed integer type instead of 0 and reported
   `H5T_CONV_EXCEPT_RANGE_LOW` to a conversion exception callback. These values now
   convert to 0, as they do in the hardware conversion path, and no longer raise a range
   exception.

   Fixes GitHub issue #6725

### Fixed intermittent "another process has locked a portion of the file" failures with the MPI-IO VFD on Windows

   ROMIO, the MPI-IO layer used by Intel MPI and MS-MPI on Windows, performs
   non-contiguous writes with data sieving: it reads a region of the file into a
   buffer, modifies it and writes it back while holding a byte-range lock on the
   region. On NTFS those locks are mandatory, so a contiguous write from another
   rank into the same region failed with `ERROR_LOCK_VIOLATION` and the surviving
   ranks then hung in the collective operation. This was seen intermittently in
   collective writes to filtered chunked datasets, where ROMIO may fall back to
   independent strided writes. The MPI-IO VFD now sets the `romio_ds_write` hint to
   `disable` when it opens a file on Windows, unless the application has set that
   hint itself.

## Java Library

### Fixed crashes in binary output from `H5export_dataset()` and `H5export_attribute()`

   Exporting as binary crashed when a dataset, attribute, array or sequence held more than
   one variable-length string, because the string's length replaced the element size used
   to step to the next element. Where it did not crash, it could write the wrong strings. It
   also crashed on a NULL variable-length string. These strings are now exported correctly,
   and a NULL string is written as nothing, the same as an empty string.

### Fixed empty text output from `H5export_dataset()` and `H5export_attribute()` on macOS

   On macOS, exporting a dataset or attribute as text always wrote a single empty line,
   with no error. The text formatting code branched on an uninitialized format string for
   64-bit integers, which is undefined behavior and broke formatting for every type. That
   format string was replaced with direct format specifiers.

## Configuration

### Fixed Debug builds with the Intel Fortran compiler on Windows producing no PDB files

   When the Fortran compiler was ifx on Windows, the build forced
   `CMAKE_EXE_LINKER_FLAGS_DEBUG` to a bare `/DEBUG`. The icx and ifx drivers
   consume that option themselves instead of forwarding it to link.exe, so no
   executable in a Debug build received a program database (PDB) file and
   debuggers could not resolve any symbols. The override has been removed so
   that CMake's own Intel platform defaults apply, which pass `/debug` to the
   linker through `/Qoption,link,`.

### Fixed an issue with library-private compile definitions being propagated to consuming projects

   For consuming projects linking against a CMake target named hdf5::hdf5 (from CMake's
   FindHDF5 module), the version of this target added to the installed hdf5-config.cmake
   configuration file in 2.3.0 included library-private compile definitions of:

    - `-D_POSIX_C_SOURCE=200809L`
    - `-D_GNU_SOURCE`
    - `-D_LARGEFILE_SOURCE`

   in the `INTERFACE_COMPILE_DEFINITIONS` on Linux systems. This caused those consuming
   projects to inherit these flags at build time, potentially causing breakage. These flags
   were also previously exposed on the existing (hdf5::)hdf5-shared and (hdf5::)hdf5-static
   targets. They are now properly library-private and no longer transitive compile definitions.

### Fixed a crash in the R-tree code on iOS, tvOS, watchOS and visionOS

   `H5_HAVE_DARWIN` was defined only when `CMAKE_SYSTEM_NAME` is `Darwin`, so builds for
   iOS, tvOS, watchOS and visionOS called Apple's BSD-style `qsort_r()` with the GNU
   argument order. The comparator and context pointers were swapped, and the R-tree code
   used for virtual datasets crashed on its first comparison. These builds also skipped
   Darwin's `INT_MAX` limit on the size of a single POSIX read or write.

   `H5_HAVE_DARWIN` is now defined for these platforms too.

   Fixes GitHub issue #6917

### Fixed shared library test failures on Cygwin

   Cygwin builds PE DLLs, but the public API was not declared with
   `__declspec(dllimport)`, so the address of a library function taken by an
   application, such as `H5Eprint1`, did not compare equal to the address the
   library itself uses. The API is now decorated the same way as with MSVC, which
   fixes the `cache_api` and `err_compat` tests. Test helper programs started by
   `runExecute.cmake` now also find the HDF5 DLLs through `PATH`, which fixes the
   `accum` test.

   Addresses GitHub issue #5067

## Tools

### Fixed the SZIP parameters in the XML output of `h5dump`

   For a dataset with another filter before SZIP, such as shuffle,
   `h5dump --xml` printed SZIP parameters that the dataset does not have, for
   example `Pixels_per_block="0"`. The number of filter values that it asked
   for was left at the count of the filter before, so the values of the SZIP
   filter were not all read. The count is now set for each filter.

### Fixed the size of `H5T_NATIVE_LONG` data in `h5import`

   With a configuration file that gives the datatype as `H5T_NATIVE_LONG` or
   `H5T_NATIVE_ULONG`, `h5import` read the input as 32-bit numbers, also on
   platforms where a `long` has 64 bits. It now uses the size of a `long`.

### Fixed `h5diff` comparisons of `long double` and complex data

   `h5diff` could report that two equal `long double` values differ, with a
   difference of 0. It compared the bytes of the values, and on platforms where
   a `long double` has padding bytes, such as x86-64, those bytes can differ
   between equal values. The values are now compared.

   With the `--relative` option, `h5diff` did not report a difference between
   complex numbers when the real part was zero in the first object and not zero
   in the second, unless the imaginary parts differed enough. Such numbers are
   now reported as not comparable, like real numbers are.

### Fixed `h5diff` for 64-bit integers inside other datatypes where `long` has 32 bits

   On a platform where `long` has 32 bits, such as Windows, `h5diff` failed
   with an error when it compared 64-bit integers that are members of a
   compound datatype or elements of an array or variable-length datatype. It
   now compares them as `long long` values.

### Fixed a heap buffer over-read in h5diff when comparing fixed-length strings

   h5diff computed the length of fixed-length, null-terminated strings with `strlen()` and only
   then clamped it to the string size. A string that fills its whole buffer has no terminator
   inside it, so `strlen()` read past the end of the buffer. This could crash h5diff and the
   h5repack tests, as seen on OpenBSD with the stdio, split and family drivers. The length is now
   computed with `strnlen()` bounded by the string size, which gives the same result without the
   over-read.

## Performance

## Fortran API

## High-Level Library

### Fixed `H5LTtext_to_dtype()` returning the datatype of an earlier call

   After a call of `H5LTtext_to_dtype()` with a text that ends in
   `H5T_NATIVE_FLOAT`, `H5T_NATIVE_DOUBLE` or `H5T_NATIVE_LDOUBLE`, the next
   call ignored its text and returned a datatype from the earlier text. Each of
   these names is the start of a longer name, such as
   `H5T_NATIVE_DOUBLE_COMPLEX`, so the scanner read on past the end of the
   text, got the same text again and kept it for the next call. The scanner
   now gets each text once and starts afresh for every call. The same change
   fixes a buffer overflow in the scanner for a text of more than 16 KiB.

## Fortran High-Level APIs

### Fixed `h5dsget_label_f` returning a wrong label length on 32-bit platforms

   The interface to the C function `H5DSget_label()` declared its `ssize_t`
   return value as `INTEGER(HSSIZE_T)`, which is 64 bits wide. On platforms
   with a 32-bit `ssize_t` the upper half of the result was undefined, so
   `h5dsget_label_f` could fail or leave the `size` argument unchanged. The
   return value is now declared as `INTEGER(SIZE_T)`.

## Documentation

## F90 APIs

## C++ APIs

## Testing

# ✨ Support for new platforms and languages

# ☑️ Platforms Tested

A table of platforms tested can be seen on the [wiki](https://github.com/HDFGroup/hdf5/wiki/Platforms-Tested).
Current test results are available [here](https://my.cdash.org/index.php?project=HDF5).

# ⛔ Known Problems

- When performing implicit datatype conversion on specific non-IEEE floating-point format data, HDF5 may improperly convert some data values:

   When performing I/O operations using a non-IEEE floating-point format datatype, HDF5 may improperly convert some data values due to incomplete handling of non-IEEE types. Such types include the following pre-defined datatypes:

    H5T_FLOAT_F8E4M3
    H5T_FLOAT_F8E5M2
    H5T_FLOAT_F6E2M3
    H5T_FLOAT_F6E3M2
    H5T_FLOAT_F4E2M1

   If possible, an application should perform I/O with these datatypes using an in-memory type that matches the specific floating-point format and perform explicit data conversion outside of HDF5, if necessary. Otherwise, read/written values should be verified to be correct.

- When the library detects and builds in support for the _Float16 datatype, an issue has been observed on at least one MacOS 14 system where the library fails to initialize due to not being able to detect the byte order of the _Float16 type [#4310](https://github.com/HDFGroup/hdf5/issues/4310):

     #5: H5Tinit_float.c line 308 in H5T__fix_order(): failed to detect byte order
     major: Datatype
     minor: Unable to initialize object

   If this issue is encountered, support for the _Float16 type can be disabled with a configuration option:

     `CMake: HDF5_ENABLE_NONSTANDARD_FEATURE_FLOAT16=OFF`

- When HDF5 is compiled with NVHPC versions 23.5 - 23.9 (additional versions may also be applicable) and with -O2 (or higher) and -DNDEBUG, test failures occur in the following tests:

   - H5PLUGIN-filter_plugin
   - H5TEST-flush2
   - H5TEST-testhdf5-base
   - MPI_TEST_t_filters_parallel

  Sporadic failures (even with lower -O levels):

   - Java JUnit-TestH5Pfapl
   - Java JUnit-TestH5D

  Also, NVHPC will fail to compile the test/tselect.c test file with a compiler error of `use of undefined value` when the optimization level is -O2 or higher.

   This is confirmed to be a [bug in the nvc compiler](https://forums.developer.nvidia.com/t/hdf5-no-longer-compiles-with-nv-23-9/269045) that has been fixed as of 23.11. If you are using an affected version of the NVidia compiler, the work-around is to set the optimization level to -O1.

- CMake files do not behave correctly with paths containing spaces

   Do not use spaces in paths because the required escaping for handling spaces results in very complex and fragile build files.

- At present, metadata cache images may not be generated by parallel applications. Parallel applications can read files with metadata cache images, but since this is a collective operation, a deadlock is possible if one or more processes do not participate.

- The subsetting option in `ph5diff` currently will fail and should be avoided

   The subsetting option works correctly in serial `h5diff`.

- Flang Fortran compilation will fail (last check version 17) due to not yet implemented: (1) derived type argument passed by value (H5VLff.F90), and (2) support for REAL with KIND = 2 in intrinsic SPACING used in testing.

- Fortran tests HDF5_1_8.F90 and HDF5_F03.F90 will fail with Cray compilers greater than version 16.0 due to a compiler bug. The latest version verified as failing was version 17.0.

- Several tests currently fail on certain platforms:
   MPI_TEST-t_bigio fails with spectrum-mpi on ppc64le platforms.

   MPI_TEST-t_subfiling_vfd and MPI_TEST_EXAMPLES-ph5_subfiling fail with
   cray-mpich on theta and with XL compilers on ppc64le platforms.

- File space may not be released when overwriting or deleting certain nested variable length or reference types.

Known problems in previous releases can be found in the HISTORY*.txt files in the HDF5 source. Please report any new problems found to <a href="mailto:help@hdfgroup.org">help@hdfgroup.org</a>.
