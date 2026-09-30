// MT26009 - Abhiyanshu Anand
#pragma once
// Q14: Lending support for print copies and electronic sessions.

#include <map>
#include <set>
#include <string>

#include "bookmgmt/Catalog.h"

namespace bookmgmt {

class LendingManager {
public:
    explicit LendingManager(Catalog& catalog) : catalog_(catalog) {}

    // Borrow and return one print copy for a patron.
    // The catalogue holdings are the owned copies; borrowed copies are
    // tracked separately so that availability can be checked without
    // changing the number of copies owned by the library.
    void borrowPrintCopy(const std::string& resourceId,
                         const std::string& patronId);
    void returnPrintCopy(const std::string& resourceId,
                         const std::string& patronId);

    // Open and close one concurrent electronic session for a patron.
    void openElectronicSession(const std::string& resourceId,
                               const std::string& patronId);
    void closeElectronicSession(const std::string& resourceId,
                                const std::string& patronId);

    // Short aliases for the same Q14 operations.
    void borrow(const std::string& resourceId,
                const std::string& patronId) {
        borrowPrintCopy(resourceId, patronId);
    }
    void returnCopy(const std::string& resourceId,
                    const std::string& patronId) {
        returnPrintCopy(resourceId, patronId);
    }
    void openSession(const std::string& resourceId,
                     const std::string& patronId) {
        openElectronicSession(resourceId, patronId);
    }
    void closeSession(const std::string& resourceId,
                      const std::string& patronId) {
        closeElectronicSession(resourceId, patronId);
    }

    int borrowedCopies(const std::string& resourceId) const;
    int availableCopies(const std::string& resourceId) const;
    int activeSessions(const std::string& resourceId) const;

    bool hasBorrowedCopy(const std::string& resourceId,
                         const std::string& patronId) const;
    bool hasOpenSession(const std::string& resourceId,
                        const std::string& patronId) const;

private:
    Catalog& catalog_;
    std::map<std::string, std::set<std::string>> borrowedByResource_;
    std::map<std::string, std::set<std::string>> sessionsByResource_;

    const Resource& requireResource(const std::string& resourceId) const;
    static void requirePatron(const std::string& patronId);
};

}  // namespace bookmgmt
