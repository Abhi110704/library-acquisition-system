#include "bookmgmt/ElectronicResource.h"

#include <ostream>
#include <stdexcept>

namespace bookmgmt {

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

        const auto discountedMinorUnits =
            unitPrice().minorUnits() * discountedSeats / 2;

        total += Money::fromMinor(discountedMinorUnits);
    }

    return total;
}

void ElectronicResource::printDetails(std::ostream& os) const {
    os << "  access url: " << accessUrl_ << "\n"
       << "  license: " << licenseName(license_) << "\n"
       << "  platform fee: " << platformFee_ << "\n";
}

}  // namespace bookmgmt