// Minimal self-contained test runner (no external framework needed).
// Keep standard assert expressions active even when the build defines NDEBUG.
#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <cstdio>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "bookmgmt/bookmgmt.h"
#include "bookmgmt/MT26009_Lending.h"

using namespace bookmgmt;

static int g_checks = 0;

template <typename ExceptionType, typename Function>
bool throwsExpected(Function&& function) {
    try {
        function();
    } catch (const ExceptionType&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

static void testJournal() {
    Journal j("J1", "Nature", "2049-3630", 12, "Springer",
              2026, Money::of(600));

    ++g_checks;
    assert(j.category() == ResourceCategory::Journal);
    ++g_checks;
    assert(j.issn() == "2049-3630");
    ++g_checks;
    assert(j.issuesPerYear() == 12);
    ++g_checks;
    assert(j.subscriptionYears() == 1);

    ++g_checks;
    assert(j.costFor(2) == Money::of(1200));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(j.costFor(0)); }));

    Journal twoYears("J2", "Science", "0036-8075", 52, "AAAS",
                     2026, Money::of(500), 2);

    ++g_checks;
    assert(twoYears.subscriptionYears() == 2);
    ++g_checks;
    assert(twoYears.costFor(3) == Money::of(3000));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Journal("J3", "Invalid", "0000-0000", 4, "P",
                2026, Money::of(100), 0)); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Journal("J4", "Invalid", "0000-0000", 4, "P",
                2026, Money::of(100), -1)); }));

    const Resource& r = j;
    ++g_checks;
    assert(r.category() == ResourceCategory::Journal);
    ++g_checks;
    assert(r.costFor(4) == Money::of(2400));

    std::ostringstream os;
    os << j;

    ++g_checks;
    assert(os.str().find("issn: 2049-3630") != std::string::npos);
    ++g_checks;
    assert(os.str().find("issues per year: 12") != std::string::npos);
    ++g_checks;
    assert(os.str().find("subscription years: 1") != std::string::npos);

    Catalog c;
    c.emplace<Journal>(
        "J5", "Journal of Testing", "1111-2222",
        4, "Publisher", 2025, Money::of(300), 2
    );

    ++g_checks;
    assert(c.byCategory(ResourceCategory::Journal).size() == 1);

    Budget b(Money::of(5000));
    b.setQuota(ResourceCategory::Journal, {5, Money::of(4000)});

    ++g_checks;
    assert(b.quotaFor(ResourceCategory::Journal).has_value());
}

static void testMagazine() {
    Magazine magazine(
        "M1", "Science Monthly", "1234-5678", 12, "Example Press",
        2026, Money::of(100), Money::of(2), 1);

    ++g_checks;
    assert(magazine.category() == ResourceCategory::Magazine);
    ++g_checks;
    assert(!magazine.isDigital());
    ++g_checks;
    assert(magazine.issn() == "1234-5678");
    ++g_checks;
    assert(magazine.issuesPerYear() == 12);
    ++g_checks;
    assert(magazine.subscriptionYears() == 1);
    ++g_checks;
    assert(magazine.postagePerIssue() == Money::of(2));

    // One copy costs 100 subscription + 12 issues x 2 postage = 124.
    ++g_checks;
    assert(magazine.costFor(1) == Money::of(124));
    ++g_checks;
    assert(magazine.costFor(2) == Money::of(248));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)magazine.costFor(0);
    }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)magazine.costFor(-1);
    }));

    Magazine twoYears(
        "M2", "Quarterly Review", "2345-6789", 4, "Review Press",
        2025, Money::of(50), Money::of(3), 2);
    // Per copy: 50 x 2 + 3 x 4 issues x 2 years = 124.
    ++g_checks;
    assert(twoYears.costFor(3) == Money::of(372));

    Magazine bulk(
        "M3", "Bulk Magazine", "3456-7890", 4, "Bulk Press",
        2025, Money::of(20), Money::of(1), 1);
    // 9 copies cost 216; 10 copies cost (200 + 40) x 90% = 216.
    ++g_checks;
    assert(bulk.costFor(9) == Money::of(216));
    ++g_checks;
    assert(bulk.costFor(10) == Money::of(216));

    Magazine boundary(
        "M4", "Bulk Boundary", "4567-8901", 1, "Boundary Press",
        2025, Money::of(100), Money::of(0), 1);
    ++g_checks;
    assert(boundary.costFor(9) == Money::of(900));
    ++g_checks;
    assert(boundary.costFor(10) == Money::of(900));

    // Alternate constructor signature keeps subscription years before postage.
    Magazine alternateOrder(
        "M-ALT", "Alternate Constructor", "5678-9016", 4, "Publisher",
        2026, Money::of(10), 2, Money::of(1));
    ++g_checks;
    assert(alternateOrder.subscriptionYears() == 2);
    ++g_checks;
    assert(alternateOrder.postagePerIssue() == Money::of(1));
    ++g_checks;
    assert(alternateOrder.costFor(1) == Money::of(28));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Magazine("M-NEG", "Invalid Magazine", "5678-9012",
                       12, "Publisher", 2026, Money::of(10),
                       Money::fromMinor(-1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Magazine("M-CURRENCY", "Invalid Magazine", "5678-9013",
                       12, "Publisher", 2026, Money::of(10, 0, "USD"),
                       Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Magazine("M-ISSUES", "Invalid Magazine", "5678-9014",
                       0, "Publisher", 2026, Money::of(10), Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Magazine("M-YEARS", "Invalid Magazine", "5678-9015",
                       12, "Publisher", 2026, Money::of(10), Money::of(1), 0);
    }));

    std::ostringstream details;
    details << magazine;
    ++g_checks;
    assert(details.str().find("postage per issue: 2.00") != std::string::npos);
    const Resource& resource = magazine;
    ++g_checks;
    assert(resource.costFor(1) == Money::of(124));

    Catalog catalog;
    catalog.emplace<Magazine>(
        "M-SAVE", "Persisted Magazine", "6789-0123", 6, "Catalog Press",
        2026, Money::of(30, 0, "USD"), Money::of(2, 0, "USD"), 2);
    catalog.addHoldings("M-SAVE", 7);
    catalog.emplace<Journal>(
        "J-SAVE", "Persisted Journal", "7890-1234", 12, "Catalog Press",
        2026, Money::of(25), 1);
    std::ostringstream saved;
    catalog.save(saved);
    ++g_checks;
    assert(saved.str().find("MAGAZINE") != std::string::npos);
    std::istringstream input(saved.str());
    Catalog loaded = Catalog::load(input);
    const auto* loadedMagazine =
        dynamic_cast<const Magazine*>(loaded.find("M-SAVE"));
    ++g_checks;
    assert(loadedMagazine != nullptr);
    ++g_checks;
    assert(loadedMagazine->postagePerIssue() == Money::of(2, 0, "USD"));
    ++g_checks;
    assert(loadedMagazine->unitPrice() == Money::of(30, 0, "USD"));
    ++g_checks;
    assert(loadedMagazine->costFor(2) == Money::of(168, 0, "USD"));
    ++g_checks;
    assert(loaded.holdings("M-SAVE") == 7);
    ++g_checks;
    assert(loaded.find("J-SAVE") != nullptr);
    ++g_checks;
    assert(dynamic_cast<const Magazine*>(loaded.find("J-SAVE")) == nullptr);

    // Vendor quotes replace the subscription unit price, but retain postage
    // and the discount on the combined cost.
    Catalog vendorCatalog;
    vendorCatalog.emplace<Magazine>(
        "VM", "Vendor Magazine", "8901-2345", 12, "Publisher",
        2026, Money::of(100), Money::of(2), 1);
    Budget vendorBudget(Money::of(10000));
    AcquisitionManager acquisitions(vendorCatalog, vendorBudget);
    acquisitions.addVendor("VM", "Cheaper Vendor", Money::of(80));
    ++g_checks;
    assert(acquisitions.quote("VM", 2) == Money::of(208));
    ++g_checks;
    assert(acquisitions.quote("VM", 10) == Money::of(936));

    // Extreme products must fail through checked Money arithmetic.
    Magazine overflowMagazine(
        "M-OVERFLOW", "Overflow Magazine", "9012-3456",
        std::numeric_limits<int>::max(), "Publisher", 2026,
        Money::of(0), Money::fromMinor(1), std::numeric_limits<int>::max());
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)overflowMagazine.costFor(std::numeric_limits<int>::max());
    }));
}

static void testMoney() {
    ++g_checks;
    assert(Money::of(12, 5).toString() == "12.05");
    ++g_checks;
    assert(Money::of(-3, 50).toString() == "-3.50");
    ++g_checks;
    assert(Money::fromMinor(7).toString() == "0.07");
    ++g_checks;
    assert(Money::of(10) + Money::of(0, 50) == Money::fromMinor(1050));
    ++g_checks;
    assert(Money::of(3) * 4 == Money::of(12));
    ++g_checks;
    assert(Money::of(1) < Money::of(2));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(1, 100)); }));
}

static void testResourcesAndCost() {
    Book b("B1", "T", {"A", "B", "C"}, "isbn", "P", 2020, Money::of(100));

    ++g_checks;
    assert(b.category() == ResourceCategory::Book);
    ++g_checks;
    assert(!b.isDigital());

    // Paperback keeps the listed unit price.
    ++g_checks;
    assert(b.costFor(3) == Money::of(300));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(b.costFor(0)); }));
    ++g_checks;
    assert(joinAuthors(b.authors()) == "A, B and C");

    // Q4: hardcover costs 20% more than the listed price.
    Book hardcover(
        "B2",
        "Hardcover Example",
        std::vector<std::string>{"Author"},
        "isbn-2",
        "Publisher",
        2026,
        Money::of(100),
        1,
        Binding::Hardcover
    );

    ++g_checks;
    assert(hardcover.binding() == Binding::Hardcover);
    ++g_checks;
    assert(hardcover.costFor(1) == Money::of(120));
    ++g_checks;
    assert(hardcover.costFor(5) == Money::of(600));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(hardcover.costFor(0)); }));

    // A paperback book should not receive the hardcover surcharge.
    Book paperback(
        "B3",
        "Paperback Example",
        std::vector<std::string>{"Author"},
        "isbn-3",
        "Publisher",
        2026,
        Money::of(100),
        1,
        Binding::Paperback
    );

    ++g_checks;
    assert(paperback.binding() == Binding::Paperback);
    ++g_checks;
    assert(paperback.costFor(1) == Money::of(100));
    ++g_checks;
    assert(paperback.costFor(5) == Money::of(500));

    // The listed unit price itself remains unchanged.
    ++g_checks;
    assert(hardcover.unitPrice() == Money::of(100));
    ++g_checks;
    assert(paperback.unitPrice() == Money::of(100));

    // Q4 must also work through the Resource interface.
    const Resource& hardcoverResource = hardcover;
    ++g_checks;
    assert(hardcoverResource.costFor(2) == Money::of(240));

    ElectronicResource e("R1", "DB", "P", 2026, Money::of(10), "url",
                          LicenseModel::AnnualSubscription, Money::of(100));

    ++g_checks;
    assert(e.isDigital());
    ++g_checks;
    assert(e.costFor(5) == Money::of(150));
    ++g_checks;
    assert(e.category() == ResourceCategory::ElectronicResource);

    // Polymorphism through a base-class reference
    const Resource& r = e;
    ++g_checks;
    assert(r.costFor(1) == Money::of(110));

    std::ostringstream os;
    os << r;
    ++g_checks;
    assert(os.str().find("platform fee: 100.00") != std::string::npos);

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Book("", "T", {}, "", "", 2000, Money::of(1))); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Book("B", "T", {}, "", "", 2000, Money::fromMinor(-1))); }));
}

static void testCatalog() {
    Catalog c;

    c.emplace<Book>(
        "B1",
        "Clean Code",
        std::vector<std::string>{"M"},
        "i",
        "P",
        2008,
        Money::of(1)
    );

    c.emplace<Book>(
        "B2",
        "Clean Architecture",
        std::vector<std::string>{"M"},
        "i",
        "P",
        2017,
        Money::of(1)
    );

    c.emplace<ElectronicResource>(
        "R1",
        "ACM Digital Library",
        "ACM",
        2026,
        Money::of(1),
        "url"
    );

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)c.add(std::unique_ptr<Resource>{});
    }));

    ++g_checks;
    assert(c.size() == 3);
    ++g_checks;
    assert(c.contains("B1"));
    ++g_checks;
    assert(c.find("nope") == nullptr);
    ++g_checks;
    assert(throwsExpected<NotFoundError>([&]() { (void)(c.get("nope")); }));

    ++g_checks;
    assert(throwsExpected<DuplicateIdError>([&]() { (void)(c.emplace<Book>(
            "B1",
            "dup",
            std::vector<std::string>{},
            "ISBN-DUP",
            "",
            1,
            Money::of(1)
        )); }));

    ++g_checks;
    assert(c.searchTitle("clean").size() == 2);
    ++g_checks;
    assert(c.byCategory(ResourceCategory::ElectronicResource).size() == 1);
    ++g_checks;
    assert(c.where([](const Resource& r) { return r.isDigital(); }).size() == 1);

    ++g_checks;
    assert(c.holdings("B1") == 0);

    c.addHoldings("B1", 3);

    ++g_checks;
    assert(c.holdings("B1") == 3);
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(c.addHoldings("B1", -5)); }));

    c.remove("R1");

    ++g_checks;
    assert(c.size() == 2);
    ++g_checks;
    assert(throwsExpected<NotFoundError>([&]() { (void)(c.remove("R1")); }));
}

