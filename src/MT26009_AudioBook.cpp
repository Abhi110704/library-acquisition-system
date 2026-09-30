// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_AudioBook.h"

#include <ostream>
#include <utility>

namespace bookmgmt {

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
      durationMinutes_(durationMinutes) {}

void AudioBook::printDetails(std::ostream& os) const {
    // Reuse the electronic-resource details and add
    // the audiobook-specific fields.
    ElectronicResource::printDetails(os);

    os << "  narrator: " << narrator_ << "\n"
       << "  duration (minutes): " << durationMinutes_ << "\n";
}

}  // namespace bookmgmt