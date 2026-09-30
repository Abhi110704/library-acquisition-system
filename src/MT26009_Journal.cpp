// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_Journal.h"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace bookmgmt {

Journal::Journal(std::string id, std::string title, std::string issn,
                 int issuesPerYear, std::string publisher, int year,
                 Money annualSubscriptionPrice, int subscriptionYears)
    : Resource(std::move(id), std::move(title),
               std::move(publisher), year, annualSubscriptionPrice),
      issn_(std::move(issn)),
      issuesPerYear_(issuesPerYear),
      subscriptionYears_(subscriptionYears) {
    if (subscriptionYears_ < 1) {
        throw std::invalid_argument(
            "subscription years must be >= 1"
        );
    }
}

Money Journal::costFor(int copies) const {
    requirePositive(copies);

    // Annual subscription price × copies × subscription years.
    Money total = unitPrice() * copies * subscriptionYears_;

    // Apply the 10% bulk discount for 10 or more copies.
    if (copies >= 10) {
        total = Money::fromMinor(
            total.minorUnits() * 90 / 100
        );
    }

    return total;
}

void Journal::printDetails(std::ostream& os) const {
    os << "  issn: " << issn_ << "\n"
       << "  issues per year: " << issuesPerYear_ << "\n"
       << "  subscription years: " << subscriptionYears_ << "\n";
}

}  // namespace bookmgmt