static void testBudget() {
    Budget b(Money::of(1000));

    b.setQuota(
        ResourceCategory::Book,
        {5, Money::of(400)}
    );

    ++g_checks;
    assert(b.check(
        ResourceCategory::Book,
        2,
        Money::of(200)
    ).empty());

    ++g_checks;
    assert(!b.check(
        ResourceCategory::Book,
        6,
        Money::of(10)
    ).empty());   // units

    ++g_checks;
    assert(!b.check(
        ResourceCategory::Book,
        1,
        Money::of(401)
    ).empty());  // spend

    ++g_checks;
    assert(!b.check(
        ResourceCategory::ElectronicResource,
        1,
        Money::of(1001)
    ).empty());  // overall

    ++g_checks;
    assert(b.check(
        ResourceCategory::ElectronicResource,
        1,
        Money::of(900)
    ).empty());  // no quota

    b.commit(
        ResourceCategory::Book,
        4,
        Money::of(300)
    );

    ++g_checks;
    assert(b.spent() == Money::of(300));
    ++g_checks;
    assert(*b.unitsRemaining(ResourceCategory::Book) == 1);
    ++g_checks;
    assert(*b.spendRemaining(ResourceCategory::Book) == Money::of(100));
    ++g_checks;
    assert(!b.unitsRemaining(ResourceCategory::ElectronicResource).has_value());

    ++g_checks;
    assert(throwsExpected<QuotaExceededError>([&]() { (void)(b.commit(ResourceCategory::Book, 2, Money::of(10))); }));

    ++g_checks;
    assert(throwsExpected<BudgetExceededError>([&]() { (void)(b.commit(ResourceCategory::ElectronicResource, 1, Money::of(800))); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(b.commit(ResourceCategory::ElectronicResource, 0, Money::of(1))); }));

    ++g_checks;
    assert(b.spent() == Money::of(300));  // failed commits changed nothing
}

static void testAcquisition() {
    Catalog c;

    c.emplace<Book>(
        "B1",
        "Book",
        std::vector<std::string>{"A"},
        "i",
        "P",
        2020,
        Money::of(100)
    );

    c.emplace<ElectronicResource>(
        "R1",
        "DB",
        "P",
        2026,
        Money::of(10),
        "url",
        LicenseModel::AnnualSubscription,
        Money::of(50)
    );

    Budget b(Money::of(500));
    b.setQuota(ResourceCategory::Book, {3, Money::of(1000)});

    AcquisitionManager acq(c, b);

    ++g_checks;
    assert(acq.quote("R1", 5) == Money::of(100));

    std::string why;

    ++g_checks;
    assert(acq.canPurchase("B1", 3, &why) && why.empty());
    ++g_checks;
    assert(!acq.canPurchase("B1", 4, &why) && !why.empty());
    ++g_checks;
    assert(!acq.canPurchase("nope", 1, &why));

    const auto& rec = acq.purchase("B1", 2);

    ++g_checks;
    assert(rec.approved &&
          rec.cost == Money::of(200) &&
          rec.orderNo == 1);

    ++g_checks;
    assert(c.holdings("B1") == 2);

    ++g_checks;
    assert(throwsExpected<QuotaExceededError>([&]() { (void)(acq.purchase("B1", 2)); }));

    ++g_checks;
    assert(throwsExpected<NotFoundError>([&]() { (void)(acq.purchase("nope", 1)); }));

    ++g_checks;
    assert(acq.history().size() == 1);;  // exceptions don't record

    auto res = acq.processBatch({
        {"R1", 10},
        {"R1", 100},
        {"B1", 1},
        {"zzz", 1},
        {"B1", 0}
    });

    ++g_checks;
    assert(res.size() == 5);
    ++g_checks;
    assert(res[0].approved && res[0].cost == Money::of(150));
    ++g_checks;
    assert(!res[1].approved);;  // 1050 > remaining 150
    ++g_checks;
    assert(res[2].approved);
    ++g_checks;
    assert(!res[3].approved &&
          res[3].reason.find("not found") != std::string::npos);
    ++g_checks;
    assert(!res[4].approved);

    ++g_checks;
    assert(acq.totalSpent() == Money::of(450));
    ++g_checks;
    assert(b.spent() == acq.totalSpent());
    ++g_checks;
    assert(c.holdings("R1") == 10 && c.holdings("B1") == 3);
    ++g_checks;
    assert(acq.history().size() == 6);
}

static void testTitleQuota() {
    Catalog c;

    c.emplace<Book>("B1", "Algorithms", std::vector<std::string>{"A"},
                    "ISBN1", "Pub", 2020, Money::of(100));

    // Different resource ID, but the same title.
    c.emplace<Book>("B2", "Algorithms", std::vector<std::string>{"B"},
                    "ISBN2", "Pub", 2021, Money::of(100));

    c.emplace<Book>("B3", "Machine Learning", std::vector<std::string>{"C"},
                    "ISBN3", "Pub", 2022, Money::of(100));

    c.emplace<Book>("B4", "Computer Networks", std::vector<std::string>{"D"},
                    "ISBN4", "Pub", 2023, Money::of(100));

    c.emplace<ElectronicResource>("R1", "Algorithms", "Vendor", 2026,
                                  Money::of(50), "https://example.com");

    Budget b(Money::of(5000));
    b.setQuota(ResourceCategory::Book, {20, Money::of(3000), 2});
    b.setQuota(ResourceCategory::ElectronicResource, {20, Money::of(2000), 1});

    AcquisitionManager acq(c, b);

    ++g_checks;
    assert(b.titlesRemaining(ResourceCategory::Book) == 2);

    std::string why;
    ++g_checks;
    assert(acq.canPurchase("B1", 1, &why) && why.empty());

    acq.purchase("B1", 1);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.size() == 1);
    ++g_checks;
    assert(b.titlesRemaining(ResourceCategory::Book) == 1);

    // B2 has a different ID but the same title, so it must NOT consume
    // another title slot.
    acq.purchase("B2", 1);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.size() == 1);

    // B3 introduces the second distinct title.
    acq.purchase("B3", 1);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.size() == 2);
    ++g_checks;
    assert(b.titlesRemaining(ResourceCategory::Book) == 0);

    // B4 would introduce a third title, so it must be rejected.
    ++g_checks;
    assert(!acq.canPurchase("B4", 1, &why));
    ++g_checks;
    assert(why.find("title quota exceeded") != std::string::npos);

    // Rejected purchase must not change title usage.
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.size() == 2);

    // Title limits are independent for each category.
    ++g_checks;
    assert(acq.canPurchase("R1", 1, &why) && why.empty());
    acq.purchase("R1", 1);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::ElectronicResource).titles.size() == 1);
}

static void testEBook() {
    EBook ebook(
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
        Money::of(100)
    );

    // EBook has its own category.
    ++g_checks;
    assert(ebook.category() == ResourceCategory::EBook);

    // EBook is still an electronic resource, so it is digital.
    ++g_checks;
    assert(ebook.isDigital());

    // EBook-specific fields.
    ++g_checks;
    assert(ebook.authors().size() == 1);
    ++g_checks;
    assert(ebook.authors()[0] == "Scott Meyers");
    ++g_checks;
    assert(ebook.isbn() == "978-1491903995");
    ++g_checks;
    assert(ebook.format() == EBookFormat::EPUB);
    ++g_checks;
    assert(ebook.drmProtected());

    // Pricing is inherited from ElectronicResource:
    // platform fee + price per seat × number of seats.
    ++g_checks;
    assert(ebook.costFor(4) == Money::of(300));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(ebook.costFor(0)); }));

    // Check the format names.
    ++g_checks;
    assert(formatName(EBookFormat::PDF) == std::string("PDF"));
    ++g_checks;
    assert(formatName(EBookFormat::EPUB) == std::string("EPUB"));
    ++g_checks;
    assert(formatName(EBookFormat::HTML) == std::string("HTML"));

    // Check polymorphism through the base Resource interface.
    const Resource& resource = ebook;

    ++g_checks;
    assert(resource.category() == ResourceCategory::EBook);
    ++g_checks;
    assert(resource.costFor(2) == Money::of(200));

    // EBook details should contain inherited electronic-resource fields
    // followed by the EBook-specific fields.
    std::ostringstream os;
    os << ebook;

    const std::string details = os.str();

    ++g_checks;
    assert(details.find("EBook E001") != std::string::npos);
    ++g_checks;
    assert(details.find("access url: https://example.com/ebook") != std::string::npos);
    ++g_checks;
    assert(details.find("license: Annual subscription") != std::string::npos);
    ++g_checks;
    assert(details.find("platform fee: 100.00") != std::string::npos);
    ++g_checks;
    assert(details.find("authors: Scott Meyers") != std::string::npos);
    ++g_checks;
    assert(details.find("isbn: 978-1491903995") != std::string::npos);
    ++g_checks;
    assert(details.find("file format: EPUB") != std::string::npos);
    ++g_checks;
    assert(details.find("drm protected: yes") != std::string::npos);

    // EBook can be stored and found in the catalog.
    Catalog catalog;

    catalog.emplace<EBook>(
        "E002",
        "Clean Architecture",
        std::vector<std::string>{"Robert C. Martin"},
        "978-0134494166",
        "Pearson",
        2017,
        Money::of(40),
        "https://example.com/clean-architecture",
        EBookFormat::PDF,
        false
    );

    ++g_checks;
    assert(catalog.contains("E002"));
    ++g_checks;
    assert(catalog.byCategory(ResourceCategory::EBook).size() == 1);

    // EBook can have a quota separate from ElectronicResource.
    Budget budget(Money::of(5000));

    budget.setQuota(
        ResourceCategory::EBook,
        {10, Money::of(3000)}
    );

    ++g_checks;
    assert(budget.quotaFor(ResourceCategory::EBook).has_value());
}

static void testAudioBookAndThesis() {
    // AudioBook is a digital resource, so it reuses the
    // ElectronicResource pricing and licensing behavior.
    AudioBook audioBook(
        "A001",
        "The Pragmatic Programmer",
        "David Thomas",
        600,
        "Addison-Wesley",
        2019,
        Money::of(40),
        "https://example.com/audiobook",
        LicenseModel::AnnualSubscription,
        Money::of(100)
    );

    ++g_checks;
    assert(audioBook.category() == ResourceCategory::AudioBook);
    ++g_checks;
    assert(audioBook.isDigital());
    ++g_checks;
    assert(audioBook.narrator() == "David Thomas");
    ++g_checks;
    assert(audioBook.durationMinutes() == 600);

    // Inherited ElectronicResource pricing:
    // platform fee + price per seat × number of seats.
    ++g_checks;
    assert(audioBook.costFor(3) == Money::of(220));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(audioBook.costFor(0)); }));

    // Check the details printed by AudioBook.
    std::ostringstream audioDetails;
    audioDetails << audioBook;

    const std::string audioText = audioDetails.str();

    ++g_checks;
    assert(audioText.find("AudioBook A001") != std::string::npos);
    ++g_checks;
    assert(audioText.find("access url: https://example.com/audiobook")
          != std::string::npos);
    ++g_checks;
    assert(audioText.find("platform fee: 100.00") != std::string::npos);
    ++g_checks;
    assert(audioText.find("narrator: David Thomas") != std::string::npos);
    ++g_checks;
    assert(audioText.find("duration (minutes): 600") != std::string::npos);

    // Check polymorphic behavior through Resource.
    const Resource& audioResource = audioBook;

    ++g_checks;
    assert(audioResource.category() == ResourceCategory::AudioBook);
    ++g_checks;
    assert(audioResource.isDigital());
    ++g_checks;
    assert(audioResource.costFor(2) == Money::of(180));

    // Thesis derives directly from Resource and can be free of cost.
    Thesis thesis(
        "T001",
        "Efficient Algorithms for Large Graphs",
        "IIIT Delhi",
        "M.Tech",
        "Dr. Anuj Grover",
        "IIIT Delhi",
        2026
    );

    ++g_checks;
    assert(thesis.category() == ResourceCategory::Thesis);
    ++g_checks;
    assert(!thesis.isDigital());
    ++g_checks;
    assert(thesis.university() == "IIIT Delhi");
    ++g_checks;
    assert(thesis.degree() == "M.Tech");
    ++g_checks;
    assert(thesis.supervisor() == "Dr. Anuj Grover");

    // Default thesis price is zero.
    ++g_checks;
    assert(thesis.unitPrice() == Money::of(0));
    ++g_checks;
    assert(thesis.costFor(3) == Money::of(0));

    // A thesis can also be given a non-zero price when needed.
    Thesis pricedThesis(
        "T002",
        "Machine Learning Applications",
        "JSS Academy",
        "M.Tech",
        "Dr. Sharma",
        "JSS Academy",
        2026,
        Money::of(150)
    );

    ++g_checks;
    assert(pricedThesis.unitPrice() == Money::of(150));
    ++g_checks;
    assert(pricedThesis.costFor(2) == Money::of(300));

    // Check the thesis-specific details.
    std::ostringstream thesisDetails;
    thesisDetails << thesis;

    const std::string thesisText = thesisDetails.str();

    ++g_checks;
    assert(thesisText.find("Thesis T001") != std::string::npos);
    ++g_checks;
    assert(thesisText.find("university: IIIT Delhi") != std::string::npos);
    ++g_checks;
    assert(thesisText.find("degree: M.Tech") != std::string::npos);
    ++g_checks;
    assert(thesisText.find("supervisor: Dr. Anuj Grover") != std::string::npos);

    // Verify both new types work inside the Catalog.
    Catalog catalog;

    catalog.emplace<AudioBook>(
        "A002",
        "C++ Audio Guide",
        "John Smith",
        240,
        "Publisher",
        2026,
        Money::of(25),
        "https://example.com/cpp-audio"
    );

    catalog.emplace<Thesis>(
        "T003",
        "Database Research",
        "IIIT Delhi",
        "M.Tech",
        "Dr. Rao",
        "IIIT Delhi",
        2026
    );

    ++g_checks;
    assert(catalog.contains("A002"));
    ++g_checks;
    assert(catalog.contains("T003"));
    ++g_checks;
    assert(catalog.byCategory(ResourceCategory::AudioBook).size() == 1);
    ++g_checks;
    assert(catalog.byCategory(ResourceCategory::Thesis).size() == 1);

    // Both new categories can have independent quotas.
    Budget budget(Money::of(5000));

    budget.setQuota(
        ResourceCategory::AudioBook,
        {10, Money::of(2000)}
    );

    budget.setQuota(
        ResourceCategory::Thesis,
        {5, Money::of(1000)}
    );

    ++g_checks;
    assert(budget.quotaFor(ResourceCategory::AudioBook).has_value());
    ++g_checks;
    assert(budget.quotaFor(ResourceCategory::Thesis).has_value());
}

