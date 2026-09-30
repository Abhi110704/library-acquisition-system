// MT26009 - Abhiyanshu Anand
#pragma once

#include <string>

#include "bookmgmt/ElectronicResource.h"

namespace bookmgmt {

class AudioBook : public ElectronicResource {
public:
    AudioBook(std::string id, std::string title,
              std::string narrator,
              int durationMinutes,
              std::string publisher, int year,
              Money pricePerSeat,
              std::string accessUrl,
              LicenseModel license = LicenseModel::AnnualSubscription,
              Money platformFee = Money{});

    const std::string& narrator() const { return narrator_; }
    int durationMinutes() const { return durationMinutes_; }

    ResourceCategory category() const override {
        return ResourceCategory::AudioBook;
    }

protected:
    void printDetails(std::ostream& os) const override;

private:
    std::string narrator_;
    int durationMinutes_;
};

// Design choice:
// AudioBook derives from ElectronicResource because it is a digital resource.
// This lets it reuse the existing URL, licence, platform fee and seat-based
// pricing instead of duplicating that functionality.

}  // namespace bookmgmt
