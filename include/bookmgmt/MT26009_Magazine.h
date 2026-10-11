// MT26009 - Abhiyanshu Anand
#pragma once

#include "bookmgmt/MT26009_Journal.h"

namespace bookmgmt {

// Magazine postage is charged for every issue, copy, and subscription year.
class Magazine : public Journal {
public:
    Magazine(std::string id, std::string title, std::string issn,
             int issuesPerYear, std::string publisher, int year,
             Money annualSubscriptionPrice, Money postagePerIssue,
             int subscriptionYears = 1);

    // Alternate order retains Journal's subscriptionYears position and adds postage last.
    Magazine(std::string id, std::string title, std::string issn,
             int issuesPerYear, std::string publisher, int year,
             Money annualSubscriptionPrice, int subscriptionYears,
             Money postagePerIssue);

    Money postagePerIssue() const { return postagePerIssue_; }

    ResourceCategory category() const override {
        return ResourceCategory::Magazine;
    }

    Money costFor(int copies) const override;

protected:
    void printDetails(std::ostream& os) const override;

private:
    Money postagePerIssue_;
};

}  // namespace bookmgmt
