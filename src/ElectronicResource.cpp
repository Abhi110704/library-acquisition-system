#include "bookmgmt/ElectronicResource.h"

#include <cctype>
#include <ostream>
#include <stdexcept>

namespace bookmgmt {

namespace {

bool isBlank(const std::string& value) {
    for (unsigned char ch : value) {
        if (!std::isspace(ch)) return false;
    }
    return true;
}

bool validLicense(LicenseModel license) {
    return license == LicenseModel::Perpetual ||
           license == LicenseModel::AnnualSubscription;
}

}  // namespace

const char* licenseName(LicenseModel m) {
    switch (m) {
        case LicenseModel::Perpetual:
            return "Perpetual";

        case LicenseModel::AnnualSubscription:
            return "Annual subscription";
    }

    return "Unknown";
}

ElectronicResource::ElectronicResource(
    std::string id,
    std::string title,
    std::string publisher,
    int year,
    Money pricePerSeat,
    std::string accessUrl,
    LicenseModel license,
    Money platformFee)
    : Resource(std::move(id),
               std::move(title),
               std::move(publisher),
               year,
               pricePerSeat),
      accessUrl_(std::move(accessUrl)),
      license_(license),
      platformFee_(platformFee) {
    if (isBlank(accessUrl_)) {
        throw std::invalid_argument("access URL must not be empty or whitespace");
    }
    if (!validLicense(license_)) {
        throw std::invalid_argument("invalid electronic license model");
    }
    if (platformFee_.isZero() && platformFee_.currency() != unitPrice().currency()) {
        platformFee_ = Money::fromMinor(0, unitPrice().currency());
    }
    if (platformFee_.currency() != unitPrice().currency()) {
        throw std::invalid_argument("platform fee currency must match the resource price currency");
    }
    if (platformFee_.isNegative()) {
        throw std::invalid_argument(
            "platform fee must not be negative"
        );
    }
}

Money ElectronicResource::costFor(int seats) const {
    requirePositive(seats);

    // The platform fee is charged once and is not discounted.
    Money total = platformFee_;

    // First 50 seats are charged at the normal price.
    const int regularSeats = seats < 50 ? seats : 50;

    total += unitPrice() * regularSeats;

    // Q5: every seat after the 50th costs half price.
    if (seats > 50) {
        const int discountedSeats = seats - 50;

        const Money undiscounted = unitPrice() * discountedSeats;
        total += undiscounted.percentOf(50);
    }

    return total;
}

void ElectronicResource::printDetails(std::ostream& os) const {
    os << "  access url: " << accessUrl_ << "\n"
       << "  license: " << licenseName(license_) << "\n"
       << "  platform fee: " << platformFee_ << "\n";
}

}  // namespace bookmgmt