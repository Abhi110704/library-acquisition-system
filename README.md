# Library Acquisition System

**Language:** C++17

A dependency-free library-acquisition system that models print and electronic resources, pricing rules, budgets and quotas, order history, catalogue persistence, lending, and currency-safe money calculations.

## About

A dependency-free C++17 system for library acquisitions. It models print and electronic resources (books, e-books, audiobooks, journals, magazines, and theses), applies pricing, discount, and tax rules, and manages department budgets, category quotas, vendor selection, order history, lending, and catalogue persistence. Money calculations are currency-safe, using fixed-point arithmetic and rejecting mixed-currency operations.

**Key features:**
- Resource hierarchy with inheritance and runtime polymorphism
- Pricing rules: hardcover surcharge, bulk discounts, electronic seat pricing, and taxes
- Department budgets with carry-forward, quotas, batch orders, and cancellations with refunds
- Search by author, ISBN/ISSN, and publication year, with save/load persistence
- Borrowing and electronic-session limits based on holdings
- Assertion-based test suite built with CMake

## Build and run

Use a Debug build so tests always execute their assertions:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure --verbose
```

The project also builds without CMake using GCC or Clang:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/*.cpp tests/test_main.cpp -o tests
./tests
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/*.cpp examples/demo.cpp -o demo
./demo
```

The test program prints the number of assertion checks passed. GitHub Actions builds and tests both Debug and Release configurations; the test source keeps standard assertions active in Release builds.

## Implemented resource types

```
Resource
├── Book
├── ElectronicResource
│   ├── EBook
│   └── AudioBook
├── Journal
│   └── Magazine
└── Thesis
```

- **Book:** authors, ISBN, edition and paperback/hardcover binding.
- **ElectronicResource:** access URL, licence model, platform fee and concurrent-seat pricing.
- **EBook:** authors, ISBN, PDF/EPUB/HTML format and DRM status; inherits electronic licensing and pricing.
- **AudioBook:** narrator and positive duration in minutes; inherits electronic licensing and pricing.
- **Journal:** ISSN, positive issues-per-year count and subscription length.
- **Magazine:** derives from Journal and adds postage for each issue.
- **Thesis:** university, degree and supervisor; the price defaults to zero.

## Feature coverage

The repository implements the following features:

- Journal, EBook, AudioBook and Thesis resource types
- 20% hardcover surcharge
- 10% discount on print quantities of at least 10; electronic seats after seat 50 are half price
- Configurable print/electronic tax rates; reports include pre-tax, tax and post-tax costs; budgets check post-tax cost
- Per-category limit on distinct purchased titles
- Cancellation of an approved order, including budget/quota refund, holdings reduction and a separate history entry
- Independent department budgets
- Configurable year-end carry-forward and warnings when usage is strictly above 80%
- Optional all-or-nothing batch processing
- Cheapest registered vendor offer is selected and stored in the purchase record
- Author, ISBN/ISSN and inclusive year-range search; save/load recreates concrete resource types
- Print borrowing/returns and electronic sessions constrained by holdings
- Currency-aware fixed-point `Money`; mixed-currency operations are rejected
- Standard C++ `assert` tests, with assertion checks kept enabled in test builds

## Extension feature coverage

| # | Implemented behavior |
|---|---|
| 1 | Journal with ISSN, issue frequency, subscription term and print pricing |
| 2 | EBook with authors, ISBN, supported format, DRM flag and inherited electronic pricing |
| 3 | AudioBook and Thesis resource types; Thesis is free by default |
| 4 | Magazine derives from Journal and adds postage for every issue in the full subscription term |
| 5 | Hardcover surcharge of 20% |
| 6 | Print bulk discount at 10+ copies; electronic seats beyond 50 cost half price |
| 7 | Separate configurable print and electronic taxes; pre-tax and post-tax reporting |
| 8 | Per-category distinct-title quotas |
| 9 | Cancel approved orders with refunds, holdings reduction and preserved order history |
| 10 | Independent department budgets and quotas |
| 11 | Configurable budget rollover percentage |
| 12 | Warnings when usage is strictly above 80% of unit or spending quota |
| 13 | Optional all-or-nothing batch processing |
| 14 | Stable descending priority order for batch requests; equal priorities keep input order |
| 15 | Cheapest vendor offer selected and recorded |
| 16 | Search by author, ISBN/ISSN and inclusive publication-year range |
| 17 | Save/load catalogue with concrete derived types, holdings and currency data preserved |
| 18 | Print borrowing/return and electronic sessions limited by held copies/licensed seats |
| 19 | Currency-aware Money; arithmetic/comparisons across currencies are rejected |

