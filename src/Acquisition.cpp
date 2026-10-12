#include "bookmgmt/Acquisition.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

#include "bookmgmt/Exceptions.h"
#include "bookmgmt/Book.h"
#include "bookmgmt/ElectronicResource.h"
#include "bookmgmt/MT26009_Journal.h"
#include "bookmgmt/MT26009_Magazine.h"

namespace bookmgmt {

namespace {

bool isBlank(const std::string& value) {
    for (unsigned char ch : value) {
        if (!std::isspace(ch)) return false;
    }
    return true;
}

}  // namespace

AcquisitionManager::AcquisitionManager(Catalog& catalog, Budget& budget)
    : catalog_(catalog), budget_(budget) {}

std::string AcquisitionManager::vendorKey(
    const std::string& resourceIdOrTitle) const {

    if (const Resource* r = catalog_.find(resourceIdOrTitle)) {
        return r->title();
    }

    return resourceIdOrTitle;
}

void AcquisitionManager::addVendor(
    const std::string& resourceIdOrTitle,
    const std::string& vendor,
    Money price) {

    if (isBlank(resourceIdOrTitle)) {
        throw std::invalid_argument(
            "resource id or title must not be empty"
        );
    }

    if (isBlank(vendor)) {
        throw std::invalid_argument(
            "vendor name must not be empty"
        );
    }

    if (price.isNegative()) {
        throw std::invalid_argument(
            "vendor price must not be negative"
        );
    }

    const std::string key = vendorKey(resourceIdOrTitle);
    const std::string& currency = price.currency();

    // When the key identifies a catalogue resource or title, vendor prices
    // must use the same currency as the library's listed unit prices.
    if (const Resource* resource = catalog_.find(resourceIdOrTitle)) {
        if (resource->unitPrice().currency() != currency) {
            throw std::invalid_argument("vendor price currency must match resource currency");
        }
    } else {
        for (const Resource* titleResource : catalog_.all()) {
            if (titleResource->title() == key &&
                titleResource->unitPrice().currency() != currency) {
                throw std::invalid_argument("vendor price currency must match resource currency");
            }
        }
    }

    auto& offers = vendorOffers_[key];

    for (auto& offer : offers) {
        if (offer.price.currency() != currency) {
            throw std::invalid_argument("all vendor offers for a title must use the same currency");
        }
        if (offer.vendor == vendor) {
            offer.price = price;
            return;
        }
    }

    offers.push_back(VendorOffer{vendor, price});
}

std::vector<VendorOffer> AcquisitionManager::vendorOffers(
    const std::string& resourceIdOrTitle) const {

    const auto it = vendorOffers_.find(vendorKey(resourceIdOrTitle));
    if (it == vendorOffers_.end()) {
        return {};
    }

    return it->second;
}

std::optional<VendorOffer> AcquisitionManager::cheapestVendor(
    const std::string& resourceIdOrTitle) const {

    const auto offers = vendorOffers(resourceIdOrTitle);
    if (offers.empty()) {
        return std::nullopt;
    }

    const VendorOffer* cheapest = &offers.front();
    for (const auto& offer : offers) {
        if (offer.price < cheapest->price) {
            cheapest = &offer;
        }
    }

    return *cheapest;
}

const VendorOffer* AcquisitionManager::cheapestVendorFor(
    const Resource& resource) const {

    const auto it = vendorOffers_.find(resource.title());
    if (it == vendorOffers_.end() || it->second.empty()) {
        return nullptr;
    }

    const VendorOffer* cheapest = &it->second.front();
    for (const auto& offer : it->second) {
        if (offer.price < cheapest->price) {
            cheapest = &offer;
        }
    }

    return cheapest;
}

Money AcquisitionManager::costForVendorPrice(
    const Resource& resource,
    int quantity,
    Money pricePerUnit) const {

    if (quantity <= 0) {
        throw std::invalid_argument("quantity must be positive");
    }

    if (resource.isDigital()) {
        const auto* electronic =
            dynamic_cast<const ElectronicResource*>(&resource);
        const Money platformFee =
            electronic ? electronic->platformFee()
                        : Money::fromMinor(0, pricePerUnit.currency());

        const int fullPriceSeats = quantity < 50 ? quantity : 50;
        const int discountedSeats = quantity > 50 ? quantity - 50 : 0;

        Money total = platformFee + pricePerUnit * fullPriceSeats;
        if (discountedSeats > 0) {
            total += (pricePerUnit * discountedSeats).percentOf(50);
        }
        return total;
    }

    Money total = pricePerUnit * quantity;

    if (resource.category() == ResourceCategory::Book) {
        const auto* book = dynamic_cast<const Book*>(&resource);
        if (book && book->binding() == Binding::Hardcover) {
            total += total.percentOf(20);
        }
    } else if (resource.category() == ResourceCategory::Magazine) {
        const auto* magazine = dynamic_cast<const Magazine*>(&resource);
        if (magazine) {
            total *= magazine->subscriptionYears();
            total += magazine->postagePerIssue() *
                     magazine->issuesPerYear() *
                     magazine->subscriptionYears() * quantity;
        }
    } else if (resource.category() == ResourceCategory::Journal) {
        const auto* journal = dynamic_cast<const Journal*>(&resource);
        if (journal) {
            total *= journal->subscriptionYears();
        }
    }

    // Apply bulk discount to the full print cost including Magazine postage.
    if (quantity >= 10) {
        total = total.percentOf(90);
    }

    return total;
}

Money AcquisitionManager::selectedCost(
    const Resource& resource,
    int quantity,
    std::string* vendor) const {

    const VendorOffer* offer = cheapestVendorFor(resource);
    if (!offer) {
        if (vendor) {
            vendor->clear();
        }
        return resource.costFor(quantity);
    }

    if (vendor) {
        *vendor = offer->vendor;
    }

    return costForVendorPrice(resource, quantity, offer->price);
}

Money AcquisitionManager::quote(const std::string& id, int quantity) const {
    const Resource& resource = catalog_.get(id);
    return selectedCost(resource, quantity);
}

Money AcquisitionManager::taxFor(const Resource& resource, Money preTaxCost) const {
    const int percent = resource.isDigital()
        ? taxRates_.electronicPercent
        : taxRates_.printPercent;

    if (percent == 0) {
        return Money::fromMinor(0, preTaxCost.currency());
    }

    return preTaxCost.percentOf(percent);
}

void AcquisitionManager::setTaxRates(TaxRates rates) {
    if (rates.printPercent < 0 || rates.electronicPercent < 0) {
        throw std::invalid_argument("tax rates must not be negative");
    }

    taxRates_ = rates;
}

Budget& AcquisitionManager::budgetFor(const std::string& department) {
    if (department.empty()) {
        return budget_;
    }

    auto it = departmentBudgets_.find(department);
    if (it == departmentBudgets_.end()) {
        throw std::invalid_argument(
            "department budget not found: " + department
        );
    }

    return it->second;
}

const Budget& AcquisitionManager::budgetFor(
    const std::string& department) const {

    if (department.empty()) {
        return budget_;
    }

    auto it = departmentBudgets_.find(department);
    if (it == departmentBudgets_.end()) {
        throw std::invalid_argument(
            "department budget not found: " + department
        );
    }

    return it->second;
}

void AcquisitionManager::setDepartmentBudget(
    const std::string& department,
    Budget budget) {

    if (isBlank(department)) {
        throw std::invalid_argument(
            "department name must not be empty or whitespace"
        );
    }

    departmentBudgets_.insert_or_assign(
        department,
        std::move(budget)
    );
}

Budget& AcquisitionManager::departmentBudget(
    const std::string& department) {

    if (isBlank(department)) {
        throw std::invalid_argument(
            "department name must not be empty or whitespace"
        );
    }

    return budgetFor(department);
}

const Budget& AcquisitionManager::departmentBudget(
    const std::string& department) const {

    if (isBlank(department)) {
        throw std::invalid_argument(
            "department name must not be empty or whitespace"
        );

    }

    return budgetFor(department);
}

bool AcquisitionManager::canPurchase(
    const std::string& id,
    int quantity,
    std::string* reason) const {

    return canPurchase("", id, quantity, reason);
}

bool AcquisitionManager::canPurchase(
    const std::string& department,
    const std::string& id,
    int quantity,
    std::string* reason) const {

    std::string why;

    if (const Resource* r = catalog_.find(id)) {
        if (quantity <= 0) {
            why = "quantity must be positive";
        } else {
            try {
                const int currentHoldings = catalog_.holdings(id);
                if (quantity > std::numeric_limits<int>::max() - currentHoldings) {
                    why = "catalogue holdings would overflow";
                } else {
                    const Money preTaxCost = selectedCost(*r, quantity);
                    const Money tax = taxFor(*r, preTaxCost);
                    const Money cost = preTaxCost + tax;
                    why = budgetFor(department).check(
                        r->category(), quantity, cost, r->title()
                    );
                }
            } catch (const std::exception& e) {
                why = e.what();
            }
        }
    } else {
        why = "resource not found: " + id;
    }

    if (reason) {
        *reason = why;
    }

    return why.empty();
}

PurchaseRecord& AcquisitionManager::record(
    const Resource* r,
    const std::string& id,
    int qty,
    Money preTaxCost,
    Money tax,
    Money cost,
    bool approved,
    std::string reason,
    bool isCancellation,
    int relatedOrderNo,
    std::string department,
    std::string vendor) {

    history_.push_back(PurchaseRecord{
        nextOrderNo_++,
        id,
        r ? r->title() : std::string("(unknown)"),
        r ? r->category() : ResourceCategory::Book,
        qty,
        preTaxCost,
        tax,
        cost,
        approved,
        std::move(reason),
        isCancellation,
        relatedOrderNo,
        std::move(department),
        std::move(vendor)
    });

    return history_.back();
}

const PurchaseRecord& AcquisitionManager::purchase(
    const std::string& id,
    int quantity) {

    return purchase("", id, quantity);
}

const PurchaseRecord& AcquisitionManager::purchase(
    const std::string& department,
    const std::string& id,
    int quantity) {

    const Resource& r = catalog_.get(id);
    std::string vendor;
    const Money preTaxCost = selectedCost(r, quantity, &vendor);
    const Money tax = taxFor(r, preTaxCost);
    const Money cost = preTaxCost + tax;
    const int currentHoldings = catalog_.holdings(id);
    if (quantity > std::numeric_limits<int>::max() - currentHoldings) {
        throw std::overflow_error("catalogue holdings would overflow");
    }

    Budget& targetBudget = budgetFor(department);
    targetBudget.commit(
        r.category(),
        quantity,
        cost,
        r.title()
    );

    catalog_.addHoldings(id, quantity);

    return record(
        &r,
        id,
        quantity,
        preTaxCost,
        tax,
        cost,
        true,
        {},
        false,
        0,
        department,
        vendor
    );
}

const PurchaseRecord& AcquisitionManager::cancel(int orderNo) {
    const PurchaseRecord* target = nullptr;

    for (const auto& order : history_) {
        if (order.orderNo == orderNo) {
            target = &order;
            break;
        }
    }

    if (!target) {
        throw std::invalid_argument(
            "order not found: " + std::to_string(orderNo)
        );
    }

    if (!target->approved || target->isCancellation) {
        throw std::invalid_argument(
            "only an approved purchase can be cancelled"
        );
    }
    for (const auto& order : history_) {
        if (order.isCancellation && order.relatedOrderNo == orderNo) {
            throw std::invalid_argument("order has already been cancelled");
        }
    }

    // Copy all values before appending a new history record because push_back
    // may reallocate history_ and invalidate references into the vector.
    const std::string resourceId = target->resourceId;
    const std::string title = target->title;
    const ResourceCategory category = target->category;
    const int quantity = target->quantity;
    const Money preTaxCost = target->preTaxCost;
    const Money tax = target->tax;
    const Money cost = target->cost;
    const std::string department = target->department;

    const Resource& resource = catalog_.get(resourceId);
    if (catalog_.holdings(resourceId) < quantity) {
        throw std::invalid_argument(
            "cannot cancel order: catalogue holdings are below the original quantity"
        );
    }
    Budget& targetBudget = budgetFor(department);

    targetBudget.refund(
        category,
        quantity,
        cost,
        title
    );

    catalog_.addHoldings(resourceId, -quantity);

    return record(
        &resource,
        resourceId,
        quantity,
        preTaxCost,
        tax,
        cost,
        true,
        {},
        true,
        orderNo,
        department
    );
}

std::vector<PurchaseRecord> AcquisitionManager::processBatch(
    const std::vector<PurchaseRequest>& reqs,
    bool allOrNothing) {

    // Copy and stably sort requests by descending priority. Every batch mode
    // uses this same order for validation, simulated commits, results, and history.
    std::vector<PurchaseRequest> orderedRequests = reqs;
    std::stable_sort(
        orderedRequests.begin(), orderedRequests.end(),
        [](const PurchaseRequest& left, const PurchaseRequest& right) {
            return left.priority > right.priority;
        });

    std::vector<PurchaseRecord> results;
    results.reserve(orderedRequests.size());

    if (!allOrNothing) {
        for (const auto& req : orderedRequests) {
            const Resource* r = catalog_.find(req.resourceId);
            Money preTaxCost;
            Money tax;
            Money cost;
            std::string why;

            if (!r) {
                why = "resource not found: " + req.resourceId;
            } else if (req.quantity <= 0) {
                why = "quantity must be positive";
            } else {
                try {
                    const int currentHoldings = catalog_.holdings(req.resourceId);
                    if (req.quantity > std::numeric_limits<int>::max() - currentHoldings) {
                        why = "catalogue holdings would overflow";
                    } else {
                        preTaxCost = selectedCost(*r, req.quantity);
                        tax = taxFor(*r, preTaxCost);
                        cost = preTaxCost + tax;
                        why = budgetFor(req.department).check(
                            r->category(), req.quantity, cost, r->title()
                        );
                    }
                } catch (const std::exception& e) {
                    why = e.what();
                }
            }

            if (why.empty()) {
                results.push_back(
                    purchase(req.department, req.resourceId, req.quantity)
                );
            } else {
                results.push_back(
                    record(
                        r,
                        req.resourceId,
                        req.quantity,
                        preTaxCost,
                        tax,
                        cost,
                        false,
                        why,
                        false,
                        0,
                        req.department
                    )
                );
            }
        }

        return results;
    }

    if (orderedRequests.empty()) {
        return results;
    }

    // Q11: validate all named departments before budget simulation.  This
    // makes a missing department an immediate batch-level failure even when
    // an earlier request would also fail for a budget-related reason.
    for (std::size_t i = 0; i < orderedRequests.size(); ++i) {
        const auto& req = orderedRequests[i];
        if (!req.department.empty() &&
            departmentBudgets_.find(req.department) == departmentBudgets_.end()) {
            for (std::size_t j = 0; j < orderedRequests.size(); ++j) {
                const auto& rejected = orderedRequests[j];
                const Resource* r = catalog_.find(rejected.resourceId);
                Money preTaxCost;
                Money tax;
                Money cost;

                if (r && rejected.quantity > 0) {
                    try {
                        preTaxCost = selectedCost(*r, rejected.quantity);
                        tax = taxFor(*r, preTaxCost);
                        cost = preTaxCost + tax;
                    } catch (const std::exception&) {
                        // The batch is rejected below even if a diagnostic quote overflows.
                    }
                }

                std::string why;
                if (j == i) {
                    why = "department budget not found: " + req.department;
                } else {
                    why =
                        "all-or-nothing batch rejected: no purchases made; "
                        "request " +
                        std::to_string(i + 1) +
                        " failed: department budget not found: " +
                        req.department;
                }

                results.push_back(
                    record(
                        r,
                        rejected.resourceId,
                        rejected.quantity,
                        preTaxCost,
                        tax,
                        cost,
                        false,
                        std::move(why),
                        false,
                        0,
                        rejected.department
                    )
                );
            }

            return results;
        }
    }

    // Preflight against copies of all affected budgets.  The simulated
    // commits account for interactions between requests in the same batch
    // without changing real budgets or holdings.
    Budget simulatedDefault = budget_;
    std::map<std::string, Budget> simulatedDepartments = departmentBudgets_;

    std::size_t failureIndex = orderedRequests.size();
    std::string failureReason;
    std::map<std::string, std::int64_t> projectedHoldings;

    for (std::size_t i = 0; i < orderedRequests.size(); ++i) {
        const auto& req = orderedRequests[i];
        const Resource* r = catalog_.find(req.resourceId);

        if (!r) {
            failureIndex = i;
            failureReason = "resource not found: " + req.resourceId;
            break;
        }

        if (req.quantity <= 0) {
            failureIndex = i;
            failureReason = "quantity must be positive";
            break;
        }

        std::int64_t currentHoldings = catalog_.holdings(req.resourceId);
        const auto projected = projectedHoldings.find(req.resourceId);
        if (projected != projectedHoldings.end()) {
            currentHoldings = projected->second;
        }
        if (req.quantity > std::numeric_limits<int>::max() - currentHoldings) {
            failureIndex = i;
            failureReason = "catalogue holdings would overflow";
            break;
        }
        projectedHoldings[req.resourceId] = currentHoldings + req.quantity;

        Money preTaxCost = Money::fromMinor(0, r->unitPrice().currency());
        Money tax = Money::fromMinor(0, r->unitPrice().currency());
        Money cost = Money::fromMinor(0, r->unitPrice().currency());
        try {
            preTaxCost = selectedCost(*r, req.quantity);
            tax = taxFor(*r, preTaxCost);
            cost = preTaxCost + tax;
        } catch (const std::exception& e) {
            failureIndex = i;
            failureReason = e.what();
            break;
        }

        Budget* simulatedBudget = &simulatedDefault;

        if (!req.department.empty()) {
            auto it = simulatedDepartments.find(req.department);
            if (it == simulatedDepartments.end()) {
                failureIndex = i;
                failureReason =
                    "department budget not found: " + req.department;
                break;
            }
            simulatedBudget = &it->second;
        }

        const std::string why = simulatedBudget->check(
            r->category(),
            req.quantity,
            cost,
            r->title()
        );

        if (!why.empty()) {
            failureIndex = i;
            failureReason = why;
            break;
        }

        simulatedBudget->commit(
            r->category(),
            req.quantity,
            cost,
            r->title()
        );
    }

    // Every request is rejected as part of the failed atomic batch. The
    // underlying failure is preserved on the request that caused the
    // preflight to fail; the other requests explain that the whole batch was
    // aborted. No real budget or catalogue holdings have been changed here.
    if (failureIndex != orderedRequests.size()) {
        for (std::size_t i = 0; i < orderedRequests.size(); ++i) {
            const auto& req = orderedRequests[i];
            const Resource* r = catalog_.find(req.resourceId);
            Money preTaxCost;
            Money tax;
            Money cost;

            if (r && req.quantity > 0) {
                try {
                    preTaxCost = selectedCost(*r, req.quantity);
                    tax = taxFor(*r, preTaxCost);
                    cost = preTaxCost + tax;
                } catch (const std::exception&) {
                    // A diagnostic quote should never prevent rejection records.
                }
            }

            std::string why;
            if (i == failureIndex) {
                why = failureReason;
            } else {
                why =
                    "all-or-nothing batch rejected: no purchases made; "
                    "request " +
                    std::to_string(failureIndex + 1) +
                    " failed: " +
                    failureReason;
            }

            results.push_back(
                record(
                    r,
                    req.resourceId,
                    req.quantity,
                    preTaxCost,
                    tax,
                    cost,
                    false,
                    std::move(why),
                    false,
                    0,
                    req.department
                )
            );
        }

        return results;
    }

    // Preflight succeeded, so the real execution should also succeed. At
    // this point we can use the existing purchase paths so the normal budget,
    // holdings and history logic remains in one place.
    for (const auto& req : orderedRequests) {
        results.push_back(
            purchase(req.department, req.resourceId, req.quantity)
        );
    }

    return results;
}

Money AcquisitionManager::totalSpent() const {
    Money sum;

    for (const auto& rec : history_) {
        if (rec.isCancellation) {
            sum -= rec.cost;
        } else if (rec.approved) {
            sum += rec.cost;
        }
    }

    return sum;
}

void AcquisitionManager::printReport(std::ostream& os) const {
    os << "Order history (" << history_.size() << " orders)\n";

    for (const auto& rec : history_) {
        os << "  #" << std::setw(3) << std::left << rec.orderNo << " "
           << (rec.isCancellation
                   ? "CANCELLATION"
                   : (rec.approved ? "APPROVED" : "REJECTED"))
           << "  " << std::setw(6) << rec.resourceId
           << " x" << std::setw(3) << rec.quantity
           << " pre-tax " << std::setw(10) << std::right
           << rec.preTaxCost.toString()
           << " tax " << std::setw(8) << rec.tax.toString()
           << " total " << std::setw(10) << rec.cost.toString()
           << std::left << "  " << rec.title;

        if (!rec.department.empty()) {
            os << "  [department: " << rec.department << "]";
        }

        if (!rec.vendor.empty()) {
            os << "  [vendor: " << rec.vendor << "]";
        }

        if (rec.isCancellation) {
            os << "\n        refund of order #" << rec.relatedOrderNo;
        } else if (!rec.approved) {
            os << "\n        reason: " << rec.reason;
        }

        os << "\n";
    }

    os << "Total spent: " << totalSpent() << "\n";
}

}  // namespace bookmgmt
