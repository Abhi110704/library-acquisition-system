// Demo: builds a small catalog, sets a budget with per-category quotas,
// configures taxes, and runs purchase requests through the acquisition manager.

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "bookmgmt/bookmgmt.h"
#include "bookmgmt/MT26009_Lending.h"

using namespace bookmgmt;

int main() {
    Catalog catalog;

    catalog.emplace<Book>(
        "B001", "Clean Code",
        std::vector<std::string>{"Robert C. Martin"},
        "978-0132350884", "Prentice Hall", 2008,
        Money::of(450));

    // Q4 + Q5:
    // B002 is hardcover, so it gets a 20% surcharge.
    // Bulk purchases of 10 or more copies receive the 10% print discount.
    catalog.emplace<Book>(
        "B002", "The C++ Programming Language",
        std::vector<std::string>{"Bjarne Stroustrup"},
        "978-0321563842", "Addison-Wesley", 2013,
        Money::of(1200), 4, Binding::Hardcover);

    // Q7: a second distinct Book title.
    catalog.emplace<Book>(
        "B003", "Design Patterns",
        std::vector<std::string>{"Erich Gamma"},
        "978-0201633610", "Addison-Wesley", 1994,
        Money::of(700));

    // Q7: different resource ID, but the same title as B001.
    // This should count as the same title for the title quota.
    catalog.emplace<Book>(
        "B004", "Clean Code",
        std::vector<std::string>{"Another Edition Author"},
        "978-0000000001", "Example Publisher", 2025,
        Money::of(500));

    catalog.emplace<EBook>(
        "E001",
        "Effective Modern C++",
        std::vector<std::string>{"Scott Meyers"},
        "978-1491903995",
        "O'Reilly",
        2014,
        Money::of(50),
        "https://example.com/ebook",
        EBookFormat::EPUB,
        true,
        LicenseModel::AnnualSubscription,
        Money::of(100));

    catalog.emplace<AudioBook>(
        "A001",
        "The Pragmatic Programmer",
        "David Thomas",
        600,
        "Addison-Wesley",
        2019,
        Money::of(40),
        "https://example.com/audiobook",
        LicenseModel::AnnualSubscription,
        Money::of(100));

    catalog.emplace<Thesis>(
        "T001",
        "Efficient Algorithms for Large Graphs",
        "IIIT Delhi",
        "M.Tech",
        "Dr. Anuj Grover",
        "IIIT Delhi",
        2026);

    catalog.emplace<ElectronicResource>(
        "R001", "IEEE Xplore Digital Library", "IEEE", 2026,
        Money::of(150), "https://ieeexplore.example",
        LicenseModel::AnnualSubscription, Money::of(2000));

    catalog.emplace<ElectronicResource>(
        "R002", "MATLAB Campus Licence", "MathWorks", 2026,
        Money::of(400), "https://licensing.example/matlab",
        LicenseModel::Perpetual);

    catalog.emplace<Journal>(
        "J001", "Nature", "0028-0836", 52,
        "Springer Nature", 2026, Money::of(900), 1);

    // README Extension Exercise 4: subscription plus postage for every issue.
    catalog.emplace<Magazine>(
        "M001", "Science Monthly", "2049-3630", 12,
        "Example Magazine Press", 2026, Money::of(300), Money::of(5), 1);

    std::cout << "=== Catalog ===\n";

    for (const Resource* r : catalog.all()) {
        std::cout << r->summary() << "\n";
    }

    std::cout << "\n=== Details of R001 ===\n"
              << catalog.get("R001");

    std::cout << "\n=== Details of J001 ===\n"
              << catalog.get("J001");

    std::cout << "\n=== Details of M001 ===\n"
              << catalog.get("M001");

    std::cout << "\n=== Details of E001 ===\n"
              << catalog.get("E001");

    std::cout << "\n=== Details of A001 ===\n"
              << catalog.get("A001");

    std::cout << "\n=== Details of T001 ===\n"
              << catalog.get("T001");

    // Q6 uses a larger demonstration budget so the tax-inclusive
    // purchases can be shown without changing the pricing logic.
    Budget budget(Money::of(30000));

    // Q7:
    // At most 2 different Book titles may be purchased.
    budget.setQuota(
        ResourceCategory::Book,
        {20, Money::of(15000), 2});

    budget.setQuota(
        ResourceCategory::ElectronicResource,
        {40, Money::of(13300)});

    budget.setQuota(
        ResourceCategory::Journal,
        {5, Money::of(5000)});

    budget.setQuota(
        ResourceCategory::EBook,
        {10, Money::of(3000)});

    budget.setQuota(
        ResourceCategory::AudioBook,
        {10, Money::of(2000)});

    budget.setQuota(
        ResourceCategory::Thesis,
        {5, Money::of(1000)});

    AcquisitionManager acq(catalog, budget);

    // Q6: configure different tax rates for print and electronic resources.
    acq.setTaxRates({5, 10});

    std::cout << "\n=== Tax Rates ===\n";
    std::cout << "Print resources: 5%\n";
    std::cout << "Electronic resources: 10%\n";

    std::cout << "\n=== Quotes (pre-tax) ===\n";

    std::cout << "5 hardcover copies of B002 = "
              << acq.quote("B002", 5)
              << "  (20% hardcover surcharge)\n";

    std::cout << "10 hardcover copies of B002 = "
              << acq.quote("B002", 10)
              << "  (20% surcharge + 10% bulk discount)\n";

    std::cout << "20 seats of R001          = "
              << acq.quote("R001", 20)
              << "  (pre-tax, incl. platform fee)\n";

    std::cout << "50 seats of R001          = "
              << acq.quote("R001", 50)
              << "  (pre-tax, full seat price)\n";

    std::cout << "60 seats of R001          = "
              << acq.quote("R001", 60)
              << "  (pre-tax, seats 51+ at half price)\n";

    std::cout << "2 copies of J001          = "
              << acq.quote("J001", 2)
              << "  (pre-tax, 1-year subscription)\n";

    std::cout << "2 copies of M001          = "
              << acq.quote("M001", 2)
              << "  (subscription plus postage for every issue)\n";

    std::cout << "10 copies of J001         = "
              << acq.quote("J001", 10)
              << "  (pre-tax, 10% bulk discount)\n";

    std::cout << "4 seats of E001           = "
              << acq.quote("E001", 4)
              << "  (pre-tax, incl. platform fee)\n";

    std::cout << "3 seats of A001           = "
              << acq.quote("A001", 3)
              << "  (pre-tax, incl. platform fee)\n";

    std::cout << "3 copies of T001          = "
              << acq.quote("T001", 3)
              << "  (free thesis)\n";

    // Q6: the purchase records and budget use the post-tax amount.
    //
    // B001 x4:
    // pre-tax 1800.00 + 5% tax = 1890.00
    //
    // B002 x5:
    // pre-tax 7200.00 + 5% tax = 7560.00
    //
    // Electronic resources use the 10% tax rate.
    acq.processBatch({
        {"B001", 4},
        {"B002", 5},
        {"B001", 1},
        {"R001", 20},
        {"R002", 25},
        {"R002", 15},
        {"R002", 5},
        {"X999", 1},
    });

    // Q7: demonstrate the different-title quota.
    //
    // B001 = "Clean Code" → first Book title.
    // B002 = "The C++ Programming Language" → second Book title.
    // B004 = "Clean Code" → same title as B001, so no new title slot.
    // B003 = "Design Patterns" → third distinct title, so it is rejected.
    std::cout << "\n=== Q7: Different-title quota ===\n";

    const auto& bookUsage =
        budget.usageFor(ResourceCategory::Book);

    std::cout << "Different Book titles purchased: "
              << bookUsage.titles.size() << "\n";

    const auto remainingTitles =
        budget.titlesRemaining(ResourceCategory::Book);

    std::cout << "Book title slots remaining: ";

    if (remainingTitles.has_value()) {
        std::cout << remainingTitles.value();
    } else {
        std::cout << "unlimited";
    }

    std::cout << "\n";

    std::string reason;

    // B004 has a different ID but the same title as B001.
    if (acq.canPurchase("B004", 1, &reason)) {
        std::cout
            << "B004 accepted: same title as B001, so no new title slot is used.\n";

        acq.purchase("B004", 1);

        std::cout << "Different Book titles after B004: "
                  << budget.usageFor(ResourceCategory::Book)
                         .titles.size()
                  << "\n";
    } else {
        std::cout << "B004 rejected: " << reason << "\n";
    }

    // B003 introduces a third distinct title and should be rejected.
    try {
        acq.purchase("B003", 1);

        std::cout << "B003 accepted unexpectedly.\n";
    } catch (const QuotaExceededError& e) {
        std::cout
            << "B003 rejected as expected: "
            << e.what() << "\n";
    }

    // ============================================================
    // Q8: Cancellation
    // ============================================================

    std::cout << "\n=== Q8: Cancellation ===\n";

    int orderToCancel = 0;

    // Find the first approved purchase.
    // We copy the values needed below before cancellation because
    // cancel() appends a new record to history_, which may reallocate
    // the vector.
    std::string cancelledResourceId;
    std::string cancelledTitle;
    int cancelledQuantity = 0;
    Money cancelledCost;

    for (const auto& order : acq.history()) {
        if (order.approved && !order.isCancellation) {
            orderToCancel = order.orderNo;
            cancelledResourceId = order.resourceId;
            cancelledTitle = order.title;
            cancelledQuantity = order.quantity;
            cancelledCost = order.cost;
            break;
        }
    }

    if (orderToCancel != 0) {
        std::cout << "Cancelling approved order #"
                  << orderToCancel << "\n";

        std::cout << "Before cancellation:\n";
        std::cout << "  Resource: "
                  << cancelledResourceId << "\n";
        std::cout << "  Title: "
                  << cancelledTitle << "\n";
        std::cout << "  Quantity: "
                  << cancelledQuantity << "\n";
        std::cout << "  Order cost: "
                  << cancelledCost << "\n";
        std::cout << "  Holdings: "
                  << catalog.holdings(cancelledResourceId) << "\n";
        std::cout << "  Budget spent: "
                  << budget.spent() << "\n";

        const auto& cancellation = acq.cancel(orderToCancel);

        std::cout << "\nCancellation record created:\n";
        std::cout << "  Cancellation order #: "
                  << cancellation.orderNo << "\n";
        std::cout << "  Related order #: "
                  << cancellation.relatedOrderNo << "\n";
        std::cout << "  Refund: "
                  << cancellation.cost << "\n";

        std::cout << "\nAfter cancellation:\n";
        std::cout << "  Holdings: "
                  << catalog.holdings(cancelledResourceId) << "\n";
        std::cout << "  Budget spent: "
                  << budget.spent() << "\n";
        std::cout << "  Net total spent: "
                  << acq.totalSpent() << "\n";

        // Verify that the original order remains in history and that
        // a separate cancellation record has been added.
        bool originalStillPresent = false;
        bool cancellationPresent = false;

        for (const auto& order : acq.history()) {
            if (order.orderNo == orderToCancel &&
                !order.isCancellation) {
                originalStillPresent = true;
            }

            if (order.isCancellation &&
                order.relatedOrderNo == orderToCancel) {
                cancellationPresent = true;
            }
        }

        std::cout << "\nOriginal order retained in history: "
                  << (originalStillPresent ? "yes" : "no")
                  << "\n";

        std::cout << "Separate cancellation record added: "
                  << (cancellationPresent ? "yes" : "no")
                  << "\n";
    } else {
        std::cout << "No approved order is available to cancel.\n";
    }

    // ============================================================
    // Q9: Department budgets
    // ============================================================

    std::cout << "\n=== Q9: Department budgets ===\n";

    // Each department gets its own independent budget and Book quota.
    Budget csBudget(Money::of(5000));
    csBudget.setQuota(
        ResourceCategory::Book,
        {10, Money::of(3000), 3});

    Budget physicsBudget(Money::of(3000));
    physicsBudget.setQuota(
        ResourceCategory::Book,
        {10, Money::of(2500), 3});

    acq.setDepartmentBudget("Computer Science", csBudget);
    acq.setDepartmentBudget("Physics", physicsBudget);

    // Computer Science uses its own budget.
    const auto csOrder =
        acq.purchase("Computer Science", "B001", 1);

    std::cout << "Computer Science purchase:\n";
    std::cout << "  Resource: " << csOrder.resourceId << "\n";
    std::cout << "  Title: " << csOrder.title << "\n";
    std::cout << "  Quantity: " << csOrder.quantity << "\n";
    std::cout << "  Post-tax cost: " << csOrder.cost << "\n";
    std::cout << "  Department spent: "
              << acq.departmentBudget("Computer Science").spent()
              << "\n";

    // Physics has a separate budget, so its purchase does not consume
    // any of the Computer Science budget.
    const auto physicsOrder =
        acq.purchase("Physics", "B002", 1);

    std::cout << "\nPhysics purchase:\n";
    std::cout << "  Resource: " << physicsOrder.resourceId << "\n";
    std::cout << "  Title: " << physicsOrder.title << "\n";
    std::cout << "  Quantity: " << physicsOrder.quantity << "\n";
    std::cout << "  Post-tax cost: " << physicsOrder.cost << "\n";
    std::cout << "  Department spent: "
              << acq.departmentBudget("Physics").spent()
              << "\n";

    // B004 is a different resource ID but has the same title as B001.
    // It therefore reuses the existing Computer Science title slot.
    const auto sameTitleOrder =
        acq.purchase("Computer Science", "B004", 1);

    std::cout << "\nComputer Science same-title purchase:\n";
    std::cout << "  Resource: " << sameTitleOrder.resourceId << "\n";
    std::cout << "  Title: " << sameTitleOrder.title << "\n";
    std::cout << "  Post-tax cost: " << sameTitleOrder.cost << "\n";
    std::cout << "  Different Book titles in CS budget: "
              << acq.departmentBudget("Computer Science")
                     .usageFor(ResourceCategory::Book)
                     .titles.size()
              << "\n";

    std::cout << "\nDepartment budgets:\n";
    std::cout << "  Computer Science total: "
              << acq.departmentBudget("Computer Science").total()
              << "\n";
    std::cout << "  Computer Science spent: "
              << acq.departmentBudget("Computer Science").spent()
              << "\n";
    std::cout << "  Computer Science remaining: "
              << acq.departmentBudget("Computer Science").remaining()
              << "\n";

    std::cout << "  Physics total: "
              << acq.departmentBudget("Physics").total()
              << "\n";
    std::cout << "  Physics spent: "
              << acq.departmentBudget("Physics").spent()
              << "\n";
    std::cout << "  Physics remaining: "
              << acq.departmentBudget("Physics").remaining()
              << "\n";

    std::cout << "  Default budget spent: "
              << budget.spent()
              << "\n";
    std::cout << "  Default budget remains independent of department budgets: yes\n";

    // ============================================================
    // Q10: Year-end rollover
    // ============================================================

    std::cout << "\n=== Q10: Year-end rollover ===\n";

    // The current budget has already been used by the purchases above.
    // Show which categories have crossed the strict >80% warning level.
    std::cout << "Current budget remaining: "
              << budget.remaining() << "\n";

    std::cout << "Categories past 80% usage:\n";
    budget.printQuotaWarnings(std::cout);

    // Carry forward 50% of the unspent amount into a fresh next-year budget.
    // The category quota definitions are preserved, but next year's usage is 0.
    const Budget nextYear = budget.rollover(50);

    std::cout << "\nRollover setting: 50% of unspent amount\n";
    std::cout << "Next-year budget total: "
              << nextYear.total() << "\n";
    std::cout << "Next-year amount spent initially: "
              << nextYear.spent() << "\n";
    std::cout << "Next-year remaining: "
              << nextYear.remaining() << "\n";

    const auto nextYearBookQuota =
        nextYear.quotaFor(ResourceCategory::Book);
    const auto nextYearElectronicQuota =
        nextYear.quotaFor(ResourceCategory::ElectronicResource);

    std::cout << "Book quota carried forward: "
              << (nextYearBookQuota.has_value() ? "yes" : "no")
              << "\n";
    std::cout << "ElectronicResource quota carried forward: "
              << (nextYearElectronicQuota.has_value() ? "yes" : "no")
              << "\n";

    std::cout << "Next-year Book units used: "
              << nextYear.usageFor(ResourceCategory::Book).units
              << "\n";
    std::cout << "Next-year Book spend used: "
              << nextYear.usageFor(ResourceCategory::Book).spent
              << "\n";


    // ============================================================
    // Q11: All-or-nothing batch
    // ============================================================

    // Use a separate small acquisition manager so this example does not
    // change the Q1-Q10 demonstration state above.
    Catalog batchCatalog;

    batchCatalog.emplace<Book>(
        "QB1",
        "Atomic Batch Book One",
        std::vector<std::string>{"Demo Author A"},
        "ISBN-QB1",
        "Demo Publisher",
        2026,
        Money::of(100)
    );

    batchCatalog.emplace<Book>(
        "QB2",
        "Atomic Batch Book Two",
        std::vector<std::string>{"Demo Author B"},
        "ISBN-QB2",
        "Demo Publisher",
        2026,
        Money::of(200)
    );

    Budget batchBudget(Money::of(500));
    batchBudget.setQuota(
        ResourceCategory::Book,
        {5, Money::of(250), 5}
    );

    AcquisitionManager batchAcq(batchCatalog, batchBudget);

    std::cout << "\n=== Q11: All-or-nothing batch ===\n";

    std::cout << "Successful atomic batch:\n";
    const auto successfulAtomicBatch =
        batchAcq.processBatch(
            {
                {"QB1", 1},
                {"QB1", 1}
            },
            true
        );

    std::cout << "  Requests approved: "
              << (successfulAtomicBatch[0].approved &&
                  successfulAtomicBatch[1].approved ? "yes" : "no")
              << "\n";
    std::cout << "  Budget spent: " << batchBudget.spent() << "\n";
    std::cout << "  QB1 holdings: " << batchCatalog.holdings("QB1") << "\n";

    const Money spentBeforeRejectedBatch = batchBudget.spent();
    const int holdingsBeforeRejectedBatch = batchCatalog.holdings("QB2");

    std::cout << "\nRejected atomic batch (second request exceeds spend quota):\n";
    const auto rejectedAtomicBatch =
        batchAcq.processBatch(
            {
                {"QB1", 1},
                {"QB2", 1}
            },
            true
        );

    std::cout << "  First request approved: "
              << (rejectedAtomicBatch[0].approved ? "yes" : "no")
              << "\n";
    std::cout << "  Second request approved: "
              << (rejectedAtomicBatch[1].approved ? "yes" : "no")
              << "\n";
    std::cout << "  Reason for batch rejection: "
              << rejectedAtomicBatch[1].reason << "\n";
    std::cout << "  Budget unchanged: "
              << (batchBudget.spent() == spentBeforeRejectedBatch ? "yes" : "no")
              << "\n";
    std::cout << "  QB2 holdings unchanged: "
              << (batchCatalog.holdings("QB2") == holdingsBeforeRejectedBatch
                      ? "yes" : "no")
              << "\n";


    // ============================================================
    // Q12: Vendors
    // ============================================================

    // Keep Q12 in a separate manager so the earlier demonstration state
    // remains unchanged.
    Catalog vendorCatalog;

    vendorCatalog.emplace<Book>(
        "VB1",
        "Designing C++ Systems",
        std::vector<std::string>{"Demo Author"},
        "ISBN-VB1",
        "Demo Publisher",
        2026,
        Money::of(150)
    );

    vendorCatalog.emplace<Book>(
        "VB2",
        "Designing C++ Systems",
        std::vector<std::string>{"Another Author"},
        "ISBN-VB2",
        "Another Publisher",
        2026,
        Money::of(180)
    );

    Budget vendorBudget(Money::of(2000));
    vendorBudget.setQuota(
        ResourceCategory::Book,
        {10, Money::of(1000), 5}
    );

    AcquisitionManager vendorAcq(vendorCatalog, vendorBudget);

    vendorAcq.addVendor("VB1", "Alpha Books", Money::of(120));
    vendorAcq.addVendor("Designing C++ Systems", "Beta Books", Money::of(80));
    vendorAcq.addVendor("VB2", "Gamma Books", Money::of(100));

    std::cout << "\n=== Q12: Vendors ===\n";
    std::cout << "Vendor offers for 'Designing C++ Systems':\n";

    for (const auto& offer :
         vendorAcq.vendorOffers("Designing C++ Systems")) {
        std::cout << "  " << offer.vendor
                  << " -> " << offer.price << " per copy\n";
    }

    const auto cheapest =
        vendorAcq.cheapestVendor("Designing C++ Systems");

    if (cheapest) {
        std::cout << "Cheapest vendor: " << cheapest->vendor
                  << " at " << cheapest->price << " per copy\n";
    }

    std::cout << "Quote for VB2 x2: "
              << vendorAcq.quote("VB2", 2) << "\n";

    const auto& vendorOrder = vendorAcq.purchase("VB2", 2);

    std::cout << "Purchase from VB2:\n";
    std::cout << "  Vendor used: " << vendorOrder.vendor << "\n";
    std::cout << "  Pre-tax cost: " << vendorOrder.preTaxCost << "\n";
    std::cout << "  Total cost: " << vendorOrder.cost << "\n";

    const auto& sameTitleVendorOrder = vendorAcq.purchase("VB1", 1);
    std::cout << "Same title through VB1 uses: "
              << sameTitleVendorOrder.vendor << " at "
              << sameTitleVendorOrder.cost << "\n";

    std::cout << "\nQ12 acquisition report:\n";
    vendorAcq.printReport(std::cout);


    // ============================================================
    // Q13: Catalogue searches and save/load
    // ============================================================

    std::cout << "\n=== Q13: Catalogue searches and save/load ===\n";

    std::cout << "Author search: Robert C. Martin\n";
    const auto authorResults = catalog.searchByAuthor("Robert C. Martin");
    for (const Resource* r : authorResults) {
        std::cout << "  " << r->id() << " -> " << r->title() << "\n";
    }

    std::cout << "ISBN search: 978-0132350884\n";
    for (const Resource* r : catalog.searchByISBN("978-0132350884")) {
        std::cout << "  " << r->id() << " -> " << r->title() << "\n";
    }

    std::cout << "ISSN search: 0028-0836\n";
    for (const Resource* r : catalog.searchByISSN("0028-0836")) {
        std::cout << "  " << r->id() << " -> " << r->title() << "\n";
    }

    std::cout << "Publication years 2010-2020:\n";
    for (const Resource* r : catalog.searchByYearRange(2010, 2020)) {
        std::cout << "  " << r->id() << " -> "
                  << r->title() << " (" << r->year() << ")\n";
    }

    const std::string q13Path = "q13_demo_catalog.txt";
    catalog.save(q13Path);
    Catalog loadedCatalog = Catalog::load(q13Path);
    std::remove(q13Path.c_str());

    std::cout << "Saved catalogue and loaded it back from: "
              << q13Path << "\n";
    std::cout << "Loaded resources: " << loadedCatalog.size() << "\n";
    std::cout << "Loaded holdings for B001: "
              << loadedCatalog.holdings("B001") << " copies\n";
    std::cout << "Loaded E001 type: "
              << categoryName(loadedCatalog.get("E001").category()) << "\n";
    std::cout << "Loaded J001 type: "
              << categoryName(loadedCatalog.get("J001").category()) << "\n";
    std::cout << "Loaded M001 type: "
              << categoryName(loadedCatalog.get("M001").category()) << "\n";
    std::cout << "Loaded A001 type: "
              << categoryName(loadedCatalog.get("A001").category()) << "\n";
    std::cout << "Loaded T001 type: "
              << categoryName(loadedCatalog.get("T001").category()) << "\n";



    // ============================================================
    // Q14: Lending
    // ============================================================

    std::cout << "\n=== Q14: Lending ===\n";

    Catalog lendingCatalog;

    lendingCatalog.emplace<Book>(
        "LB14",
        "Library Lending Book",
        std::vector<std::string>{"Demo Author"},
        "ISBN-LB14",
        "Demo Publisher",
        2026,
        Money::of(100)
    );

    lendingCatalog.emplace<EBook>(
        "LE14",
        "Library Lending EBook",
        std::vector<std::string>{"Demo Author"},
        "ISBN-LE14",
        "Digital Publisher",
        2026,
        Money::of(50),
        "https://example.com/le14",
        EBookFormat::EPUB,
        false
    );

    lendingCatalog.addHoldings("LB14", 2);
    lendingCatalog.addHoldings("LE14", 2);

    LendingManager lending(lendingCatalog);

    std::cout << "Print copies of LB14: "
              << lendingCatalog.holdings("LB14") << " owned, "
              << lending.availableCopies("LB14") << " available\n";

    lending.borrowPrintCopy("LB14", "P001");
    lending.borrow("LB14", "P002");

    std::cout << "After P001 and P002 borrow LB14:\n";
    std::cout << "  Borrowed copies: "
              << lending.borrowedCopies("LB14") << "\n";
    std::cout << "  Available copies: "
              << lending.availableCopies("LB14") << "\n";

    try {
        lending.borrow("LB14", "P003");
        std::cout << "P003 borrowed unexpectedly.\n";
    } catch (const std::runtime_error& e) {
        std::cout << "P003 rejected as expected: " << e.what() << "\n";
    }

    lending.returnCopy("LB14", "P001");

    std::cout << "After P001 returns LB14:\n";
    std::cout << "  Borrowed copies: "
              << lending.borrowedCopies("LB14") << "\n";
    std::cout << "  Available copies: "
              << lending.availableCopies("LB14") << "\n";

    std::cout << "Electronic seats for LE14: "
              << lendingCatalog.holdings("LE14") << " licensed\n";

    lending.openElectronicSession("LE14", "P001");
    lending.openSession("LE14", "P002");

    std::cout << "After P001 and P002 open LE14 sessions:\n";
    std::cout << "  Active sessions: "
              << lending.activeSessions("LE14") << "\n";
    std::cout << "  P001 session open: "
              << (lending.hasOpenSession("LE14", "P001") ? "yes" : "no")
              << "\n";

    try {
        lending.openSession("LE14", "P003");
        std::cout << "P003 opened a session unexpectedly.\n";
    } catch (const std::runtime_error& e) {
        std::cout << "P003 session rejected as expected: "
                  << e.what() << "\n";
    }

    lending.closeSession("LE14", "P001");
    lending.closeSession("LE14", "P002");

    std::cout << "After closing both LE14 sessions:\n";
    std::cout << "  Active sessions: "
              << lending.activeSessions("LE14") << "\n";


    // ============================================================
    // Q15: Money currencies
    // ============================================================

    std::cout << "\n=== Q15: Money currencies ===\n";

    const Money inrAmount = Money::of(125, 50);
    const Money usdAmount = Money::of(20, 0, "USD");

    std::cout << "INR amount: " << inrAmount
              << " (currency: " << inrAmount.currency() << ")\n";
    std::cout << "USD amount: " << usdAmount
              << " (currency: " << usdAmount.currency() << ")\n";
    std::cout << "Same-currency INR addition: "
              << (Money::of(100, 0) + Money::of(25, 50))
              << " INR\n";

    try {
        const Money mixed = inrAmount + usdAmount;
        std::cout << "Mixed-currency addition succeeded unexpectedly: "
                  << mixed << "\n";
    } catch (const std::invalid_argument& e) {
        std::cout << "Mixed-currency addition rejected as expected: "
                  << e.what() << "\n";
    }

    try {
        const bool comparison = inrAmount < usdAmount;
        std::cout << "Mixed-currency comparison succeeded unexpectedly: "
                  << (comparison ? "true" : "false") << "\n";
    } catch (const std::invalid_argument& e) {
        std::cout << "Mixed-currency comparison rejected as expected: "
                  << e.what() << "\n";
    }

    std::cout << "\n=== Acquisition report ===\n";
    acq.printReport(std::cout);

    std::cout << "\n=== Budget ===\n";
    budget.print(std::cout);

    std::cout << "\n=== Holdings ===\n";

    for (const Resource* r : catalog.all()) {
        std::cout << "  " << r->id() << ": "
                  << catalog.holdings(r->id())
                  << (r->isDigital() ? " seats" : " copies")
                  << "\n";
    }

    return 0;
}