static void testBulkDiscounts() {
    // Fewer than 10 print copies should receive no bulk discount.
    Book paperback(
        "B10",
        "Bulk Paperback",
        std::vector<std::string>{"Author"},
        "ISBN-10",
        "Publisher",
        2026,
        Money::of(100),
        1,
        Binding::Paperback
    );

    ++g_checks;
    assert(paperback.costFor(9) == Money::of(900));

    // 10 paperback copies receive 10% off.
    ++g_checks;
    assert(paperback.costFor(10) == Money::of(900));

    // Hardcover surcharge is applied before the bulk discount.
    Book hardcover(
        "B11",
        "Bulk Hardcover",
        std::vector<std::string>{"Author"},
        "ISBN-11",
        "Publisher",
        2026,
        Money::of(100),
        1,
        Binding::Hardcover
    );

    // 10 × 100 = 1000
    // +20% hardcover = 1200
    // -10% bulk discount = 1080
    ++g_checks;
    assert(hardcover.costFor(10) == Money::of(1080));

    ++g_checks;
    assert(hardcover.costFor(11) == Money::of(1188));

    // Journal is also a print item and should receive the same bulk discount.
    Journal journal(
        "J10",
        "Bulk Journal",
        "1111-2222",
        12,
        "Publisher",
        2026,
        Money::of(100),
        2
    );

    // 9 × 100 × 2 = 1800, no discount.
    ++g_checks;
    assert(journal.costFor(9) == Money::of(1800));

    // 10 × 100 × 2 = 2000, then 10% off = 1800.
    ++g_checks;
    assert(journal.costFor(10) == Money::of(1800));

    // Exactly 50 electronic seats receive normal pricing.
    ElectronicResource electronic(
        "R10",
        "Bulk Database",
        "Publisher",
        2026,
        Money::of(50),
        "https://example.com",
        LicenseModel::AnnualSubscription,
        Money::of(100)
    );

    ++g_checks;
    assert(electronic.costFor(50) == Money::of(2600));

    // Seat 51 is the first discounted seat.
    ++g_checks;
    assert(electronic.costFor(51) == Money::of(2625));

    // Seats 51-60 receive half-price.
    ++g_checks;
    assert(electronic.costFor(60) == Money::of(2850));

    // EBook inherits the electronic bulk pricing.
    EBook ebook(
        "E10",
        "Bulk EBook",
        std::vector<std::string>{"Author"},
        "ISBN-E10",
        "Publisher",
        2026,
        Money::of(50),
        "https://example.com/ebook",
        EBookFormat::PDF,
        false,
        LicenseModel::AnnualSubscription,
        Money::of(100)
    );

    ++g_checks;
    assert(ebook.costFor(50) == Money::of(2600));
    ++g_checks;
    assert(ebook.costFor(60) == Money::of(2850));

    // AudioBook also inherits the same electronic pricing.
    AudioBook audioBook(
        "A10",
        "Bulk AudioBook",
        "Narrator",
        300,
        "Publisher",
        2026,
        Money::of(50),
        "https://example.com/audio",
        LicenseModel::AnnualSubscription,
        Money::of(100)
    );

    ++g_checks;
    assert(audioBook.costFor(50) == Money::of(2600));
    ++g_checks;
    assert(audioBook.costFor(60) == Money::of(2850));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(paperback.costFor(0)); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(electronic.costFor(0)); }));
}
static void testTaxes() {
    Catalog catalog;

    // Print resource: simple paperback book at 1000.00.
    catalog.emplace<Book>(
        "BT1",
        "Taxed Print Book",
        std::vector<std::string>{"Author"},
        "ISBN-T1",
        "Publisher",
        2026,
        Money::of(1000),
        1,
        Binding::Paperback
    );

    // Electronic resource: 100.00 per seat + 200.00 platform fee.
    catalog.emplace<EBook>(
        "ET1",
        "Taxed EBook",
        std::vector<std::string>{"Author"},
        "ISBN-ET1",
        "Publisher",
        2026,
        Money::of(100),
        "https://example.com/taxed-ebook",
        EBookFormat::PDF,
        false,
        LicenseModel::AnnualSubscription,
        Money::of(200)
    );

    Budget budget(Money::of(5000));

    budget.setQuota(
        ResourceCategory::Book,
        {3, Money::of(3000)}
    );

    budget.setQuota(
        ResourceCategory::EBook,
        {5, Money::of(3000)}
    );

    AcquisitionManager acq(catalog, budget);

    // Tax is 0% by default, preserving earlier behavior.
    ++g_checks;
    assert(acq.taxRates().printPercent == 0);
    ++g_checks;
    assert(acq.taxRates().electronicPercent == 0);

    ++g_checks;
    assert(acq.quote("BT1", 1) == Money::of(1000));
    ++g_checks;
    assert(acq.quote("ET1", 2) == Money::of(400));

    // Configure separate tax rates.
    acq.setTaxRates({5, 10});

    ++g_checks;
    assert(acq.taxRates().printPercent == 5);
    ++g_checks;
    assert(acq.taxRates().electronicPercent == 10);

    // Print item:
    // pre-tax = 1000
    // tax = 5% = 50
    // post-tax = 1050
    std::string reason;

    ++g_checks;
    assert(acq.canPurchase("BT1", 1, &reason));
    ++g_checks;
    assert(reason.empty());

    const auto& printRecord = acq.purchase("BT1", 1);

    ++g_checks;
    assert(printRecord.approved);
    ++g_checks;
    assert(printRecord.preTaxCost == Money::of(1000));
    ++g_checks;
    assert(printRecord.tax == Money::of(50));
    ++g_checks;
    assert(printRecord.cost == Money::of(1050));

    ++g_checks;
    assert(budget.spent() == Money::of(1050));
    ++g_checks;
    assert(catalog.holdings("BT1") == 1);

    // Electronic item:
    // pre-tax = platform fee 200 + 2 × 100 = 400
    // tax = 10% = 40
    // post-tax = 440
    const auto& ebookRecord = acq.purchase("ET1", 2);

    ++g_checks;
    assert(ebookRecord.approved);
    ++g_checks;
    assert(ebookRecord.preTaxCost == Money::of(400));
    ++g_checks;
    assert(ebookRecord.tax == Money::of(40));
    ++g_checks;
    assert(ebookRecord.cost == Money::of(440));

    ++g_checks;
    assert(budget.spent() == Money::of(1490));
    ++g_checks;
    assert(catalog.holdings("ET1") == 2);

    // Q6: quota checking must use the post-tax amount.
    Catalog limitedCatalog;

    limitedCatalog.emplace<Book>(
        "BT2",
        "Quota Tax Book",
        std::vector<std::string>{"Author"},
        "ISBN-T2",
        "Publisher",
        2026,
        Money::of(1000),
        1,
        Binding::Paperback
    );

    Budget limitedBudget(Money::of(2000));

    // Pre-tax cost is 1000, but with 5% tax the actual cost is 1050.
    // This quota deliberately allows 1000 but not 1050.
    limitedBudget.setQuota(
        ResourceCategory::Book,
        {2, Money::of(1049)}
    );

    AcquisitionManager limitedAcq(limitedCatalog, limitedBudget);
    limitedAcq.setTaxRates({5, 10});

    ++g_checks;
    assert(!limitedAcq.canPurchase("BT2", 1, &reason));
    ++g_checks;
    assert(!reason.empty());

    ++g_checks;
    assert(throwsExpected<QuotaExceededError>([&]() { (void)(limitedAcq.purchase("BT2", 1)); }));

    ++g_checks;
    assert(limitedBudget.spent() == Money::of(0));
    ++g_checks;
    assert(limitedCatalog.holdings("BT2") == 0);

    // Negative tax rates should not be accepted.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(limitedAcq.setTaxRates({-1, 10})); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(limitedAcq.setTaxRates({5, -1})); }));

    // Report must expose pre-tax amount, tax and final total.
    std::ostringstream report;
    acq.printReport(report);

    const std::string reportText = report.str();

    ++g_checks;
    assert(reportText.find("pre-tax") != std::string::npos);
    ++g_checks;
    assert(reportText.find("tax") != std::string::npos);
    ++g_checks;
    assert(reportText.find("total") != std::string::npos);
    ++g_checks;
    assert(reportText.find("1000.00") != std::string::npos);
    ++g_checks;
    assert(reportText.find("50.00") != std::string::npos);
    ++g_checks;
    assert(reportText.find("1050.00") != std::string::npos);
    ++g_checks;
    assert(reportText.find("400.00") != std::string::npos);
    ++g_checks;
    assert(reportText.find("40.00") != std::string::npos);
    ++g_checks;
    assert(reportText.find("440.00") != std::string::npos);

    // totalSpent() must represent the final amount actually charged.
    ++g_checks;
    assert(acq.totalSpent() == Money::of(1490));
}

static void testCancellation() {
    Catalog c;

    c.emplace<Book>(
        "B1",
        "Clean Code",
        std::vector<std::string>{"Robert C. Martin"},
        "ISBN-1",
        "Prentice Hall",
        2008,
        Money::of(100)
    );

    c.emplace<Book>(
        "B2",
        "Design Patterns",
        std::vector<std::string>{"Erich Gamma"},
        "ISBN-2",
        "Addison-Wesley",
        1994,
        Money::of(200)
    );

    Budget b(Money::of(1000));

    // At most 10 Book units, 900.00 spend and 2 different titles.
    b.setQuota(
        ResourceCategory::Book,
        {10, Money::of(900), 2}
    );

    AcquisitionManager acq(c, b);

    // ------------------------------------------------------------
    // Two purchases of the SAME title.
    // ------------------------------------------------------------

    const auto& order1 = acq.purchase("B1", 2);
    ++g_checks;
    assert(order1.orderNo == 1);
    ++g_checks;
    assert(order1.approved);
    ++g_checks;
    assert(!order1.isCancellation);
    ++g_checks;
    assert(order1.cost == Money::of(200));

    const auto& order2 = acq.purchase("B1", 1);
    ++g_checks;
    assert(order2.orderNo == 2);
    ++g_checks;
    assert(order2.approved);
    ++g_checks;
    assert(order2.cost == Money::of(100));

    // Another title.
    const auto& order3 = acq.purchase("B2", 1);
    ++g_checks;
    assert(order3.orderNo == 3);
    ++g_checks;
    assert(order3.cost == Money::of(200));

    // Current state:
    // B1 = 3 copies
    // B2 = 1 copy
    // Book units = 4
    // Book spend = 500
    // different titles = 2
    ++g_checks;
    assert(c.holdings("B1") == 3);
    ++g_checks;
    assert(c.holdings("B2") == 1);
    ++g_checks;
    assert(b.spent() == Money::of(500));
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).units == 4);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.size() == 2);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titleCounts.at("Clean Code") == 2);

    // ------------------------------------------------------------
    // Cancel the first order.
    // ------------------------------------------------------------

    const auto& cancellation1 = acq.cancel(1);

    ++g_checks;
    assert(cancellation1.isCancellation);
    ++g_checks;
    assert(cancellation1.relatedOrderNo == 1);
    ++g_checks;
    assert(cancellation1.resourceId == "B1");
    ++g_checks;
    assert(cancellation1.title == "Clean Code");
    ++g_checks;
    assert(cancellation1.quantity == 2);
    ++g_checks;
    assert(cancellation1.cost == Money::of(200));
    ++g_checks;
    assert(cancellation1.approved);

    // Holdings reduced.
    ++g_checks;
    assert(c.holdings("B1") == 1);

    // A cancelled order cannot be cancelled twice. Failed repeat attempts
    // must not refund the budget a second time or corrupt title accounting.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)acq.cancel(1); }));
    ++g_checks;
    assert(c.holdings("B1") == 1);
    ++g_checks;
    assert(b.spent() == Money::of(300));
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titleCounts.at("Clean Code") == 1);

    // Budget and quota usage refunded.
    ++g_checks;
    assert(b.spent() == Money::of(300));
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).units == 2);

    // The title must STILL count because order #2 bought the
    // same title and has not been cancelled.
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.size() == 2);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titleCounts.at("Clean Code") == 1);

    // ------------------------------------------------------------
    // The ORIGINAL order remains unchanged in history.
    // ------------------------------------------------------------

    ++g_checks;
    assert(acq.history().size() == 4);

    ++g_checks;
    assert(acq.history()[0].orderNo == 1);
    ++g_checks;
    assert(acq.history()[0].approved);
    ++g_checks;
    assert(!acq.history()[0].isCancellation);
    ++g_checks;
    assert(acq.history()[0].quantity == 2);
    ++g_checks;
    assert(acq.history()[0].cost == Money::of(200));

    // Cancellation is a separate record.
    ++g_checks;
    assert(acq.history()[3].isCancellation);
    ++g_checks;
    assert(acq.history()[3].relatedOrderNo == 1);

    // Net amount spent is reduced by the refund.
    ++g_checks;
    assert(acq.totalSpent() == Money::of(300));
    ++g_checks;
    assert(acq.totalSpent() == b.spent());

    // ------------------------------------------------------------
    // Cancel the remaining Clean Code purchase.
    // ------------------------------------------------------------

    const auto& cancellation2 = acq.cancel(2);

    ++g_checks;
    assert(cancellation2.isCancellation);
    ++g_checks;
    assert(cancellation2.relatedOrderNo == 2);
    ++g_checks;
    assert(c.holdings("B1") == 0);

    // Only B2 remains active.
    ++g_checks;
    assert(b.spent() == Money::of(200));
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).units == 1);

    // Clean Code is no longer an active purchased title.
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.count("Clean Code") == 0);
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titleCounts.count("Clean Code") == 0);

    // Design Patterns is still active.
    ++g_checks;
    assert(b.usageFor(ResourceCategory::Book).titles.count("Design Patterns") == 1);

    // ------------------------------------------------------------
    // Cancelling the same order twice must fail.
    // ------------------------------------------------------------

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.cancel(2)); }));

    // ------------------------------------------------------------
    // Create a rejected history entry and verify it cannot
    // be cancelled.
    // ------------------------------------------------------------

    auto rejected = acq.processBatch({
        {"B2", 10}
    });

    ++g_checks;
    assert(rejected.size() == 1);
    ++g_checks;
    assert(!rejected[0].approved);
    ++g_checks;
    assert(!rejected[0].isCancellation);

    const int rejectedOrderNo = rejected[0].orderNo;

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.cancel(rejectedOrderNo)); }));

    // ------------------------------------------------------------
    // Unknown order number must fail.
    // ------------------------------------------------------------

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.cancel(9999)); }));

    // Final history:
    // #1 purchase
    // #2 purchase
    // #3 purchase
    // #4 cancellation of #1
    // #5 cancellation of #2
    // #6 rejected batch request
    ++g_checks;
    assert(acq.history().size() == 6);

    // Net total is still equal to the active budget spending.
    ++g_checks;
    assert(acq.totalSpent() == Money::of(200));
    ++g_checks;
    assert(acq.totalSpent() == b.spent());
}

