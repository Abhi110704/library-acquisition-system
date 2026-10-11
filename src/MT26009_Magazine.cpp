// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_Magazine.h"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace bookmgmt {

Magazine::Magazine(std::string id, std::string title, std::string issn,
                   int issuesPerYear, std::string publisher, int year,
                   Money annualSubscriptionPrice, Money postagePerIssue,
                   int subscriptionYears)
    : Journal(std::move(id), std::move(title), std::move(issn), issuesPerYear,
              std::move(publisher), year, annualSubscriptionPrice, subscriptionYears),
      postagePerIssue_(postagePerIssue) {
    if (postagePerIssue_.isNegative()) {
        throw std::invalid_argument("postage per issue must not be negative");
    }
    if (postagePerIssue_.currency() != unitPrice().currency()) {
        throw std::invalid_argument(
            "postage currency must match the subscription price currency");
    }
}

Magazine::Magazine(std::string id, std::string title, std::string issn,
                   int issuesPerYear, std::string publisher, int year,
                   Money annualSubscriptionPrice, int subscriptionYears,
                   Money postagePerIssue)
    : Magazine(std::move(id), std::move(title), std::move(issn), issuesPerYear,
               std::move(publisher), year, annualSubscriptionPrice,
               postagePerIssue, subscriptionYears) {}

Money Magazine::costFor(int copies) const {
    requirePositive(copies);

    // Add postage for every issue, copy, and subscription year.
    Money total = subscriptionCostBeforeBulkDiscount(copies);
    total += postagePerIssue_ * issuesPerYear() * subscriptionYears() * copies;

    // Apply the print bulk discount to the complete subscription-plus-postage cost.
    if (copies >= 10) {
        total = total.percentOf(90);
    }
    return total;
}

void Magazine::printDetails(std::ostream& os) const {
    Journal::printDetails(os);
    os << "  postage per issue: " << postagePerIssue_ << "\n";
}

}  // namespace bookmgmt
