#pragma once
// AcquisitionManager: turns purchase requests into orders, enforcing the
// Budget's quotas, updating Catalog holdings and keeping an order history.

#include <iosfwd>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "bookmgmt/Budget.h"
#include "bookmgmt/Catalog.h"

namespace bookmgmt {

struct TaxRates {
    int printPercent = 0;
    int electronicPercent = 0;
};

struct PurchaseRequest {
    std::string resourceId;
    int quantity;  // copies for print, seats for electronic
    std::string department = {};
    int priority = 0;  // higher values are processed first; ties keep input order
};

struct VendorOffer {
    std::string vendor;
    Money price;
};

struct PurchaseRecord {
    int orderNo;
    std::string resourceId;
    std::string title;
    ResourceCategory category;
    int quantity;
    Money preTaxCost;
    Money tax;
    Money cost;
    bool approved;
    std::string reason;
    bool isCancellation = false;
    int relatedOrderNo = 0;
    std::string department;
    std::string vendor;
};

class AcquisitionManager {
public:
    AcquisitionManager(Catalog& catalog, Budget& budget);

    // Price of a request before tax, without buying anything.
    Money quote(const std::string& id, int quantity) const;

    // True if the purchase would be approved; if not, `reason` explains why.
    bool canPurchase(const std::string& id, int quantity,
                     std::string* reason = nullptr) const;

    // Q12: register or update a vendor offer for a title. The first argument
    // may be either a resource id or a title; offers are stored by title so
    // different resource ids with the same title share the same vendor list.
    void addVendor(const std::string& resourceIdOrTitle,
                   const std::string& vendor,
                   Money price);

    // Returns the registered vendor offers for a resource id or title.
    std::vector<VendorOffer> vendorOffers(
        const std::string& resourceIdOrTitle) const;

    // Returns the cheapest registered offer, or std::nullopt if no offer
    // exists for the requested resource/title.
    std::optional<VendorOffer> cheapestVendor(
        const std::string& resourceIdOrTitle) const;

    // Department-specific version. An empty department uses the default budget.
    bool canPurchase(const std::string& department,
                     const std::string& id,
                     int quantity,
                     std::string* reason = nullptr) const;

    // Buys immediately using the default budget.
    const PurchaseRecord& purchase(const std::string& id, int quantity);

    // Buys immediately using the named department's budget.
    const PurchaseRecord& purchase(const std::string& department,
                                    const std::string& id,
                                    int quantity);

    // Cancel an approved purchase. The original purchase record remains in
    // history and a separate cancellation record is appended.
    const PurchaseRecord& cancel(int orderNo);

    // Processes requests in order. With allOrNothing=false, each request is
    // evaluated independently as in the original interface.
    // With allOrNothing=true, the whole batch is pre-checked first; if any
    // request would be rejected, no purchase or budget/holding update occurs.
    std::vector<PurchaseRecord> processBatch(
        const std::vector<PurchaseRequest>& reqs,
        bool allOrNothing = false);

    const std::vector<PurchaseRecord>& history() const { return history_; }
    Money totalSpent() const;

    void printReport(std::ostream& os) const;

    // Q6: configurable print/electronic tax rates.
    void setTaxRates(TaxRates rates);
    TaxRates taxRates() const { return taxRates_; }

    // Q9: independent department budgets.
    void setDepartmentBudget(const std::string& department, Budget budget);
    Budget& departmentBudget(const std::string& department);
    const Budget& departmentBudget(const std::string& department) const;

private:
    Budget& budgetFor(const std::string& department);
    const Budget& budgetFor(const std::string& department) const;

    PurchaseRecord& record(
        const Resource* r,
        const std::string& id,
        int qty,
        Money preTaxCost,
        Money tax,
        Money cost,
        bool approved,
        std::string reason,
        bool isCancellation = false,
        int relatedOrderNo = 0,
        std::string department = {},
        std::string vendor = {});

    Money taxFor(const Resource& resource, Money preTaxCost) const;

    std::string vendorKey(const std::string& resourceIdOrTitle) const;
    const VendorOffer* cheapestVendorFor(const Resource& resource) const;
    Money costForVendorPrice(const Resource& resource,
                             int quantity,
                             Money pricePerUnit) const;
    Money selectedCost(const Resource& resource, int quantity,
                      std::string* vendor = nullptr) const;

    Catalog& catalog_;
    Budget& budget_;
    std::map<std::string, Budget> departmentBudgets_;
    std::vector<PurchaseRecord> history_;
    TaxRates taxRates_;
    std::map<std::string, std::vector<VendorOffer>> vendorOffers_;
    int nextOrderNo_ = 1;
};

}  // namespace bookmgmt
