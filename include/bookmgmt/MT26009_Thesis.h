// MT26009 - Abhiyanshu Anand
#pragma once

#include <string>

#include "bookmgmt/Resource.h"

namespace bookmgmt {

class Thesis : public Resource {
public:
    Thesis(std::string id, std::string title,
           std::string university,
           std::string degree,
           std::string supervisor,
           std::string publisher,
           int year,
           Money price = Money{});

    const std::string& university() const { return university_; }
    const std::string& degree() const { return degree_; }
    const std::string& supervisor() const { return supervisor_; }

    ResourceCategory category() const override {
        return ResourceCategory::Thesis;
    }

protected:
    void printDetails(std::ostream& os) const override;

private:
    std::string university_;
    std::string degree_;
    std::string supervisor_;
};

// Design choice:
// Thesis derives directly from Resource because it is a catalogue item,
// but it does not inherently need the seat-based licensing model used by
// ElectronicResource. Its price can therefore be zero for a free thesis.

}  // namespace bookmgmt