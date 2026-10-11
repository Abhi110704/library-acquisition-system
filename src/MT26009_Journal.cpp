// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_Journal.h"

#include <cctype>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace bookmgmt {

namespace {

bool isBlank(const std::string& value) {
    for (unsigned char ch : value) {
        if (!std::isspace(ch)) return false;
    }
    return true;
}

}  // namespace

Journal::Journal(std::string id, std::string title, std::string issn,
                 int issuesPerYear, std::string publisher, int year,
                 Money annualSubscriptionPrice, int subscriptionYears)
    : Resource(std::move(id), std::move(title),
               std::move(publisher), year, annualSubscriptionPrice),
      issn_(std::move(issn)),
      issuesPerYear_(issuesPerYear),
      subscriptionYears_(subscriptionYears) {
    if (isBlank(issn_)) {
        throw std::invalid_argument("ISSN must not be empty or whitespace");
    }
    if (issuesPerYear_ < 1) {
        throw std::invalid_argument("issues per year must be >= 1");
    }
    if (subscriptionYears_ < 1) {
        throw std::invalid_argument(
            "subscription years must be >= 1"
        );
    }
}

Money Journal::subscriptionCostBeforeBulkDiscount(int copies) const {
    requirePositive(copies);
    return unitPrice() * copies * subscriptionYears_;
}

Money Journal::costFor(int copies) const {
    Money total = subscriptionCostBeforeBulkDiscount(copies);
    if (copies >= 10) {
        total = total.percentOf(90);
    }
    return total;
}

void Journal::printDetails(std::ostream& os) const {
    os << "  issn: " << issn_ << "\n"
       << "  issues per year: " << issuesPerYear_ << "\n"
       << "  subscription years: " << subscriptionYears_ << "\n";
}

}  // namespace bookmgmt