static void testDepartmentBudgets() {
    Catalog c;

    c.emplace<Book>(
        "B1",
        "Clean Code",
        std::vector<std::string>{"Robert C. Martin"},
        "ISBN-1",
        "Prentice Hall",
        2008,
        Money::of(100)
    );

    c.emplace<Book>(
        "B2",
        "Design Patterns",
        std::vector<std::string>{"Erich Gamma"},
        "ISBN-2",
        "Addison-Wesley",
        1994,
        Money::of(200)
    );

    // Original/default budget remains independent from departments.
    Budget defaultBudget(Money::of(1000));
    defaultBudget.setQuota(
        ResourceCategory::Book,
        {10, Money::of(1000), 5}
    );

    AcquisitionManager acq(c, defaultBudget);

    // ------------------------------------------------------------
    // Create two independent department budgets.
    // ------------------------------------------------------------

    Budget csBudget(Money::of(500));
    csBudget.setQuota(
        ResourceCategory::Book,
        {3, Money::of(250), 2}
    );

    Budget physicsBudget(Money::of(300));
    physicsBudget.setQuota(
        ResourceCategory::Book,
        {5, Money::of(300), 2}
    );

    acq.setDepartmentBudget(
        "Computer Science",
        std::move(csBudget)
    );

    acq.setDepartmentBudget(
        "Physics",
        std::move(physicsBudget)
    );

    // ------------------------------------------------------------
    // Department-specific canPurchase().
    // ------------------------------------------------------------

    std::string reason;

    ++g_checks;
    assert(acq.canPurchase(
            "Computer Science",
            "B1",
            2,
            &reason
        ));

    ++g_checks;
    assert(reason.empty());

    ++g_checks;
    assert(acq.canPurchase(
            "Physics",
            "B1",
            2,
            &reason
        ));

    ++g_checks;
    assert(reason.empty());

    // Default budget is also independent.
    ++g_checks;
    assert(acq.canPurchase(
            "B1",
            5,
            &reason
        ));

    // ------------------------------------------------------------
    // Purchase through Computer Science budget.
    // ------------------------------------------------------------

    const int csOrderNo =
    acq.purchase(
        "Computer Science",
        "B1",
        2
    ).orderNo;

++g_checks;
    assert(acq.history().back().approved);
++g_checks;
    assert(!acq.history().back().isCancellation);
++g_checks;
    assert(acq.history().back().department == "Computer Science");
++g_checks;
    assert(acq.history().back().resourceId == "B1");
++g_checks;
    assert(acq.history().back().quantity == 2);
++g_checks;
    assert(acq.history().back().cost == Money::of(200));

    ++g_checks;
    assert(acq.departmentBudget("Computer Science").spent()
        == Money::of(200));

    ++g_checks;
    assert(acq.departmentBudget("Computer Science")
            .usageFor(ResourceCategory::Book)
            .units == 2);

    ++g_checks;
    assert(acq.departmentBudget("Computer Science")
            .usageFor(ResourceCategory::Book)
            .titles.count("Clean Code") == 1);

    // Default budget must not have been changed.
    ++g_checks;
    assert(defaultBudget.spent() == Money::of(0));

    // Holdings are global catalogue holdings.
    ++g_checks;
    assert(c.holdings("B1") == 2);

    // ------------------------------------------------------------
    // The same title can be purchased from another department
    // because the budgets and quotas are independent.
    // ------------------------------------------------------------

    const auto& physicsOrder =
        acq.purchase(
            "Physics",
            "B1",
            2
        );

    ++g_checks;
    assert(physicsOrder.approved);
    ++g_checks;
    assert(physicsOrder.department == "Physics");
    ++g_checks;
    assert(physicsOrder.cost == Money::of(200));

    ++g_checks;
    assert(acq.departmentBudget("Physics").spent()
        == Money::of(200));

    ++g_checks;
    assert(acq.departmentBudget("Physics")
            .usageFor(ResourceCategory::Book)
            .units == 2);

    // Both department purchases contribute to catalogue holdings.
    ++g_checks;
    assert(c.holdings("B1") == 4);

    // But their budgets remain separate.
    ++g_checks;
    assert(acq.departmentBudget("Computer Science").spent()
        == Money::of(200));

    ++g_checks;
    assert(acq.departmentBudget("Physics").spent()
        == Money::of(200));

    ++g_checks;
    assert(defaultBudget.spent() == Money::of(0));

    // ------------------------------------------------------------
    // A request charged to Computer Science should use only the
    // Computer Science budget.
    //
    // CS has only 50.00 remaining, so B2 x2 costing 400.00 fails.
    // ------------------------------------------------------------

    auto batch =
        acq.processBatch({
            {"B2", 2, "Computer Science"}
        });

    ++g_checks;
    assert(batch.size() == 1);
    ++g_checks;
    assert(!batch[0].approved);
    ++g_checks;
    assert(!batch[0].isCancellation);
    ++g_checks;
    assert(batch[0].department == "Computer Science");

    ++g_checks;
    assert(acq.departmentBudget("Computer Science").spent()
        == Money::of(200));

    ++g_checks;
    assert(c.holdings("B2") == 0);

    // ------------------------------------------------------------
    // A Physics request is checked against the Physics budget,
    // not against Computer Science's budget.
    //
    // Physics has 100.00 remaining, so B2 x1 costing 200.00 fails.
    // ------------------------------------------------------------

    auto physicsBatch =
        acq.processBatch({
            {"B2", 1, "Physics"}
        });

    ++g_checks;
    assert(physicsBatch.size() == 1);
    ++g_checks;
    assert(!physicsBatch[0].approved);
    ++g_checks;
    assert(physicsBatch[0].department == "Physics");

    ++g_checks;
    assert(acq.departmentBudget("Physics").spent()
        == Money::of(200));

    ++g_checks;
    assert(c.holdings("B2") == 0);

    // ------------------------------------------------------------
    // Missing department budget.
    // ------------------------------------------------------------

    ++g_checks;
    assert(!acq.canPurchase(
            "Mathematics",
            "B1",
            1,
            &reason
        ));

    ++g_checks;
    assert(reason.find("department budget not found")
        != std::string::npos);

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.purchase(
            "Mathematics",
            "B1",
            1
        )); }));

    // ------------------------------------------------------------
    // Department budgets are accessible independently.
    // ------------------------------------------------------------

    ++g_checks;
    assert(acq.departmentBudget("Computer Science").total()
        == Money::of(500));

    ++g_checks;
    assert(acq.departmentBudget("Physics").total()
        == Money::of(300));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.departmentBudget("Mathematics")); }));

    // Empty department name is invalid for departmentBudget().
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.departmentBudget("")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.departmentBudget(" \t ")); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.setDepartmentBudget("", Budget(Money::of(100)))); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.setDepartmentBudget(" \n ", Budget(Money::of(100)))); }));

    // ------------------------------------------------------------
    // Q8 + Q9 interaction:
    // cancelling a departmental order refunds the SAME
    // department's budget.
    // ------------------------------------------------------------

    const auto& cancellation =
    acq.cancel(csOrderNo);

    ++g_checks;
    assert(cancellation.isCancellation);
    ++g_checks;
    assert(cancellation.relatedOrderNo == csOrderNo);
    ++g_checks;
    assert(cancellation.department == "Computer Science");
    ++g_checks;
    assert(cancellation.cost == Money::of(200));

    // Computer Science receives the refund.
    ++g_checks;
    assert(acq.departmentBudget("Computer Science").spent()
        == Money::of(0));

    ++g_checks;
    assert(acq.departmentBudget("Computer Science")
            .usageFor(ResourceCategory::Book)
            .units == 0);

    ++g_checks;
    assert(acq.departmentBudget("Computer Science")
            .usageFor(ResourceCategory::Book)
            .titles.count("Clean Code") == 0);

    // Physics remains unchanged.
    ++g_checks;
    assert(acq.departmentBudget("Physics").spent()
        == Money::of(200));

    // Default budget remains unchanged.
    ++g_checks;
    assert(defaultBudget.spent() == Money::of(0));

    // Holdings lose only the cancelled copies.
    ++g_checks;
    assert(c.holdings("B1") == 2);

    // Original record remains in history.
    ++g_checks;
    assert(acq.history()[0].orderNo == csOrderNo);

    ++g_checks;
    assert(acq.history()[0].approved);

    ++g_checks;
    assert(!acq.history()[0].isCancellation);

    // The cancellation is a separate record.
    ++g_checks;
    assert(acq.history().back().isCancellation);

    ++g_checks;
    assert(acq.history().back().relatedOrderNo
        == csOrderNo);

    // Net spending is only the active Physics purchase.
    ++g_checks;
    assert(acq.totalSpent() == Money::of(200));
}


static void testPriorityBatchOrdering() {
    Catalog catalog;
    catalog.emplace<Book>("LOW", "Low Priority", std::vector<std::string>{"A"},
                          "ISBN-LOW", "Publisher", 2025, Money::of(70));
    catalog.emplace<Book>("TIE1", "Tie One", std::vector<std::string>{"A"},
                          "ISBN-TIE1", "Publisher", 2025, Money::of(5));
    catalog.emplace<Book>("HIGH", "High Priority", std::vector<std::string>{"A"},
                          "ISBN-HIGH", "Publisher", 2025, Money::of(70));
    catalog.emplace<Book>("TIE2", "Tie Two", std::vector<std::string>{"A"},
                          "ISBN-TIE2", "Publisher", 2025, Money::of(5));

    Budget budget(Money::of(10000));
    AcquisitionManager acq(catalog, budget);
    const auto results = acq.processBatch({
        {"LOW", 1, {}, std::numeric_limits<int>::min()},
        {"TIE1", 1, {}, 0},
        {"HIGH", 1, {}, std::numeric_limits<int>::max()},
        {"TIE2", 1, {}, 0}
    });

    ++g_checks;
    assert(results.size() == 4);
    ++g_checks;
    assert(results[0].resourceId == "HIGH");
    ++g_checks;
    assert(results[1].resourceId == "TIE1");
    ++g_checks;
    assert(results[2].resourceId == "TIE2");
    ++g_checks;
    assert(results[3].resourceId == "LOW");
    ++g_checks;
    assert(results[0].orderNo < results[1].orderNo &&
           results[1].orderNo < results[2].orderNo &&
           results[2].orderNo < results[3].orderNo);
    ++g_checks;
    assert(results[0].approved && results[1].approved &&
           results[2].approved && results[3].approved);
    ++g_checks;
    assert(acq.history()[0].resourceId == "HIGH" &&
           acq.history()[1].resourceId == "TIE1" &&
           acq.history()[2].resourceId == "TIE2" &&
           acq.history()[3].resourceId == "LOW");

    // Priority changes who gets a scarce budget: the high-priority request
    // must be considered first even when it appears later in the input list.
    Catalog scarceCatalog;
    scarceCatalog.emplace<Book>("SC-LOW", "Scarce Low", std::vector<std::string>{"A"},
                                "ISBN-SC-LOW", "Publisher", 2025, Money::of(70));
    scarceCatalog.emplace<Book>("SC-HIGH", "Scarce High", std::vector<std::string>{"A"},
                                "ISBN-SC-HIGH", "Publisher", 2025, Money::of(70));
    Budget scarceBudget(Money::of(100));
    AcquisitionManager scarceAcq(scarceCatalog, scarceBudget);
    const auto scarce = scarceAcq.processBatch({
        {"SC-LOW", 1, {}, -1},
        {"SC-HIGH", 1, {}, 100}
    });
    ++g_checks;
    assert(scarce.size() == 2);
    ++g_checks;
    assert(scarce[0].resourceId == "SC-HIGH" && scarce[0].approved);
    ++g_checks;
    assert(scarce[1].resourceId == "SC-LOW" && !scarce[1].approved);
    ++g_checks;
    assert(scarceCatalog.holdings("SC-HIGH") == 1);
    ++g_checks;
    assert(scarceCatalog.holdings("SC-LOW") == 0);
    ++g_checks;
    assert(scarceBudget.spent() == Money::of(70));

    // The atomic path must use the same order for simulation and execution.
    Catalog atomicCatalog;
    atomicCatalog.emplace<Book>("AT-A", "Atomic A", std::vector<std::string>{"A"},
                                "ISBN-AT-A", "Publisher", 2025, Money::of(10));
    atomicCatalog.emplace<Book>("AT-B", "Atomic B", std::vector<std::string>{"A"},
                                "ISBN-AT-B", "Publisher", 2025, Money::of(10));
    Budget atomicBudget(Money::of(100));
    AcquisitionManager atomicAcq(atomicCatalog, atomicBudget);
    const auto atomicSuccess = atomicAcq.processBatch({
        {"AT-B", 1, {}, -5},
        {"AT-A", 1, {}, 5}
    }, true);
    ++g_checks;
    assert(atomicSuccess.size() == 2);
    ++g_checks;
    assert(atomicSuccess[0].resourceId == "AT-A" &&
           atomicSuccess[1].resourceId == "AT-B");
    ++g_checks;
    assert(atomicSuccess[0].approved && atomicSuccess[1].approved);
    ++g_checks;
    assert(atomicCatalog.holdings("AT-A") == 1 &&
           atomicCatalog.holdings("AT-B") == 1);
    ++g_checks;
    assert(atomicBudget.spent() == Money::of(20));

    const Money spentBeforeFailure = atomicBudget.spent();
    const int holdingABeforeFailure = atomicCatalog.holdings("AT-A");
    const int holdingBBeforeFailure = atomicCatalog.holdings("AT-B");
    const auto atomicFailure = atomicAcq.processBatch({
        {"AT-B", 1, {}, 1},
        {"MISSING", 1, {}, 10},
        {"AT-A", 1, {}, 0}
    }, true);
    ++g_checks;
    assert(atomicFailure.size() == 3);
    ++g_checks;
    assert(atomicFailure[0].resourceId == "MISSING" &&
           atomicFailure[1].resourceId == "AT-B" &&
           atomicFailure[2].resourceId == "AT-A");
    ++g_checks;
    assert(!atomicFailure[0].approved && !atomicFailure[1].approved &&
           !atomicFailure[2].approved);
    ++g_checks;
    assert(atomicFailure[0].reason.find("not found") != std::string::npos);
    ++g_checks;
    assert(atomicBudget.spent() == spentBeforeFailure);
    ++g_checks;
    assert(atomicCatalog.holdings("AT-A") == holdingABeforeFailure &&
           atomicCatalog.holdings("AT-B") == holdingBBeforeFailure);
}

