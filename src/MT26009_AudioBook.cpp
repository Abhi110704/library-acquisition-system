// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_AudioBook.h"

#include <cctype>
#include <stdexcept>
#include <ostream>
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

AudioBook::AudioBook(std::string id, std::string title,
                     std::string narrator,
                     int durationMinutes,
                     std::string publisher, int year,
                     Money pricePerSeat,
                     std::string accessUrl,
                     LicenseModel license,
                     Money platformFee)
    : ElectronicResource(std::move(id), std::move(title),
                         std::move(publisher), year, pricePerSeat,
                         std::move(accessUrl), license, platformFee),
      narrator_(std::move(narrator)),
      durationMinutes_(durationMinutes) {
    if (isBlank(narrator_)) {
        throw std::invalid_argument("audiobook narrator must not be empty or whitespace");
    }
    if (durationMinutes_ <= 0) {
        throw std::invalid_argument("audiobook duration must be positive");
    }
}

void AudioBook::printDetails(std::ostream& os) const {
    // Reuse the electronic-resource details and add
    // the audiobook-specific fields.
    ElectronicResource::printDetails(os);

    os << "  narrator: " << narrator_ << "\n"
       << "  duration (minutes): " << durationMinutes_ << "\n";
}

}  // namespace bookmgmt