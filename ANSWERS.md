# OOPD Assignment 2 - Abhiyanshu Anand

Roll Number: MT26009

## Questions Attempted

I attempted all questions from Q1 to Q16.

## Q1 - Journal

Added a `Journal` class derived from `Resource`. It stores ISSN, number of issues per year, and subscription length. The subscription length must be at least 1 year. The cost depends on the number of copies and subscription years.

## Q2 - EBook

Added `EBook` as a derived class of `ElectronicResource`. It stores authors, ISBN, file format, and DRM status.

Some bibliographic information such as authors and ISBN is duplicated between `Book` and `EBook`. This could be reduced by moving the common book-related information into a shared intermediate class or component.

## Q3 - AudioBook and Thesis

`AudioBook` is derived from `ElectronicResource` because it is a digital resource and can reuse the existing electronic-resource licensing and pricing behaviour.

`Thesis` is derived directly from `Resource` because it is a catalogue item and does not need the seat-based licensing model. A thesis can also have zero cost.

## Q4 - Hardcover Pricing

Hardcover books have a 20% surcharge over the listed unit price.

## Q5 - Bulk Pricing

Print purchases of 10 or more copies receive a 10% discount. For electronic resources, seats after the 50th are charged at half price.

## Q6 - Taxes

Print and electronic resources have separate configurable tax rates. Both pre-tax and post-tax amounts are shown in reports, and quota checks use the post-tax amount.

## Q7 - Different-title Quota

Added a limit on the number of different titles that can be purchased in each category. Buying another resource with the same title does not use an additional title slot.

## Q8 - Cancellation

An approved order can be cancelled. The budget and quota usage are refunded and holdings are reduced. The original order stays in the history and a separate cancellation record is added.

## Q9 - Department Budgets

Added separate budgets and quotas for departments. A purchase can be charged to a specified department.

## Q10 - Year-end Rollover

Added configurable carry-forward of part of the unspent budget for the next year. The implementation also reports categories that have crossed the 80% usage level.

## Q11 - All-or-nothing Batch

Added an option for atomic batch processing. When this option is enabled, if any request fails, none of the requests are committed.

## Q12 - Vendors

Added vendor offers with different prices. The cheapest vendor is selected for a purchase, and the vendor used is stored in the order history.

## Q13 - Catalogue Search and Save/Load

Added searches by author, ISBN/ISSN, and publication-year range. Catalogue data can also be saved and loaded. Each saved resource includes its concrete type so the correct derived class can be created while loading.

## Q14 - Lending

Print resources can be borrowed and returned according to the number of copies held. Electronic resources allow concurrent sessions up to the number of licensed seats.

## Q15 - Money and Currency

Added a currency code to `Money`. Adding, subtracting, or comparing different currencies throws an exception.

## Q16 - Assert-based Tests

Replaced the custom test macros with standard C++ `assert` checks while keeping the original test meanings. The test source explicitly undefines `NDEBUG` before including `<cassert>`, so Release configuration flags do not silently disable the checks.

## Verification

The test suite currently passes with:

741/741 checks passed (assert-based tests; Debug and Release CI)

The expanded suite also exercises arithmetic overflow (including percentage overflow), malformed currency codes, invalid metadata and enum values, whitespace-only vendor/department names, negative budgets/quotas, null catalogue entries, whitespace-only patron IDs, invalid resource-category enum values, catalogue holdings limits, budget/vendor currency mismatches, currency-aware persistence, unsupported/truncated/duplicate catalogue records, malformed saved booleans and Magazine postage, duplicate cancellation, bibliography/electronic-resource validation, and acquisition/batch overflow rejection. The exception expectation helper is also tested for the expected type, a different type, and no exception.

## Starter README Extension Exercises

**Magazine:** implemented as a subclass of Journal. Its total includes the subscription price and per-issue postage over the subscription term. The print bulk discount applies to the combined total. Tests cover boundary quantities, invalid postage/currency, overflow, vendor quotes, and save/load concrete-type preservation. Priority tests cover extreme integer priorities, equal-priority stability, budget competition, atomic success, and atomic rejection without changing holdings or spending.

**Priority-based batch processing:** requests are processed in descending priority while preserving input order for equal priorities. Both ordinary and all-or-nothing batches use the same stable ordering; tests cover extreme integer priorities, ties, scarce budgets, and atomic failure without state changes.

## LLM Used

OpenAI ChatGPT (Codex) was used as an assistance tool to review the assignment requirements, inspect the implementation for missing cases, improve and run tests, and check the submission files. The submitted code and test results were reviewed in the project repository.

### Questions and Prompts Used (Refined)

The following prompts are clarified versions of the questions and requests used during the project work. They preserve the intent of the requests; they are not verbatim transcripts.

1. **Assignment review:** Compare the complete project with the assignment PDF and README. Verify every required question and feature, identify omissions or conflicts, and report the result as a checklist.
2. **Implementation and edge-case testing:** Review the implementation and run the available tests. Check normal, boundary, invalid, and failure inputs, including the Magazine class in the README extension exercises. Report any failing tests, missing checks, or behavior that could leave state inconsistent.
3. **Submission naming and contents:** Check which files are supplied starter files and which were added. Verify the required `MT26009_` file naming and beginning-of-file author comments for added code, while respecting the stated exceptions for README and Makefile and the exact answer-file name required by the assignment.
4. **GitHub and local repository:** Verify that the GitHub default branch contains the expected project files and that the local copy agrees. Check the branch count and the latest available build and test status.
5. **Submission archive:** Prepare and verify a ZIP named `MT26009_A2.zip` with the required project contents. Remove generated build artifacts and unrelated files from the archive, then confirm the archive opens and contains the updated answer file.

