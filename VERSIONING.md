# Versioning

seatuya follows [Semantic Versioning](https://semver.org/) 2.0.0, as filsys
does (POLICIES 3.4).

## The public contract

The public API is the installed `seatuya.h` header, which `tools/genapi`
writes from `api/seatuya.api`; `tests/abi.*` pin every declaration in it
(prototypes, enums and their values, typedefs) and `src/seatuya.sym` lists the
exported symbols.  The wire protocols (3.1, 3.3, 3.4, 3.5) are defined by the
Tuya devices, and the file formats (`seatuya.conf(5)`, `tinytuya.json(5)`) by
their manual pages; a change to how an existing file or frame is read is a
breaking change.  The internal headers under `src/core/` are not part of the
contract and may change without a version bump.

- **MAJOR (x)**: any backward-incompatible change: a changed signature or
  meaning of a `seatuya.h` call, a removed symbol, a changed enum value, a
  changed struct layout, or a changed reading of an existing file or frame.
- **MINOR (y)**: backward-compatible additions: a new call, a new enum value,
  a new field in a struct that the library allocates.
- **PATCH (z)**: backward-compatible bug fixes only.

Until 1.0.0 the API is not yet promised stable (the author, 2026-12-03: the
API "is stable once released"): 0.2.0 is the first release of the one API
(`tuya_open`, `tuya_free`, `tuya_refresh` ...), and from it a change that
breaks `seatuya.h` raises MAJOR, or, while MAJOR is 0, MINOR.

## The library's generation

`libseatuya.so.N`: N, the ABI generation, is 2 now and rises exactly when
MAJOR does (when MAJOR is 0, when the ABI breaks), never otherwise.
The package version is in `configure.ac`, `NEWS` and `tuya_version()`.

## The bindings

The raw layer of each language is made from the same description, so it moves
with `seatuya.h` and carries the same version.  A language's idiomatic layer is
versioned with the library; a change in one that breaks its callers is a
MAJOR change of the library too.

## Releasing

A release is a change of the version in `configure.ac`, the section of `NEWS`
and the `ChangeLog`, tagged `vX.Y.Z`, with the ABI pins (`tests/abi.sh update`)
changed in the same commit as the API they describe, never in a later one.