static void testVendors() {
    Catalog catalog;

    // Two resource records share the same title. Vendor offers are stored
    // against the title, so either resource can use the same cheapest vendor.
    catalog.emplace<Book>(
        "VB1",
        "Designing C++ Systems",
        std::vector<std::string>{"Author One"},
        "ISBN-VB1",
        "Publisher A",
        2024,
        Money::of(100)
    );

    catalog.emplace<Book>(
        "VB2",
        "Designing C++ Systems",
        std::vector<std::string>{"Author Two"},
        "ISBN-VB2",
        "Publisher B",
        2025,
        Money::of(150)
    );

    catalog.emplace<Book>(
        "VB3",
        "No Vendor Book",
        std::vector<std::string>{"Author Three"},
        "ISBN-VB3",
        "Publisher C",
        2026,
        Money::of(60)
    );

    catalog.emplace<ElectronicResource>(
        "VR1",
        "Vendor Database",
        "Publisher D",
        2026,
        Money::of(90),
        "https://example.com/database",
        LicenseModel::AnnualSubscription,
        Money::of(40)
    );

    Budget budget(Money::of(5000));
    budget.setQuota(
        ResourceCategory::Book,
        {20, Money::of(3000), 10}
    );
    budget.setQuota(
        ResourceCategory::ElectronicResource,
        {20, Money::of(2000), 5}
    );

    AcquisitionManager acq(catalog, budget);

    // Register three offers for the same title.
    acq.addVendor("VB1", "Alpha Books", Money::of(120));
    acq.addVendor("Designing C++ Systems", "Beta Books", Money::of(80));
    acq.addVendor("VB2", "Gamma Books", Money::of(100));

    auto offers = acq.vendorOffers("VB1");
    ++g_checks;
    assert(offers.size() == 3);
    ++g_checks;
    assert(offers[0].vendor == "Alpha Books");
    ++g_checks;
    assert(offers[1].vendor == "Beta Books");
    ++g_checks;
    assert(offers[2].vendor == "Gamma Books");

    const auto cheapest = acq.cheapestVendor("VB2");
    ++g_checks;
    assert(cheapest.has_value());
    ++g_checks;
    assert(cheapest->vendor == "Beta Books");
    ++g_checks;
    assert(cheapest->price == Money::of(80));

    // Updating a vendor replaces that vendor's old offer.
    acq.addVendor("VB1", "Alpha Books", Money::of(70));
    ++g_checks;
    assert(acq.vendorOffers("Designing C++ Systems").size() == 3);
    ++g_checks;
    assert(acq.cheapestVendor("Designing C++ Systems")->vendor == "Alpha Books");
    ++g_checks;
    assert(acq.cheapestVendor("Designing C++ Systems")->price == Money::of(70));

    // The cheapest offer is used by quote() and by a purchase, even when the
    // resource id has a different listed price.
    ++g_checks;
    assert(acq.quote("VB2", 2) == Money::of(140));

    const auto& order = acq.purchase("VB2", 2);
    ++g_checks;
    assert(order.approved);
    ++g_checks;
    assert(order.vendor == "Alpha Books");
    ++g_checks;
    assert(order.cost == Money::of(140));
    ++g_checks;
    assert(catalog.holdings("VB2") == 2);
    ++g_checks;
    assert(budget.spent() == Money::of(140));

    // A second resource with the same title uses the same cheapest vendor.
    const auto& sameTitleOrder = acq.purchase("VB1", 1);
    ++g_checks;
    assert(sameTitleOrder.approved);
    ++g_checks;
    assert(sameTitleOrder.vendor == "Alpha Books");
    ++g_checks;
    assert(sameTitleOrder.cost == Money::of(70));

    // A title with no vendor offer keeps the original resource pricing and
    // has no vendor recorded in the order.
    const auto& noVendorOrder = acq.purchase("VB3", 1);
    ++g_checks;
    assert(noVendorOrder.approved);
    ++g_checks;
    assert(noVendorOrder.vendor.empty());
    ++g_checks;
    assert(noVendorOrder.cost == Money::of(60));

    // Vendor pricing still works with the normal electronic platform fee and
    // the Q5 half-price rule after the 50th seat.
    acq.addVendor("VR1", "Cheap Digital", Money::of(20));
    ++g_checks;
    assert(acq.quote("VR1", 2) == Money::of(80));
    ++g_checks;
    assert(acq.quote("VR1", 51) == Money::of(1050));

    const auto& electronicOrder = acq.purchase("VR1", 2);
    ++g_checks;
    assert(electronicOrder.approved);
    ++g_checks;
    assert(electronicOrder.vendor == "Cheap Digital");
    ++g_checks;
    assert(electronicOrder.cost == Money::of(80));

    // Batch purchases also use the cheapest registered vendor.
    auto batch = acq.processBatch({
        {"VB1", 1},
        {"VB2", 1}
    });

    ++g_checks;
    assert(batch.size() == 2);
    ++g_checks;
    assert(batch[0].approved && batch[0].vendor == "Alpha Books");
    ++g_checks;
    assert(batch[1].approved && batch[1].vendor == "Alpha Books");

    // Vendor offers are visible in the acquisition report.
    std::ostringstream report;
    acq.printReport(report);
    const std::string reportText = report.str();
    ++g_checks;
    assert(reportText.find("[vendor: Alpha Books]") != std::string::npos);
    ++g_checks;
    assert(reportText.find("[vendor: Cheap Digital]") != std::string::npos);

    // Invalid vendor input is rejected.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.addVendor("VB1", "", Money::of(10))); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.addVendor("VB1", " \t ", Money::of(10))); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.addVendor("VB1", "Wrong Currency", Money::of(10, 0, "USD"))); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.addVendor("VB1", "Bad Price Vendor", Money::fromMinor(-1))); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(acq.addVendor("", "Bad Key", Money::of(10))); }));

    ++g_checks;
    assert(acq.cheapestVendor("Unknown Title").has_value() == false);
}

static void testAllOrNothingBatch() {
    // ------------------------------------------------------------
    // Q11: a successful atomic batch commits every request.
    // ------------------------------------------------------------
    Catalog successCatalog;

    successCatalog.emplace<Book>(
        "B1",
        "Atomic Book One",
        std::vector<std::string>{"Author A"},
        "ISBN-A1",
        "Publisher",
        2026,
        Money::of(100)
    );

    successCatalog.emplace<Book>(
        "B2",
        "Atomic Book Two",
        std::vector<std::string>{"Author B"},
        "ISBN-A2",
        "Publisher",
        2026,
        Money::of(200)
    );

    Budget successBudget(Money::of(1000));
    successBudget.setQuota(
        ResourceCategory::Book,
        {5, Money::of(500), 5}
    );

    AcquisitionManager successAcq(successCatalog, successBudget);

    const auto successfulBatch =
        successAcq.processBatch(
            {
                {"B1", 2},
                {"B2", 1}
            },
            true
        );

    ++g_checks;
    assert(successfulBatch.size() == 2);
    ++g_checks;
    assert(successfulBatch[0].approved);
    ++g_checks;
    assert(successfulBatch[1].approved);
    ++g_checks;
    assert(successBudget.spent() == Money::of(400));
    ++g_checks;
    assert(successCatalog.holdings("B1") == 2);
    ++g_checks;
    assert(successCatalog.holdings("B2") == 1);
    ++g_checks;
    assert(successAcq.history().size() == 2);

    // ------------------------------------------------------------
    // Individually valid requests can still make an atomic batch fail
    // when their combined spending exceeds the quota.
    // ------------------------------------------------------------
    Catalog failedCatalog;

    failedCatalog.emplace<Book>(
        "B1",
        "Atomic Failure One",
        std::vector<std::string>{"Author A"},
        "ISBN-F1",
        "Publisher",
        2026,
        Money::of(100)
    );

    failedCatalog.emplace<Book>(
        "B2",
        "Atomic Failure Two",
        std::vector<std::string>{"Author B"},
        "ISBN-F2",
        "Publisher",
        2026,
        Money::of(200)
    );

    Budget failedBudget(Money::of(1000));
    failedBudget.setQuota(
        ResourceCategory::Book,
        {5, Money::of(250), 5}
    );

    AcquisitionManager failedAcq(failedCatalog, failedBudget);

    const auto failedBatch =
        failedAcq.processBatch(
            {
                {"B1", 1},
                {"B2", 1}
            },
            true
        );

    ++g_checks;
    assert(failedBatch.size() == 2);
    ++g_checks;
    assert(!failedBatch[0].approved);
    ++g_checks;
    assert(!failedBatch[1].approved);
    ++g_checks;
    assert(failedBatch[1].reason.find("spend quota exceeded")
        != std::string::npos);
    ++g_checks;
    assert(failedBatch[0].reason.find("all-or-nothing batch rejected")
        != std::string::npos);
    ++g_checks;
    assert(failedBudget.spent() == Money::of(0));
    ++g_checks;
    assert(failedCatalog.holdings("B1") == 0);
    ++g_checks;
    assert(failedCatalog.holdings("B2") == 0);
    ++g_checks;
    assert(failedAcq.history().size() == 2);

    // The original/default behaviour is unchanged when the option is false.
    const auto normalBatch =
        failedAcq.processBatch(
            {
                {"B1", 1},
                {"B2", 1}
            },
            false
        );

    ++g_checks;
    assert(normalBatch.size() == 2);
    ++g_checks;
    assert(normalBatch[0].approved);
    ++g_checks;
    assert(!normalBatch[1].approved);
    ++g_checks;
    assert(failedBudget.spent() == Money::of(100));
    ++g_checks;
    assert(failedCatalog.holdings("B1") == 1);
    ++g_checks;
    assert(failedCatalog.holdings("B2") == 0);

    // Same-title requests do not consume two different-title slots.
    Catalog titleCatalog;

    titleCatalog.emplace<Book>(
        "B1",
        "Same Atomic Title",
        std::vector<std::string>{"Author A"},
        "ISBN-T1",
        "Publisher",
        2026,
        Money::of(100)
    );

    titleCatalog.emplace<Book>(
        "B2",
        "Same Atomic Title",
        std::vector<std::string>{"Author B"},
        "ISBN-T2",
        "Publisher",
        2026,
        Money::of(100)
    );

    Budget titleBudget(Money::of(500));
    titleBudget.setQuota(
        ResourceCategory::Book,
        {5, Money::of(500), 1}
    );

    AcquisitionManager titleAcq(titleCatalog, titleBudget);

    const auto sameTitleBatch =
        titleAcq.processBatch(
            {
                {"B1", 1},
                {"B2", 1}
            },
            true
        );

    ++g_checks;
    assert(sameTitleBatch.size() == 2);
    ++g_checks;
    assert(sameTitleBatch[0].approved);
    ++g_checks;
    assert(sameTitleBatch[1].approved);
    ++g_checks;
    assert(titleBudget.usageFor(ResourceCategory::Book).titles.size() == 1);
    ++g_checks;
    assert(titleBudget.spent() == Money::of(200));

    // Department budgets must be simulated independently during preflight.
    Catalog departmentCatalog;

    departmentCatalog.emplace<Book>(
        "B1",
        "Department Atomic Book",
        std::vector<std::string>{"Author"},
        "ISBN-D1",
        "Publisher",
        2026,
        Money::of(100)
    );

    Budget defaultBudget(Money::of(1000));
    defaultBudget.setQuota(
        ResourceCategory::Book,
        {10, Money::of(1000), 5}
    );

    AcquisitionManager departmentAcq(
        departmentCatalog,
        defaultBudget
    );

    Budget csBudget(Money::of(150));
    csBudget.setQuota(
        ResourceCategory::Book,
        {10, Money::of(150), 5}
    );

    Budget physicsBudget(Money::of(300));
    physicsBudget.setQuota(
        ResourceCategory::Book,
        {10, Money::of(300), 5}
    );

    departmentAcq.setDepartmentBudget(
        "Computer Science",
        csBudget
    );

    departmentAcq.setDepartmentBudget(
        "Physics",
        physicsBudget
    );

    const auto departmentBatch =
        departmentAcq.processBatch(
            {
                {"B1", 1, "Computer Science"},
                {"B1", 1, "Physics"}
            },
            true
        );

    ++g_checks;
    assert(departmentBatch.size() == 2);
    ++g_checks;
    assert(departmentBatch[0].approved);
    ++g_checks;
    assert(departmentBatch[1].approved);
    ++g_checks;
    assert(departmentAcq.departmentBudget("Computer Science").spent()
        == Money::of(100));
    ++g_checks;
    assert(departmentAcq.departmentBudget("Physics").spent()
        == Money::of(100));
    ++g_checks;
    assert(defaultBudget.spent() == Money::of(0));
    ++g_checks;
    assert(departmentCatalog.holdings("B1") == 2);

    // Missing department budget aborts the entire atomic batch.
    const auto missingDepartmentBatch =
        departmentAcq.processBatch(
            {
                {"B1", 1, "Computer Science"},
                {"B1", 1, "Mathematics"}
            },
            true
        );

    ++g_checks;
    assert(missingDepartmentBatch.size() == 2);
    ++g_checks;
    assert(!missingDepartmentBatch[0].approved);
    ++g_checks;
    assert(!missingDepartmentBatch[1].approved);
    ++g_checks;
    assert(missingDepartmentBatch[1].reason.find(
            "department budget not found"
        ) != std::string::npos);
    ++g_checks;
    assert(departmentAcq.departmentBudget("Computer Science").spent()
        == Money::of(100));
    ++g_checks;
    assert(departmentAcq.departmentBudget("Physics").spent()
        == Money::of(100));
    ++g_checks;
    assert(defaultBudget.spent() == Money::of(0));
    ++g_checks;
    assert(departmentCatalog.holdings("B1") == 2);

    // Empty atomic batches are valid no-ops.
    const auto emptyBatch =
        departmentAcq.processBatch({}, true);

    ++g_checks;
    assert(emptyBatch.empty());
    ++g_checks;
    assert(departmentAcq.history().size() == 4);
}