The tests exercise success and rejection paths, important thresholds, blank and whitespace-only input, invalid enum values, arithmetic and holdings overflow, malformed/duplicate persistence records, and state preservation after rejected operations. See `tests/test_main.cpp` for the executable cases.
## Pricing rules

All costs use `Money` in integer minor units, avoiding floating-point currency arithmetic.

| Resource | Cost behavior |
|---|---|
| Paperback Book | Listed price × copies; 10% bulk discount at 10+ copies |
| Hardcover Book | 20% surcharge, followed by the 10% print bulk discount when quantity is 10+ |
| Journal | Annual subscription price × copies × subscription years; print bulk discount at 10+ copies |
| Magazine | Subscription price plus postage × issues per year × subscription years × copies; bulk discount on the combined total at 10+ copies |
| ElectronicResource, EBook, AudioBook | Platform fee + full price for the first 50 seats + half price for each additional seat |
| Thesis | Listed price × quantity; defaults to zero price |

Taxes are applied by `AcquisitionManager` after resource pricing. Quota and budget checks use the post-tax cost. Vendor offers use the same resource-specific pricing adjustments.

## Input validation and error handling

The current code has explicit checks for:

- Empty or whitespace-only resource IDs and titles, and empty/whitespace ISBNs, ISSNs, access URLs, narrator and required thesis fields.
- Non-positive publication years, journal issue counts, subscription years, audiobook duration, edition and purchase/lending quantities where applicable.
- Negative resource, platform-fee, quota and vendor prices; unsupported enum values; malformed currency codes.
- Currency mismatches in money arithmetic, budgets, vendor prices and platform fees.
- 64-bit overflow in `Money` addition, subtraction, multiplication, percentage calculations and major/minor construction.
- Negative catalogue holdings, holdings above the `int` limit, invalid catalogue record types, negative saved holdings and excessive saved author counts.
- Repeated cancellation of the same order, attempts to cancel unsuccessful/non-purchase records, and purchases/batches that would overflow holdings or money calculations.

Error handling is intentionally different by operation:

- `quote` and `purchase` throw when the request is invalid or cannot be completed.
- `canPurchase` returns `false` and can fill a reason string instead of committing anything.
- Non-atomic `processBatch` records each request's success or rejection; rejected requests do not commit.
- Atomic `processBatch(..., true)` preflights requests and rejects the entire batch if any request fails.
- `Catalog::get` and `remove` throw `NotFoundError`; duplicate IDs throw `DuplicateIdError`; quota and overall-budget failures use `QuotaExceededError` and `BudgetExceededError`; checked arithmetic overflow uses `std::overflow_error`.
- Catalogue loading throws on malformed or unsupported input. Current save files use the `CATALOG_V2 2` header and preserve currency codes; older unversioned files are read as INR records.

The regression suite checks that failure paths do not change budget or holdings in the tested cases. It also explicitly tests the expected-exception helper against expected exceptions, different exception types and operations that throw nothing. See `tests/test_main.cpp` for the exact assertions.

## Source layout

```
include/bookmgmt/             Public headers
src/                          Implementations
examples/demo.cpp             End-to-end example
tests/test_main.cpp           Assert-based regression suite
DESIGN_NOTES.md                    Q1–Q16 implementation notes
CMakeLists.txt                Library, demo, test target and CTest registration
.github/workflows/cpp-tests.yml  Debug build/test workflow
```

The umbrella header is `bookmgmt/bookmgmt.h`; it includes the public resource, budget, acquisition, persistence and lending APIs.

## README extension exercises

The following extensions from the original starter README are implemented and tested in this repository:

- **Magazine:** derives from `Journal`; cost includes postage for every issue across the subscription term. The print bulk discount applies to the combined subscription-plus-postage amount.
- **Priority-based batch processing:** higher-priority requests are processed first. Equal priorities preserve their original input order (stable ordering). Both normal and all-or-nothing processing use the same order.

Magazine tests cover price calculations, zero/negative quantities, the 10-copy threshold, invalid postage/currency, overflow, vendor quotes, and save/load concrete-type preservation. Priority tests cover extreme integer priorities, stable ties, scarce-budget outcomes, and atomic success/failure without partial state changes.
