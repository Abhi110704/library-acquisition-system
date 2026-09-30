// MT26009 - Abhiyanshu Anand
#pragma once

#include <string>
#include <vector>

#include "bookmgmt/ElectronicResource.h"

namespace bookmgmt {

enum class EBookFormat { PDF, EPUB, HTML };

class EBook : public ElectronicResource {
public:
    EBook(std::string id, std::string title,
          std::vector<std::string> authors,
          std::string isbn,
          std::string publisher, int year,
          Money pricePerSeat,
          std::string accessUrl,
          EBookFormat format = EBookFormat::PDF,
          bool drmProtected = false,
          LicenseModel license = LicenseModel::AnnualSubscription,
          Money platformFee = Money{});

    const std::vector<std::string>& authors() const { return authors_; }
    const std::string& isbn() const { return isbn_; }
    EBookFormat format() const { return format_; }
    bool drmProtected() const { return drmProtected_; }

    ResourceCategory category() const override {
        return ResourceCategory::EBook;
    }

protected:
    void printDetails(std::ostream& os) const override;

private:
    std::vector<std::string> authors_;
    std::string isbn_;
    EBookFormat format_;
    bool drmProtected_;
};

const char* formatName(EBookFormat format);

// Book and EBook both store authors and ISBN, so that information is
// duplicated in the two classes. One way to avoid this would be to move
// the common bibliographic fields into a shared intermediate base class,
// then derive Book and EBook from that class.

}  // namespace bookmgmt