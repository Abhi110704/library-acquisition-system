// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_EBook.h"
#include "bookmgmt/Book.h"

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

bool validFormat(EBookFormat format) {
    return format == EBookFormat::PDF ||
           format == EBookFormat::EPUB ||
           format == EBookFormat::HTML;
}

}  // namespace

EBook::EBook(std::string id, std::string title,
             std::vector<std::string> authors,
             std::string isbn,
             std::string publisher, int year,
             Money pricePerSeat,
             std::string accessUrl,
             EBookFormat format,
             bool drmProtected,
             LicenseModel license,
             Money platformFee)
    : ElectronicResource(std::move(id), std::move(title),
                         std::move(publisher), year, pricePerSeat,
                         std::move(accessUrl), license, platformFee),
      authors_(std::move(authors)),
      isbn_(std::move(isbn)),
      format_(format),
      drmProtected_(drmProtected) {
    if (isBlank(isbn_)) {
        throw std::invalid_argument("ISBN must not be empty or whitespace");
    }
    if (!validFormat(format_)) {
        throw std::invalid_argument("invalid e-book format");
    }
}

const char* formatName(EBookFormat format) {
    switch (format) {
        case EBookFormat::PDF:
            return "PDF";
        case EBookFormat::EPUB:
            return "EPUB";
        case EBookFormat::HTML:
            return "HTML";
    }

    return "Unknown";
}

void EBook::printDetails(std::ostream& os) const {
    // Print the common electronic-resource details first.
    ElectronicResource::printDetails(os);

    os << "  authors: " << joinAuthors(authors_) << "\n"
       << "  isbn: " << isbn_ << "\n"
       << "  file format: " << formatName(format_) << "\n"
       << "  drm protected: " << (drmProtected_ ? "yes" : "no") << "\n";
}

}  // namespace bookmgmt