static void testYearEndRollover() {
    Budget current(Money::of(2000));

    current.setQuota(
        ResourceCategory::Book,
        {10, Money::of(800), 5}
    );

    current.setQuota(
        ResourceCategory::ElectronicResource,
        {20, Money::of(500), -1}
    );

    current.setQuota(
        ResourceCategory::Journal,
        {10, Money::of(1000), -1}
    );

    // Book is exactly 80% on units but above 80% on spending.
    current.commit(
        ResourceCategory::Book,
        8,
        Money::of(650),
        "Clean Code"
    );

    // ElectronicResource is above 80% on units and exactly 80% on spending.
    current.commit(
        ResourceCategory::ElectronicResource,
        17,
        Money::of(400),
        "Digital Library"
    );

    ++g_checks;
    assert(current.spent() == Money::of(1050));
    ++g_checks;
    assert(current.remaining() == Money::of(950));

    // ------------------------------------------------------------
    // Configurable carry-forward percentage.
    // ------------------------------------------------------------

    Budget nextYear = current.rollover(50);

    // 50% of the unspent 950.00 is carried forward.
    ++g_checks;
    assert(nextYear.total() == Money::of(475));
    ++g_checks;
    assert(nextYear.spent() == Money::of(0));
    ++g_checks;
    assert(nextYear.remaining() == Money::of(475));

    // The current year's budget is unchanged.
    ++g_checks;
    assert(current.spent() == Money::of(1050));
    ++g_checks;
    assert(current.remaining() == Money::of(950));

    // Category quotas are carried forward unchanged.
    const auto bookQuota =
        nextYear.quotaFor(ResourceCategory::Book);
    ++g_checks;
    assert(bookQuota.has_value());
    ++g_checks;
    assert(bookQuota->maxUnits == 10);
    ++g_checks;
    assert(bookQuota->maxSpend == Money::of(800));
    ++g_checks;
    assert(bookQuota->maxTitles == 5);

    const auto electronicQuota =
        nextYear.quotaFor(ResourceCategory::ElectronicResource);
    ++g_checks;
    assert(electronicQuota.has_value());
    ++g_checks;
    assert(electronicQuota->maxUnits == 20);
    ++g_checks;
    assert(electronicQuota->maxSpend == Money::of(500));
    ++g_checks;
    assert(electronicQuota->maxTitles == -1);

    // Usage starts fresh in the new year.
    ++g_checks;
    assert(nextYear.usageFor(ResourceCategory::Book).units == 0);
    ++g_checks;
    assert(nextYear.usageFor(ResourceCategory::Book).spent
        == Money::of(0));
    ++g_checks;
    assert(nextYear.usageFor(ResourceCategory::Book).titles.empty());

    // 0% carries nothing; 100% carries all of the unspent amount.
    ++g_checks;
    assert(current.rollover(0).total() == Money::of(0));
    ++g_checks;
    assert(current.rollover(100).total() == Money::of(950));

    // Invalid percentages are rejected.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(current.rollover(-1)); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(current.rollover(101)); }));

    // ------------------------------------------------------------
    // Q10: categories past 80% of either quota are reported.
    // Exactly 80% is not considered "past 80%".
    // ------------------------------------------------------------

    const auto warningCategories =
        current.categoriesPast80Percent();

    ++g_checks;
    assert(warningCategories.size() == 2);
    ++g_checks;
    assert(warningCategories[0] == ResourceCategory::Book);
    ++g_checks;
    assert(warningCategories[1]
        == ResourceCategory::ElectronicResource);

    std::ostringstream warningReport;
    current.printQuotaWarnings(warningReport);

    const std::string warningText = warningReport.str();

    ++g_checks;
    assert(warningText.find("Quota warnings (>80% used):")
        != std::string::npos);
    ++g_checks;
    assert(warningText.find("Book")
        != std::string::npos);
    ++g_checks;
    assert(warningText.find("ElectronicResource")
        != std::string::npos);
    ++g_checks;
    assert(warningText.find("Journal")
        == std::string::npos);

    // A category exactly at 80% on both dimensions is not reported.
    Budget exactly80(Money::of(2000));
    exactly80.setQuota(
        ResourceCategory::Book,
        {10, Money::of(500), -1}
    );
    exactly80.commit(
        ResourceCategory::Book,
        8,
        Money::of(400)
    );

    ++g_checks;
    assert(exactly80.categoriesPast80Percent().empty());
}


static void testCatalogueSearchAndPersistence() {
    Catalog c;

    c.emplace<Book>(
        "B13",
        "Algorithms in Practice",
        std::vector<std::string>{"Alice Johnson", "Bob Singh"},
        "ISBN-B13",
        "Tech Press",
        2013,
        Money::of(500),
        2,
        Binding::Hardcover
    );

    c.emplace<EBook>(
        "E13",
        "Modern Algorithms",
        std::vector<std::string>{"Alice Johnson"},
        "ISBN-E13",
        "Digital Press",
        2018,
        Money::of(60),
        "https://example.com/algorithms",
        EBookFormat::PDF,
        false
    );

    c.emplace<Journal>(
        "J13",
        "Algorithms Journal",
        "ISSN-J13",
        12,
        "Research Press",
        2021,
        Money::of(300),
        2
    );

    c.emplace<AudioBook>(
        "A13",
        "Algorithms Audio",
        "Charlie Narrator",
        360,
        "Audio Press",
        2023,
        Money::of(40),
        "https://example.com/audio"
    );

    c.emplace<Thesis>(
        "T13",
        "Graph Algorithms Thesis",
        "IIIT Delhi",
        "M.Tech",
        "Prof. Rao",
        "IIIT Delhi",
        2024
    );

    c.emplace<ElectronicResource>(
        "R13",
        "Programming Database",
        "Library Vendor",
        2026,
        Money::of(100),
        "https://example.com/db",
        LicenseModel::Perpetual,
        Money::of(25)
    );

    c.addHoldings("B13", 7);
    c.addHoldings("E13", 4);
    c.addHoldings("J13", 2);
    c.addHoldings("A13", 3);
    c.addHoldings("T13", 1);
    c.addHoldings("R13", 6);

    // Q13: author search is case-insensitive and works for both Book and EBook.
    auto authorMatches = c.searchByAuthor("alice johnson");
    ++g_checks;
    assert(authorMatches.size() == 2);
    ++g_checks;
    assert(authorMatches[0]->id() == "B13");
    ++g_checks;
    assert(authorMatches[1]->id() == "E13");

    // Wrapper name for the same operation.
    ++g_checks;
    assert(c.searchAuthor("Alice").size() == 2);

    // Q13: ISBN and ISSN searches are identifier searches.
    ++g_checks;
    assert(c.searchByISBN("isbn-b13").size() == 1);
    ++g_checks;
    assert(c.searchByISBN("ISBN-E13").size() == 1);
    ++g_checks;
    assert(c.searchByISBN("missing").empty());
    ++g_checks;
    assert(c.searchByISSN("issn-j13").size() == 1);
    ++g_checks;
    assert(c.searchByISSN("missing").empty());
    ++g_checks;
    assert(c.searchIdentifier("ISBN-E13").size() == 1);
    ++g_checks;
    assert(c.searchIdentifier("ISSN-J13").size() == 1);

    // Q13: publication-year range is inclusive.
    auto yearMatches = c.searchByYearRange(2018, 2024);
    ++g_checks;
    assert(yearMatches.size() == 4);
    ++g_checks;
    assert(yearMatches[0]->id() == "A13");
    ++g_checks;
    assert(yearMatches[1]->id() == "E13");
    ++g_checks;
    assert(yearMatches[2]->id() == "J13");
    ++g_checks;
    assert(yearMatches[3]->id() == "T13");

    // Reversed endpoints are accepted and interpreted as the same range.
    ++g_checks;
    assert(c.searchByYearRange(2024, 2018).size() == 4);
    ++g_checks;
    assert(c.searchByYearRange(1900, 1910).empty());

    // Q13: save format records the concrete type on every resource line.
    std::ostringstream serialized;
    c.save(serialized);
    const std::string text = serialized.str();

    ++g_checks;
    assert(text.find("BOOK ") != std::string::npos);
    ++g_checks;
    assert(text.find("EBOOK ") != std::string::npos);
    ++g_checks;
    assert(text.find("JOURNAL ") != std::string::npos);
    ++g_checks;
    assert(text.find("AUDIOBOOK ") != std::string::npos);
    ++g_checks;
    assert(text.find("THESIS ") != std::string::npos);
    ++g_checks;
    assert(text.find("ELECTRONICRESOURCE ") != std::string::npos);

    // Stream round-trip.
    std::istringstream input(text);
    Catalog restored = Catalog::load(input);

    ++g_checks;
    assert(restored.size() == 6);
    ++g_checks;
    assert(restored.holdings("B13") == 7);
    ++g_checks;
    assert(restored.holdings("E13") == 4);
    ++g_checks;
    assert(restored.holdings("J13") == 2);
    ++g_checks;
    assert(restored.holdings("A13") == 3);
    ++g_checks;
    assert(restored.holdings("T13") == 1);
    ++g_checks;
    assert(restored.holdings("R13") == 6);

    // Loading must recreate the correct derived class.
    ++g_checks;
    assert(dynamic_cast<const Book*>(restored.find("B13")) != nullptr);
    ++g_checks;
    assert(dynamic_cast<const EBook*>(restored.find("E13")) != nullptr);
    ++g_checks;
    assert(dynamic_cast<const Journal*>(restored.find("J13")) != nullptr);
    ++g_checks;
    assert(dynamic_cast<const AudioBook*>(restored.find("A13")) != nullptr);
    ++g_checks;
    assert(dynamic_cast<const Thesis*>(restored.find("T13")) != nullptr);
    ++g_checks;
    assert(dynamic_cast<const ElectronicResource*>(restored.find("R13")) != nullptr);

    const auto* loadedBook = dynamic_cast<const Book*>(restored.find("B13"));
    ++g_checks;
    assert(loadedBook != nullptr);
    ++g_checks;
    assert(loadedBook->authors().size() == 2);
    ++g_checks;
    assert(loadedBook->isbn() == "ISBN-B13");
    ++g_checks;
    assert(loadedBook->edition() == 2);
    ++g_checks;
    assert(loadedBook->binding() == Binding::Hardcover);

    const auto* loadedEBook = dynamic_cast<const EBook*>(restored.find("E13"));
    ++g_checks;
    assert(loadedEBook != nullptr);
    ++g_checks;
    assert(loadedEBook->authors().size() == 1);
    ++g_checks;
    assert(loadedEBook->isbn() == "ISBN-E13");
    ++g_checks;
    assert(loadedEBook->format() == EBookFormat::PDF);
    ++g_checks;
    assert(!loadedEBook->drmProtected());

    const auto* loadedJournal = dynamic_cast<const Journal*>(restored.find("J13"));
    ++g_checks;
    assert(loadedJournal != nullptr);
    ++g_checks;
    assert(loadedJournal->issn() == "ISSN-J13");
    ++g_checks;
    assert(loadedJournal->issuesPerYear() == 12);
    ++g_checks;
    assert(loadedJournal->subscriptionYears() == 2);

    const auto* loadedAudio = dynamic_cast<const AudioBook*>(restored.find("A13"));
    ++g_checks;
    assert(loadedAudio != nullptr);
    ++g_checks;
    assert(loadedAudio->narrator() == "Charlie Narrator");
    ++g_checks;
    assert(loadedAudio->durationMinutes() == 360);

    const auto* loadedThesis = dynamic_cast<const Thesis*>(restored.find("T13"));
    ++g_checks;
    assert(loadedThesis != nullptr);
    ++g_checks;
    assert(loadedThesis->university() == "IIIT Delhi");
    ++g_checks;
    assert(loadedThesis->degree() == "M.Tech");
    ++g_checks;
    assert(loadedThesis->supervisor() == "Prof. Rao");

    const auto* loadedElectronic =
        dynamic_cast<const ElectronicResource*>(restored.find("R13"));
    ++g_checks;
    assert(loadedElectronic != nullptr);
    ++g_checks;
    assert(loadedElectronic->license() == LicenseModel::Perpetual);
    ++g_checks;
    assert(loadedElectronic->platformFee() == Money::of(25));

    // Search results also survive the round-trip.
    ++g_checks;
    assert(restored.searchByAuthor("Alice Johnson").size() == 2);
    ++g_checks;
    assert(restored.searchIdentifier("ISSN-J13").size() == 1);
    ++g_checks;
    assert(restored.searchByYearRange(2018, 2024).size() == 4);

    // File round-trip as required by the assignment.
    const std::string path = "q13_catalog_test.txt";
    c.save(path);
    Catalog restoredFromFile = Catalog::load(path);
    std::remove(path.c_str());

    ++g_checks;
    assert(restoredFromFile.size() == 6);
    ++g_checks;
    assert(restoredFromFile.holdings("B13") == 7);
    ++g_checks;
    assert(restoredFromFile.holdings("R13") == 6);
    ++g_checks;
    assert(dynamic_cast<const Journal*>(restoredFromFile.find("J13")) != nullptr);
}


