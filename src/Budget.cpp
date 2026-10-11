#include "bookmgmt/Budget.h"

#include <iomanip>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <vector>

#include "bookmgmt/Exceptions.h"

namespace bookmgmt {

namespace {

bool isValidCategory(ResourceCategory category) {
    switch (category) {
        case ResourceCategory::Book:
        case ResourceCategory::ElectronicResource:
        case ResourceCategory::Journal:
        case ResourceCategory::Magazine:
        case ResourceCategory::EBook:
        case ResourceCategory::AudioBook:
        case ResourceCategory::Thesis:
            return true;
    }
    return false;
}

// Categories displayed by Budget::print().
const ResourceCategory kAllCategories[] = {
    ResourceCategory::Book,
    ResourceCategory::ElectronicResource,
    ResourceCategory::Journal,
    ResourceCategory::Magazine,
    ResourceCategory::EBook,
    ResourceCategory::AudioBook,
    ResourceCategory::Thesis
};

}  // namespace

Budget::Budget(Money total)
    : total_(total), spent_(Money::fromMinor(0, total.currency())) {

    if (total_.isNegative()) {
        throw std::invalid_argument(
            "budget must not be negative"
        );
    }
}

void Budget::setQuota(ResourceCategory c, Quota q) {
    if (!isValidCategory(c)) {
        throw std::invalid_argument("invalid resource category for quota");
    }
    if (q.maxUnits < 0 ||
        q.maxSpend.isNegative() ||
        q.maxTitles < -1) {
        throw std::invalid_argument(
            "quota limits must not be negative"
        );
    }
    if (q.maxSpend.currency() != total_.currency()) {
        throw std::invalid_argument("quota currency must match budget currency");
    }

    quotas_[c] = q;
}

void Budget::removeQuota(ResourceCategory c) {
    if (!isValidCategory(c)) {
        throw std::invalid_argument("invalid resource category for quota removal");
    }
    quotas_.erase(c);
}

std::optional<Quota> Budget::quotaFor(ResourceCategory c) const {
    auto it = quotas_.find(c);

    if (it == quotas_.end()) {
        return std::nullopt;
    }

    return it->second;
}

Usage Budget::usageFor(ResourceCategory c) const {
    auto it = usage_.find(c);

    if (it == usage_.end()) {
        return Usage(total_.currency());
    }

    return it->second;
}

std::optional<int> Budget::unitsRemaining(
    ResourceCategory c) const {

    auto q = quotaFor(c);

    if (!q) {
        return std::nullopt;
    }

    return q->maxUnits - usageFor(c).units;
}

std::optional<Money> Budget::spendRemaining(
    ResourceCategory c) const {

    auto q = quotaFor(c);

    if (!q) {
        return std::nullopt;
    }

    return q->maxSpend - usageFor(c).spent;
}

std::optional<int> Budget::titlesRemaining(
    ResourceCategory c) const {

    auto q = quotaFor(c);

    if (!q || q->maxTitles < 0) {
        return std::nullopt;
    }

    return q->maxTitles -
           static_cast<int>(usageFor(c).titles.size());
}

Budget::Failure Budget::evaluate(
    ResourceCategory c,
    int units,
    Money cost,
    const std::string& titleKey,
    std::string& why) const {

    if (!isValidCategory(c)) {
        why = "invalid resource category";
        return Failure::BadInput;
    }

    if (units <= 0) {
        why = "quantity must be positive";
        return Failure::BadInput;
    }

    if (cost.currency() != total_.currency()) {
        why = "purchase cost currency must match budget currency";
        return Failure::BadInput;
    }

    if (cost.isNegative()) {
        why = "cost must not be negative";
        return Failure::BadInput;
    }

    const int currentUnits = usageFor(c).units;
    if (units > std::numeric_limits<int>::max() - currentUnits) {
        why = "category unit usage would overflow";
        return Failure::BadInput;
    }

    // Keep the original quota order:
    // 1. category unit quota
    // 2. category spend quota
    // Q7. different-title quota
    // 3. overall budget
    if (auto left = unitsRemaining(c);
        left && units > *left) {

        why = std::string(categoryName(c)) +
              " unit quota exceeded: requested " +
              std::to_string(units) +
              ", " +
              std::to_string(*left) +
              " remaining";

        return Failure::Quota;
    }

    if (auto left = spendRemaining(c);
        left && cost > *left) {

        why = std::string(categoryName(c)) +
              " spend quota exceeded: cost " +
              cost.toString() +
              ", " +
              left->toString() +
              " remaining";

        return Failure::Quota;
    }

    // A title already represented in this category does not consume
    // another different-title slot.
    if (!titleKey.empty()) {
        auto q = quotaFor(c);

        if (q && q->maxTitles >= 0) {
            const Usage u = usageFor(c);

            const bool isNewTitle =
                u.titles.find(titleKey) == u.titles.end();

            const int differentTitles =
                static_cast<int>(u.titles.size());

            if (isNewTitle &&
                differentTitles >= q->maxTitles) {

                why = std::string(categoryName(c)) +
                      " title quota exceeded: title " +
                      titleKey +
                      " would make " +
                      std::to_string(differentTitles + 1) +
                      " different titles, limit " +
                      std::to_string(q->maxTitles);

                return Failure::Quota;
            }
        }
    }

    if (cost > remaining()) {
        why = "overall budget exceeded: cost " +
              cost.toString() +
              ", " +
              remaining().toString() +
              " remaining";

        return Failure::Overall;
    }

    why.clear();
    return Failure::None;
}

std::string Budget::check(
    ResourceCategory c,
    int units,
    Money cost) const {

    std::string why;

    evaluate(
        c,
        units,
        cost,
        std::string{},
        why
    );

    return why;
}

std::string Budget::check(
    ResourceCategory c,
    int units,
    Money cost,
    const std::string& titleKey) const {

    std::string why;

    evaluate(
        c,
        units,
        cost,
        titleKey,
        why
    );

    return why;
}

void Budget::commit(
    ResourceCategory c,
    int units,
    Money cost) {

    std::string why;

    switch (evaluate(
        c,
        units,
        cost,
        std::string{},
        why)) {

        case Failure::None:
            break;

        case Failure::BadInput:
            throw std::invalid_argument(why);

        case Failure::Quota:
            throw QuotaExceededError(why);

        case Failure::Overall:
            throw BudgetExceededError(why);
    }

    Usage& u = usage_.try_emplace(c, total_.currency()).first->second;

    u.units += units;
    u.spent += cost;

    spent_ += cost;
}

void Budget::commit(
    ResourceCategory c,
    int units,
    Money cost,
    const std::string& titleKey) {

    std::string why;

    switch (evaluate(
        c,
        units,
        cost,
        titleKey,
        why)) {

        case Failure::None:
            break;

        case Failure::BadInput:
            throw std::invalid_argument(why);

        case Failure::Quota:
            throw QuotaExceededError(why);

        case Failure::Overall:
            throw BudgetExceededError(why);
    }

    Usage& u = usage_.try_emplace(c, total_.currency()).first->second;

    u.units += units;
    u.spent += cost;

    spent_ += cost;

    // Track title references even when there is no title quota.
    // This is necessary so Q8 can correctly undo the purchase later.
    if (!titleKey.empty()) {
        ++u.titleCounts[titleKey];
        u.titles.insert(titleKey);
    }
}

void Budget::refund(
    ResourceCategory c,
    int units,
    Money cost,
    const std::string& titleKey) {

    if (units <= 0) {
        throw std::invalid_argument(
            "refund quantity must be positive"
        );
    }
    if (cost.currency() != total_.currency()) {
        throw std::invalid_argument("refund currency must match budget currency");
    }

    if (cost.isNegative()) {
        throw std::invalid_argument(
            "refund cost must not be negative"
        );
    }

    const auto usageIt = usage_.find(c);
    if (usageIt == usage_.end()) {
        throw std::invalid_argument("cannot refund a category with no committed usage");
    }
    Usage& u = usageIt->second;

    if (units > u.units) {
        throw std::invalid_argument(
            "cannot refund more units than currently used"
        );
    }

    if (cost > u.spent) {
        throw std::invalid_argument(
            "cannot refund more spending than currently used"
        );
    }

    if (cost > spent_) {
        throw std::invalid_argument(
            "cannot refund more spending than total budget usage"
        );
    }

    // Every AcquisitionManager purchase uses a title-aware commit.
    // Therefore a cancellation should normally provide a title key too.
    if (!titleKey.empty()) {
        auto countIt = u.titleCounts.find(titleKey);

        if (countIt == u.titleCounts.end()) {
            throw std::invalid_argument(
                "cannot refund an unknown title"
            );
        }

        if (countIt->second <= 1) {
            u.titleCounts.erase(countIt);
            u.titles.erase(titleKey);
        } else {
            --countIt->second;
        }
    }

    u.units -= units;
    u.spent -= cost;

    spent_ -= cost;
}



Budget Budget::rollover(int carryForwardPercent) const {
    if (carryForwardPercent < 0 || carryForwardPercent > 100) {
        throw std::invalid_argument(
            "carry-forward percentage must be between 0 and 100"
        );
    }

    Budget nextYear(remaining().percentOf(carryForwardPercent));

    // Quotas belong to the budget plan, while usage belongs to the current
    // year.  Carry the quota definitions forward but start next year empty.
    for (const auto& entry : quotas_) {
        nextYear.quotas_.insert(entry);
    }

    return nextYear;
}

std::vector<ResourceCategory> Budget::categoriesPast80Percent() const {
    std::vector<ResourceCategory> result;

    for (const auto& [category, quota] : quotas_) {
        const Usage usage = usageFor(category);

        const long long usedUnits = usage.units;
        const long long maxUnits = quota.maxUnits;

        const bool unitThresholdReached =
            maxUnits > 0 && usedUnits * 100 > maxUnits * 80;

        const bool spendThresholdReached =
            !quota.maxSpend.isZero() &&
            usage.spent > quota.maxSpend.percentOf(80);

        if (unitThresholdReached || spendThresholdReached) {
            result.push_back(category);
        }
    }

    return result;
}

void Budget::printQuotaWarnings(std::ostream& os) const {
    const auto categories = categoriesPast80Percent();

    os << "Quota warnings (>80% used):\n";

    if (categories.empty()) {
        os << "  none\n";
        return;
    }

    for (ResourceCategory category : categories) {
        const Usage usage = usageFor(category);
        const auto quota = quotaFor(category);

        os << "  " << categoryName(category)
           << ": units " << usage.units << "/" << quota->maxUnits
           << ", spend " << usage.spent << "/" << quota->maxSpend
           << "\n";
    }
}

void Budget::print(std::ostream& os) const {
    os << "Budget: total "
       << total_
       << ", spent "
       << spent_
       << ", remaining "
       << remaining()
       << "\n";

    os << std::left
       << std::setw(22)
       << "  Category"
       << std::setw(18)
       << "Units used/max"
       << "Spend used/max\n";

    for (ResourceCategory c : kAllCategories) {
        const Usage u = usageFor(c);
        const auto q = quotaFor(c);

        const std::string units =
            std::to_string(u.units) +
            "/" +
            (q
                ? std::to_string(q->maxUnits)
                : "-");

        const std::string spend =
            u.spent.toString() +
            "/" +
            (q
                ? q->maxSpend.toString()
                : "-");

        os << "  "
           << std::setw(20)
           << categoryName(c)
           << std::setw(18)
           << units
           << spend
           << "\n";
    }
}

}  // namespace bookmgmt