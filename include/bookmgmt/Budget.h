#pragma once
// Budget: an overall spending limit plus optional per-category purchase quotas.
//
// A quota can limit:
//   - number of units (copies/seats)
//   - amount of money spent
//   - number of different titles
//
// The title limit is optional. A value of -1 means there is no title limit.

#include <iosfwd>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "bookmgmt/Money.h"
#include "bookmgmt/Resource.h"

namespace bookmgmt {

struct Quota {
    int maxUnits;                 // maximum copies/seats
    Money maxSpend;               // maximum spending
    int maxTitles = -1;           // -1 means unlimited different titles
};

struct Usage {
    Usage() = default;
    explicit Usage(const std::string& currency)
        : spent(Money::fromMinor(0, currency)) {}

    int units = 0;
    Money spent;

    // Names of the different titles currently represented in purchases.
    std::set<std::string> titles;

    // Number of active purchases referring to each title.
    // This lets cancellation remove a title only when its last
    // corresponding purchase is cancelled.
    std::map<std::string, int> titleCounts;
};

class Budget {
public:
    explicit Budget(Money total);

    Money total() const { return total_; }
    Money spent() const { return spent_; }
    Money remaining() const { return total_ - spent_; }

    void setQuota(ResourceCategory c, Quota q);
    void removeQuota(ResourceCategory c);

    std::optional<Quota> quotaFor(ResourceCategory c) const;
    Usage usageFor(ResourceCategory c) const;

    // Remaining allowance in a category.
    // nullopt means no quota is set.
    std::optional<int> unitsRemaining(ResourceCategory c) const;
    std::optional<Money> spendRemaining(ResourceCategory c) const;

    // Remaining different-title allowance.
    // nullopt means there is no title quota.
    std::optional<int> titlesRemaining(ResourceCategory c) const;

    // Original interface.
    // These calls do not use a title quota.
    std::string check(
        ResourceCategory c,
        int units,
        Money cost) const;

    void commit(
        ResourceCategory c,
        int units,
        Money cost);

    // Q7 title-aware versions.
    std::string check(
        ResourceCategory c,
        int units,
        Money cost,
        const std::string& titleKey) const;

    void commit(
        ResourceCategory c,
        int units,
        Money cost,
        const std::string& titleKey);

    // Q8:
    // Refund a previously committed purchase.
    // This reverses units, spending and title usage.
    void refund(
        ResourceCategory c,
        int units,
        Money cost,
        const std::string& titleKey);

    // Q10: build next year's budget from this year's unspent amount.
    // The usage starts at zero, while the configured category quotas are kept.
    Budget rollover(int carryForwardPercent) const;

    // Q10: categories whose unit or spend quota is strictly above 80% used.
    std::vector<ResourceCategory> categoriesPast80Percent() const;

    // Q10: print a small report of categories past the 80% threshold.
    void printQuotaWarnings(std::ostream& os) const;

    void print(std::ostream& os) const;

private:
    enum class Failure {
        None,
        BadInput,
        Quota,
        Overall
    };

    Failure evaluate(
        ResourceCategory c,
        int units,
        Money cost,
        const std::string& titleKey,
        std::string& why) const;

    Money total_;
    Money spent_;

    std::map<ResourceCategory, Quota> quotas_;
    std::map<ResourceCategory, Usage> usage_;
};

}  // namespace bookmgmt