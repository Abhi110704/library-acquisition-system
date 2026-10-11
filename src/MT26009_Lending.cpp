// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_Lending.h"

#include <cctype>
#include <stdexcept>
#include <string>

namespace bookmgmt {

namespace {

bool isPrintResource(const Resource& r) {
    return !r.isDigital();
}

bool isElectronicResource(const Resource& r) {
    return r.isDigital();
}

bool isBlank(const std::string& value) {
    for (unsigned char ch : value) {
        if (!std::isspace(ch)) return false;
    }
    return true;
}

}  // namespace

void LendingManager::requirePatron(const std::string& patronId) {
    if (isBlank(patronId)) {
        throw std::invalid_argument("patron id cannot be empty or whitespace");
    }
}

const Resource& LendingManager::requireResource(
    const std::string& resourceId) const {
    return catalog_.get(resourceId);
}

int LendingManager::borrowedCopies(const std::string& resourceId) const {
    (void)requireResource(resourceId);

    const auto it = borrowedByResource_.find(resourceId);
    return it == borrowedByResource_.end()
               ? 0
               : static_cast<int>(it->second.size());
}

int LendingManager::availableCopies(const std::string& resourceId) const {
    const Resource& r = requireResource(resourceId);
    if (!isPrintResource(r)) {
        throw std::invalid_argument(
            "availableCopies is only valid for print resources: " + resourceId);
    }

    return catalog_.holdings(resourceId) - borrowedCopies(resourceId);
}

int LendingManager::activeSessions(const std::string& resourceId) const {
    const Resource& r = requireResource(resourceId);
    if (!isElectronicResource(r)) {
        throw std::invalid_argument(
            "activeSessions is only valid for electronic resources: " + resourceId);
    }

    const auto it = sessionsByResource_.find(resourceId);
    return it == sessionsByResource_.end()
               ? 0
               : static_cast<int>(it->second.size());
}

bool LendingManager::hasBorrowedCopy(const std::string& resourceId,
                                      const std::string& patronId) const {
    requirePatron(patronId);
    (void)requireResource(resourceId);

    const auto it = borrowedByResource_.find(resourceId);
    return it != borrowedByResource_.end() &&
           it->second.count(patronId) != 0;
}

bool LendingManager::hasOpenSession(const std::string& resourceId,
                                    const std::string& patronId) const {
    requirePatron(patronId);
    (void)requireResource(resourceId);

    const auto it = sessionsByResource_.find(resourceId);
    return it != sessionsByResource_.end() &&
           it->second.count(patronId) != 0;
}

void LendingManager::borrowPrintCopy(const std::string& resourceId,
                                     const std::string& patronId) {
    requirePatron(patronId);
    const Resource& r = requireResource(resourceId);

    if (!isPrintResource(r)) {
        throw std::invalid_argument(
            "cannot borrow a print copy from an electronic resource: " + resourceId);
    }

    auto& borrowers = borrowedByResource_[resourceId];

    if (borrowers.count(patronId) != 0) {
        throw std::invalid_argument(
            "patron already has a borrowed copy of resource: " + resourceId);
    }

    if (static_cast<int>(borrowers.size()) >= catalog_.holdings(resourceId)) {
        throw std::runtime_error(
            "no print copies available for resource: " + resourceId);
    }

    borrowers.insert(patronId);
}

void LendingManager::returnPrintCopy(const std::string& resourceId,
                                     const std::string& patronId) {
    requirePatron(patronId);
    const Resource& r = requireResource(resourceId);

    if (!isPrintResource(r)) {
        throw std::invalid_argument(
            "cannot return a print copy for an electronic resource: " + resourceId);
    }

    auto it = borrowedByResource_.find(resourceId);
    if (it == borrowedByResource_.end() ||
        it->second.erase(patronId) == 0) {
        throw std::invalid_argument(
            "patron does not have a borrowed copy of resource: " + resourceId);
    }

    if (it->second.empty()) {
        borrowedByResource_.erase(it);
    }
}

void LendingManager::openElectronicSession(const std::string& resourceId,
                                           const std::string& patronId) {
    requirePatron(patronId);
    const Resource& r = requireResource(resourceId);

    if (!isElectronicResource(r)) {
        throw std::invalid_argument(
            "cannot open an electronic session for a print resource: " + resourceId);
    }

    auto& sessions = sessionsByResource_[resourceId];

    if (sessions.count(patronId) != 0) {
        throw std::invalid_argument(
            "patron already has an open session for resource: " + resourceId);
    }

    if (static_cast<int>(sessions.size()) >= catalog_.holdings(resourceId)) {
        throw std::runtime_error(
            "no electronic seats available for resource: " + resourceId);
    }

    sessions.insert(patronId);
}

void LendingManager::closeElectronicSession(const std::string& resourceId,
                                            const std::string& patronId) {
    requirePatron(patronId);
    const Resource& r = requireResource(resourceId);

    if (!isElectronicResource(r)) {
        throw std::invalid_argument(
            "cannot close an electronic session for a print resource: " + resourceId);
    }

    auto it = sessionsByResource_.find(resourceId);
    if (it == sessionsByResource_.end() ||
        it->second.erase(patronId) == 0) {
        throw std::invalid_argument(
            "patron does not have an open session for resource: " + resourceId);
    }

    if (it->second.empty()) {
        sessionsByResource_.erase(it);
    }
}

}  // namespace bookmgmt