static void testLending() {
    Catalog c;

    c.emplace<Book>(
        "B14",
        "Library Lending Book",
        std::vector<std::string>{"Author"},
        "ISBN-B14",
        "Publisher",
        2026,
        Money::of(100)
    );

    c.emplace<EBook>(
        "E14",
        "Library Lending EBook",
        std::vector<std::string>{"Author"},
        "ISBN-E14",
        "Digital Publisher",
        2026,
        Money::of(50),
        "https://example.com/e14",
        EBookFormat::EPUB,
        false
    );

    // Q14: holdings represent copies/seats owned or licensed.
    // LendingManager tracks the currently borrowed/open units separately.
    c.addHoldings("B14", 2);
    c.addHoldings("E14", 2);

    LendingManager lending(c);

    ++g_checks;
    assert(lending.borrowedCopies("B14") == 0);
    ++g_checks;
    assert(lending.availableCopies("B14") == 2);
    ++g_checks;
    assert(lending.activeSessions("E14") == 0);

    // Two owned print copies can be borrowed by two different patrons.
    lending.borrowPrintCopy("B14", "P001");
    ++g_checks;
    assert(lending.borrowedCopies("B14") == 1);
    ++g_checks;
    assert(lending.availableCopies("B14") == 1);
    ++g_checks;
    assert(lending.hasBorrowedCopy("B14", "P001"));

    lending.borrow("B14", "P002");
    ++g_checks;
    assert(lending.borrowedCopies("B14") == 2);
    ++g_checks;
    assert(lending.availableCopies("B14") == 0);
    ++g_checks;
    assert(lending.hasBorrowedCopy("B14", "P002"));

    // No third copy is available.
    ++g_checks;
    assert(throwsExpected<std::runtime_error>([&]() { (void)(lending.borrowPrintCopy("B14", "P003")); }));
    ++g_checks;
    assert(lending.borrowedCopies("B14") == 2);

    // A patron cannot borrow the same print copy twice at once.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.borrowPrintCopy("B14", "P001")); }));

    // Returning a copy makes one copy available again.
    lending.returnPrintCopy("B14", "P001");
    ++g_checks;
    assert(lending.borrowedCopies("B14") == 1);
    ++g_checks;
    assert(lending.availableCopies("B14") == 1);
    ++g_checks;
    assert(!lending.hasBorrowedCopy("B14", "P001"));

    // The same patron cannot return a copy that is not borrowed.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.returnCopy("B14", "P001")); }));

    lending.returnCopy("B14", "P002");
    ++g_checks;
    assert(lending.borrowedCopies("B14") == 0);
    ++g_checks;
    assert(lending.availableCopies("B14") == 2);

    // Print borrowing is not valid for an electronic resource.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.borrow("E14", "P001")); }));

    // Two licensed electronic seats allow two concurrent sessions.
    lending.openElectronicSession("E14", "P001");
    ++g_checks;
    assert(lending.activeSessions("E14") == 1);
    ++g_checks;
    assert(lending.hasOpenSession("E14", "P001"));

    lending.openSession("E14", "P002");
    ++g_checks;
    assert(lending.activeSessions("E14") == 2);

    ++g_checks;
    assert(throwsExpected<std::runtime_error>([&]() { (void)(lending.openElectronicSession("E14", "P003")); }));
    ++g_checks;
    assert(lending.activeSessions("E14") == 2);

    // A patron cannot open two sessions on the same resource at once.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.openSession("E14", "P001")); }));

    lending.closeElectronicSession("E14", "P001");
    ++g_checks;
    assert(lending.activeSessions("E14") == 1);
    ++g_checks;
    assert(!lending.hasOpenSession("E14", "P001"));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.closeSession("E14", "P001")); }));

    lending.closeSession("E14", "P002");
    ++g_checks;
    assert(lending.activeSessions("E14") == 0);

    // Electronic sessions are not valid for a print resource.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.openSession("B14", "P001")); }));

    // Invalid resource and patron IDs are rejected.
    ++g_checks;
    assert(throwsExpected<NotFoundError>([&]() { (void)(lending.availableCopies("UNKNOWN")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.borrow("B14", "")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)lending.borrow("B14", " \t\n ");
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)lending.openSession("E14", " \t ");
    }));
    ++g_checks;
    assert(lending.borrowedCopies("B14") == 0);
    ++g_checks;
    assert(lending.activeSessions("E14") == 0);

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(lending.openSession("E14", "")); }));

    // Lending does not destroy ownership/licensed capacity.
    ++g_checks;
    assert(c.holdings("B14") == 2);
    ++g_checks;
    assert(c.holdings("E14") == 2);
}


static void testMoneyCurrencies() {
    // The default currency preserves the existing INR behavior.
    Money defaultMoney = Money::of(12, 50);
    ++g_checks;
    assert(defaultMoney.currency() == "INR");
    ++g_checks;
    assert(defaultMoney.toString() == "12.50");

    // Explicit currency codes are carried by the value.
    Money usd = Money::of(12, 50, "USD");
    Money usdMinor = Money::fromMinor(1250, "USD");
    ++g_checks;
    assert(usd.currency() == "USD");
    ++g_checks;
    assert(usdMinor.currency() == "USD");
    ++g_checks;
    assert(usd == usdMinor);

    // Same-currency arithmetic remains valid.
    ++g_checks;
    assert(Money::of(10, 25, "USD") + Money::of(1, 75, "USD")
          == Money::of(12, 0, "USD"));
    ++g_checks;
    assert(Money::of(10, 25, "USD") - Money::of(1, 25, "USD")
          == Money::of(9, 0, "USD"));

    Money running = Money::of(10, 0, "USD");
    running += Money::of(2, 50, "USD");
    ++g_checks;
    assert(running == Money::of(12, 50, "USD"));

    running -= Money::of(0, 50, "USD");
    ++g_checks;
    assert(running == Money::of(12, 0, "USD"));

    // Multiplication keeps the currency.
    ++g_checks;
    assert(Money::of(3, 0, "EUR") * 4 == Money::of(12, 0, "EUR"));
    ++g_checks;
    assert((5 * Money::of(2, 0, "EUR")).currency() == "EUR");

    // All mixed-currency arithmetic operations must throw.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(10, 0, "INR") + Money::of(10, 0, "USD")); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(10, 0, "INR") - Money::of(10, 0, "USD")); }));

    Money inr = Money::of(10, 0, "INR");
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(inr += Money::of(1, 0, "USD")); }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(inr -= Money::of(1, 0, "USD")); }));

    // All mixed-currency comparisons must throw.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(1, 0, "INR") == Money::of(1, 0, "USD")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(1, 0, "INR") != Money::of(1, 0, "USD")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(1, 0, "INR") < Money::of(2, 0, "USD")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(1, 0, "INR") <= Money::of(2, 0, "USD")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(2, 0, "INR") > Money::of(1, 0, "USD")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(2, 0, "INR") >= Money::of(1, 0, "USD")); }));

    // Same-currency ordering still works.
    ++g_checks;
    assert(Money::of(1, 0, "EUR") < Money::of(2, 0, "EUR"));
    ++g_checks;
    assert(Money::of(2, 0, "EUR") <= Money::of(2, 0, "EUR"));
    ++g_checks;
    assert(Money::of(2, 0, "EUR") > Money::of(1, 0, "EUR"));
    ++g_checks;
    assert(Money::of(2, 0, "EUR") >= Money::of(2, 0, "EUR"));

    // Empty currency codes are rejected by the constructors.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::fromMinor(100, "")); }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() { (void)(Money::of(1, 0, "")); }));
}


static void testExpectationHandling() {
    // The exception helper succeeds only when the requested exception type
    // is thrown. A different exception type or no exception must return false.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        throw std::invalid_argument("expected exception");
    }));
    ++g_checks;
    assert(!throwsExpected<std::invalid_argument>([]() {
        throw std::runtime_error("different exception type");
    }));
    ++g_checks;
    assert(!throwsExpected<std::invalid_argument>([]() {
        // Deliberately does not throw.
    }));
}

