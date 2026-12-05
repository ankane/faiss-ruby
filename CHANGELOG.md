## 0.6.6 (unreleased)

- Updated Faiss to 1.16.1
- Added `CVar` module

## 0.6.5 (2026-11-10)

- Updated Faiss to 1.16.0

## 0.6.4 (2026-09-17)

- Updated Faiss to 1.15.1

## 0.6.3 (2026-08-03)

- Updated Faiss to 1.15.0

## 0.6.2 (2026-06-13)

- Updated Faiss to 1.14.3

## 0.6.1 (2026-05-23)

- Updated Faiss to 1.14.2

## 0.6.0 (2026-04-06)

- Updated Faiss to 1.14.1
- Added `id_map` method to `IndexIDMap2`
- Switched to `numo-narray-alt`
- Dropped support for Ruby < 3.3
- Dropped support for C++17

## 0.5.3 (2026-02-12)

- Added `IndexIDMap2` class
- Added `remove_ids` method
- Added `reconstruct_batch` and `reconstruct_n` methods
- Fixed error when searching frozen indexes
- Fixed memory leak with frozen exceptions

## 0.5.2 (2026-01-02)

- Fixed error with Rice 4.8

## 0.5.1 (2025-12-20)

- Updated Faiss to 1.13.2
- Added `reconstruct` method

## 0.5.0 (2025-11-12)

- Updated Faiss to 1.13.0
- Added support for releasing GVL

## 0.4.3 (2025-10-26)

- Fixed error with Rice 4.7

## 0.4.2 (2025-08-13)

- Updated Faiss to 1.12.0

## 0.4.1 (2025-06-18)

- Fixed error with Rice 4.6

## 0.4.0 (2025-04-25)

- Updated Faiss to 1.11.0
- Dropped support for Ruby < 3.2

## 0.3.4 (2025-02-10)

- Fixed error with Rice 4.5

## 0.3.3 (2025-01-30)

- Updated Faiss to 1.10.0

## 0.3.2 (2024-10-05)

- Updated Faiss to 1.9.0

## 0.3.1 (2024-03-13)

- Updated Faiss to 1.8.0
- Fixed memory leak with `load` and `index_binary_factory` methods

## 0.3.0 (2023-05-11)

- Fixed error on Fedora
- Dropped support for Ruby < 3

## 0.2.7 (2023-04-20)

- Updated Faiss to 1.7.4

## 0.2.6 (2023-04-11)

- Added `add_with_ids` method
- Added `IndexIDMap`

## 0.2.5 (2022-12-27)

- Updated Faiss to 1.7.3
- Fixed installation errors on Mac

## 0.2.4 (2022-01-10)

- Updated Faiss to 1.7.2

## 0.2.3 (2021-12-17)

- Fixed installation error with ARM Mac

## 0.2.2 (2021-06-08)

- Fixed installation error

## 0.2.1 (2021-06-07)

- Updated Faiss to 1.7.1

## 0.2.0 (2021-05-23)

- Improved performance
- Updated to Rice 4
- Dropped support for Ruby < 2.6

## 0.1.7 (2021-03-26)

- Added `IndexScalarQuantizer` and `IndexIVFScalarQuantizer`

## 0.1.6 (2021-03-21)

- Added support for inner product to `IndexIVFFlat` and `IndexIVFPQ`
- Added `ParameterSpace`
- Added `nprobe=` method

## 0.1.5 (2021-03-14)

- Added `--with-optflags` option
- Added support for inner product to `IndexHNSWFlat`

## 0.1.4 (2021-02-04)

- Updated Faiss to 1.7.0

## 0.1.3 (2020-10-22)

- Updated Faiss to 1.6.4

## 0.1.2 (2020-08-17)

- Updated Faiss to 1.6.3

## 0.1.1 (2020-03-09)

- Vendored library
- Added `save` and `load` methods

## 0.1.0 (2020-03-08)

- First release