static void testInputHardening() {
    using Limits = std::numeric_limits<std::int64_t>;
    const auto maxMinor = Limits::max();
    const auto minMinor = Limits::min();

    // Boundary representation must not overflow while formatting INT64_MIN.
    ++g_checks;
    assert(Money::fromMinor(minMinor).toString() == "-92233720368547758.08");

    // Money arithmetic must fail explicitly rather than wrap into a wrong price.
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)(Money::fromMinor(maxMinor) + Money::fromMinor(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)(Money::fromMinor(minMinor) - Money::fromMinor(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)(Money::fromMinor(maxMinor) * 2);
    }));
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)(Money::fromMinor(minMinor) * -1);
    }));
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)Money::of(maxMinor / 100 + 1);
    }));

    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)Money::of(minMinor, 1);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Money::of(1, -1);
    }));

    // Percentage calculation preserves currency, rounds down in minor units,
    // and rejects an invalid negative percentage.
    ++g_checks;
    assert(Money::fromMinor(199, "USD").percentOf(50) == Money::fromMinor(99, "USD"));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Money::of(1).percentOf(-1);
    }));

    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)Money::fromMinor(maxMinor).percentOf(std::numeric_limits<int>::max());
    }));

    // Currency codes must be exactly three uppercase ASCII letters.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Money::fromMinor(1, "US$");
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Money::fromMinor(1, "usd");
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Money::fromMinor(1, "US");
    }));

    // A resource's configured currency cannot be changed behind other
    // currency-aware fields (for example, an electronic platform fee).
    Book currencyGuardBook(
        "CURRENCY-GUARD", "Currency Guard", {"Author"}, "ISBN-CURRENCY",
        "Publisher", 2024, Money::of(10, 0, "USD"));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        currencyGuardBook.setUnitPrice(Money::of(5));
    }));
    ++g_checks;
    assert(currencyGuardBook.unitPrice() == Money::of(10, 0, "USD"));

    // Constructors reject blank identifiers/titles and nonsensical required fields.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Book("   ", "Title", {}, "ISBN", "Publisher", 2024, Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Book("ID", "   ", {}, "ISBN", "Publisher", 2024, Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Book("ID", "Title", {}, "ISBN", "Publisher", 0, Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Book("ID", "Title", {}, "   ", "Publisher", 2024, Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Journal("J", "Title", "ISSN", 0, "Publisher", 2024, Money::of(1));
    }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Journal("J-BLANK-ISSN", "Title", "   ", 12, "Publisher", 2024, Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)EBook("E-BLANK-ISBN", "Title", {}, "   ", "Publisher", 2024,
                    Money::of(1), "https://example.com/ebook");
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)ElectronicResource("R-NEG-FEE", "Title", "Publisher", 2024,
                    Money::of(1), "https://example.com/resource",
                    LicenseModel::Perpetual, Money::fromMinor(-1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)ElectronicResource("R-BAD-LICENSE", "Title", "Publisher", 2024,
                    Money::of(1), "https://example.com/resource",
                    static_cast<LicenseModel>(999));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)AudioBook("A", "Title", "Narrator", 0, "Publisher", 2024,
                        Money::of(1), "https://example.com/audio");
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)ElectronicResource("R", "Title", "Publisher", 2024, Money::of(1), "   ");
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)EBook("E", "Title", {}, "ISBN", "Publisher", 2024, Money::of(1),
                    "https://example.com/ebook", static_cast<EBookFormat>(999));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        (void)Book("ID", "Title", {}, "ISBN", "Publisher", 2024, Money::of(1),
                   1, static_cast<Binding>(999));
    }));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)AudioBook("A-BLANK-NARRATOR", "Title", "  \t ", 60,
                        "Publisher", 2024, Money::of(1),
                        "https://example.com/audio");
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Thesis("T-BLANK-DEGREE", "Title", "University", " \t ",
                     "Supervisor", "Publisher", 2024);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Thesis("T-BLANK-SUPERVISOR", "Title", "University", "MSc",
                     " \n ", "Publisher", 2024);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Book("B-BAD-EDITION", "Title", {}, "ISBN", "Publisher", 2024,
                   Money::of(1), 0);
    }));

    // Adding holdings must be safe at the integer boundary and atomic on failure.
    Catalog holdingsCatalog;
    holdingsCatalog.emplace<Book>(
        "H1", "Holdings Boundary", std::vector<std::string>{"A"},
        "ISBN-H1", "Publisher", 2024, Money::of(1));
    holdingsCatalog.addHoldings("H1", std::numeric_limits<int>::max());
    ++g_checks;
    assert(holdingsCatalog.holdings("H1") == std::numeric_limits<int>::max());
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        holdingsCatalog.addHoldings("H1", 1);
    }));
    ++g_checks;
    assert(holdingsCatalog.holdings("H1") == std::numeric_limits<int>::max());
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        holdingsCatalog.addHoldings("H1", std::numeric_limits<int>::min());
    }));
    ++g_checks;
    assert(holdingsCatalog.holdings("H1") == std::numeric_limits<int>::max());

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Budget(Money::fromMinor(-1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        Budget b(Money::of(100));
        b.setQuota(ResourceCategory::Book, {-1, Money::of(10)});
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        Budget b(Money::of(100));
        b.setQuota(ResourceCategory::Book, {1, Money::fromMinor(-1)});
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        Budget b(Money::of(100));
        b.setQuota(ResourceCategory::Book, {1, Money::of(10), -2});
    }));
    const auto invalidCategory = static_cast<ResourceCategory>(999);
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        Budget b(Money::of(100));
        b.setQuota(invalidCategory, {1, Money::of(10)});
    }));
    Budget categoryBudget(Money::of(100));
    ++g_checks;
    assert(!categoryBudget.check(invalidCategory, 1, Money::of(1)).empty());
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        categoryBudget.commit(invalidCategory, 1, Money::of(1));
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        categoryBudget.removeQuota(invalidCategory);
    }));

    ++g_checks;
    assert(categoryBudget.spent() == Money::of(0));


    // Budgets must not combine or subtract unlike currencies.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        Budget badBudget(Money::of(100));
        badBudget.setQuota(ResourceCategory::Book, {1, Money::of(100, 0, "USD")});
    }));
    Budget usdBudget(Money::of(100, 0, "USD"));
    usdBudget.setQuota(ResourceCategory::Book, {5, Money::of(100, 0, "USD")});
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([&]() {
        usdBudget.commit(ResourceCategory::Book, 1, Money::of(10));
    }));
    ++g_checks;
    assert(usdBudget.spent() == Money::of(0, 0, "USD"));

    // Year-end rollover must keep the budget's currency rather than defaulting to INR.
    usdBudget.commit(ResourceCategory::Book, 1, Money::of(25, 0, "USD"));
    const Budget nextUsdYear = usdBudget.rollover(50);
    ++g_checks;
    assert(nextUsdYear.total() == Money::of(37, 50, "USD"));
    ++g_checks;
    assert(nextUsdYear.total().currency() == "USD");


    // Currency survives a save/load round-trip, including platform fees.
    Catalog usdCatalog;
    usdCatalog.emplace<ElectronicResource>(
        "USD-R", "USD Database", "Publisher", 2024,
        Money::of(10, 0, "USD"), "https://example.com/usd",
        LicenseModel::Perpetual, Money::of(5, 0, "USD"));
    usdCatalog.addHoldings("USD-R", 3);
    std::ostringstream usdSerialized;
    usdCatalog.save(usdSerialized);
    std::istringstream usdInput(usdSerialized.str());
    Catalog usdRestored = Catalog::load(usdInput);
    const auto* usdResource =
        dynamic_cast<const ElectronicResource*>(usdRestored.find("USD-R"));
    ++g_checks;
    assert(usdResource != nullptr);
    ++g_checks;
    assert(usdResource->unitPrice() == Money::of(10, 0, "USD"));
    ++g_checks;
    assert(usdResource->platformFee() == Money::of(5, 0, "USD"));
    ++g_checks;
    assert(usdRestored.holdings("USD-R") == 3);

    Budget usdPurchaseBudget(Money::of(100, 0, "USD"));
    AcquisitionManager usdAcquisitions(usdRestored, usdPurchaseBudget);
    const auto& usdOrder = usdAcquisitions.purchase("USD-R", 1);
    ++g_checks;
    assert(usdOrder.cost == Money::of(15, 0, "USD"));
    ++g_checks;
    assert(usdPurchaseBudget.spent() == Money::of(15, 0, "USD"));

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)ElectronicResource("USD-BAD-FEE", "Bad Fee", "Publisher", 2024,
            Money::of(10, 0, "USD"), "https://example.com/bad-fee",
            LicenseModel::Perpetual, Money::of(1, 0, "INR"));
    }));

    // The default zero fee is normalized to the price currency.
    ElectronicResource defaultUsdFee(
        "USD-DEFAULT", "USD Resource", "Publisher", 2024,
        Money::of(10, 0, "USD"), "https://example.com/default-usd");
    ++g_checks;
    assert(defaultUsdFee.platformFee() == Money::of(0, 0, "USD"));

    // Older INR-only files remain readable for backward compatibility.
    std::istringstream legacyInput(
        "BOOK \"LEGACY\" \"Legacy Book\" \"Publisher\" 2020 123 "
        "\"ISBN-LEGACY\" 1 Paperback 1 \"Author\" 4");
    Catalog legacy = Catalog::load(legacyInput);
    ++g_checks;
    assert(legacy.find("LEGACY") != nullptr);
    ++g_checks;
    assert(legacy.get("LEGACY").unitPrice() == Money::fromMinor(123));
    ++g_checks;
    assert(legacy.holdings("LEGACY") == 4);

    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        (void)Thesis("T-BAD", "Title", "   ", "M.Tech", "Supervisor", "Publisher", 2024);
    }));

    // Reject hostile/malformed persistence metadata before allocating huge vectors.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream bad(
            "BOOK \"B\" \"Title\" \"Publisher\" 2024 0 "
            "\"ISBN\" 1 Paperback 100001");
        (void)Catalog::load(bad);
    }));

    // Persistence expectation handling: unsupported versions, unknown type
    // tags, negative holdings, and truncated records must throw explicitly.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream badVersion("CATALOG_V2 99");
        (void)Catalog::load(badVersion);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream unknown(
            "NOT_A_RESOURCE \"B\" \"Title\" \"Publisher\" 2024 0");
        (void)Catalog::load(unknown);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream negativeHoldings(
            "BOOK \"NEG\" \"Title\" \"Publisher\" 2024 100 "
            "\"ISBN\" 1 Paperback 1 \"Author\" -1");
        (void)Catalog::load(negativeHoldings);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream truncated("BOOK \"B\" \"Title\"");
        (void)Catalog::load(truncated);
    }));
    ++g_checks;
    assert(throwsExpected<DuplicateIdError>([]() {
        std::istringstream duplicateIds(
            "BOOK \\\"DUP\\\" \\\"First\\\" \\\"Publisher\\\" 2024 100 \\\"ISBN-1\\\" 1 Paperback 1 \\\"A\\\" 0 "
            "BOOK \\\"DUP\\\" \\\"Second\\\" \\\"Publisher\\\" 2024 100 \\\"ISBN-2\\\" 1 Paperback 1 \\\"A\\\" 0");
        (void)Catalog::load(duplicateIds);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream truncatedMagazine(
            "CATALOG_V2 2 MAGAZINE \\\"M\\\" \\\"Title\\\" \\\"Publisher\\\" 2024 100 \\\"INR\\\" \\\"ISSN\\\" 12");
        (void)Catalog::load(truncatedMagazine);
    }));
    std::istringstream emptyCatalogInput("");
    Catalog emptyCatalog = Catalog::load(emptyCatalogInput);
    ++g_checks;
    assert(emptyCatalog.empty());
    // Persisted enum/boolean and Magazine-specific metadata must be validated.
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream badEbook(
            "CATALOG_V2 2 EBOOK \"E\" \"Title\" \"Publisher\" 2024 100 \"INR\" "
            "\"ISBN\" \"https://example.com/e\" \"PDF\" 2 \"Perpetual\" "
            "0 \"INR\" 0 \"Author\" 0");
        (void)Catalog::load(badEbook);
    }));
    ++g_checks;
    assert(throwsExpected<std::invalid_argument>([]() {
        std::istringstream badMagazine(
            "CATALOG_V2 2 MAGAZINE \"M\" \"Title\" \"Publisher\" 2024 100 \"INR\" "
            "\"ISSN\" 12 1 -1 \"INR\" 0");
        (void)Catalog::load(badMagazine);
    }));
}


static void testAcquisitionInputSafety() {
    // A holdings overflow must be rejected before spending budget.
    Catalog holdingsCatalog;
    holdingsCatalog.emplace<Book>(
        "HARD-HOLD", "Holdings Safety", std::vector<std::string>{"A"},
        "ISBN-HARD-HOLD", "Publisher", 2024, Money::of(1));
    holdingsCatalog.addHoldings("HARD-HOLD", std::numeric_limits<int>::max() - 1);
    Budget holdingsBudget(Money::of(100));
    AcquisitionManager holdingsAcq(holdingsCatalog, holdingsBudget);

    std::string reason;
    ++g_checks;
    assert(!holdingsAcq.canPurchase("HARD-HOLD", 2, &reason));
    ++g_checks;
    assert(reason.find("holdings would overflow") != std::string::npos);
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)holdingsAcq.purchase("HARD-HOLD", 2);
    }));
    ++g_checks;
    assert(holdingsBudget.spent() == Money::of(0));
    ++g_checks;
    assert(holdingsCatalog.holdings("HARD-HOLD") == std::numeric_limits<int>::max() - 1);

    const auto rejectedNormal = holdingsAcq.processBatch({{"HARD-HOLD", 2}});
    ++g_checks;
    assert(rejectedNormal.size() == 1 && !rejectedNormal[0].approved);
    ++g_checks;
    assert(holdingsBudget.spent() == Money::of(0));
    ++g_checks;
    assert(holdingsCatalog.holdings("HARD-HOLD") == std::numeric_limits<int>::max() - 1);

    // Individually valid requests can overflow combined holdings in an
    // all-or-nothing batch. Neither request may be committed.
    const auto rejectedAtomic = holdingsAcq.processBatch(
        {{"HARD-HOLD", 1}, {"HARD-HOLD", 1}}, true);
    ++g_checks;
    assert(rejectedAtomic.size() == 2);
    ++g_checks;
    assert(!rejectedAtomic[0].approved && !rejectedAtomic[1].approved);
    ++g_checks;
    assert(rejectedAtomic[1].reason.find("holdings would overflow") != std::string::npos);
    ++g_checks;
    assert(holdingsBudget.spent() == Money::of(0));
    ++g_checks;
    assert(holdingsCatalog.holdings("HARD-HOLD") == std::numeric_limits<int>::max() - 1);

    // A positive quantity may still overflow the Money representation.
    // canPurchase and processBatch must report rejection instead of leaking
    // an exception or partially mutating state.
    using Limits = std::numeric_limits<std::int64_t>;
    Catalog priceCatalog;
    priceCatalog.emplace<Book>(
        "BIG-PRICE", "Price Safety", std::vector<std::string>{"A"},
        "ISBN-BIG-PRICE", "Publisher", 2024,
        Money::fromMinor(Limits::max() / 2));
    Budget priceBudget(Money::fromMinor(Limits::max()));
    AcquisitionManager priceAcq(priceCatalog, priceBudget);

    ++g_checks;
    assert(!priceAcq.canPurchase("BIG-PRICE", 3, &reason));
    ++g_checks;
    assert(reason.find("overflow") != std::string::npos);
    const auto overflowBatch = priceAcq.processBatch({{"BIG-PRICE", 3}});
    ++g_checks;
    assert(overflowBatch.size() == 1 && !overflowBatch[0].approved);
    ++g_checks;
    assert(overflowBatch[0].reason.find("overflow") != std::string::npos);
    ++g_checks;
    assert(throwsExpected<std::overflow_error>([&]() {
        (void)priceAcq.purchase("BIG-PRICE", 3);
    }));
    ++g_checks;
    assert(priceBudget.spent() == Money::fromMinor(0));
    ++g_checks;
    assert(priceCatalog.holdings("BIG-PRICE") == 0);

    // The all-or-nothing path must handle a pricing overflow as a normal
    // rejection, produce a record, and leave all real state untouched.
    const auto atomicOverflow = priceAcq.processBatch({{"BIG-PRICE", 3}}, true);
    ++g_checks;
    assert(atomicOverflow.size() == 1 && !atomicOverflow[0].approved);
    ++g_checks;
    assert(atomicOverflow[0].reason.find("overflow") != std::string::npos);
    ++g_checks;
    assert(priceBudget.spent() == Money::fromMinor(0));
    ++g_checks;
    assert(priceCatalog.holdings("BIG-PRICE") == 0);
}

int main() {
    testJournal();
    testMagazine();
    testMoney();
    testResourcesAndCost();
    testCatalog();
    testBudget();
    testAcquisition();
    testEBook();
    testAudioBookAndThesis();
    testBulkDiscounts();
    testTaxes();
    testTitleQuota();
    testCancellation();
    testDepartmentBudgets();
    testYearEndRollover();
    testAllOrNothingBatch();
    testPriorityBatchOrdering();
    testVendors();
    testCatalogueSearchAndPersistence();
    testLending();
    testMoneyCurrencies();
    testExpectationHandling();
    testInputHardening();
    testAcquisitionInputSafety();

    std::cout << g_checks << "/" << g_checks
              << " checks passed (assert-based tests)\n";

    return 0;
}
