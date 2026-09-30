#include "bookmgmt/Book.h"

#include <ostream>
#include <stdexcept>
#include <utility>

namespace bookmgmt {

std::string joinAuthors(const std::vector<std::string>& authors) {
    std::string out;

    for (std::size_t i = 0; i < authors.size(); ++i) {
        if (i > 0) {
            out += (i + 1 == authors.size()) ? " and " : ", ";
        }

        out += authors[i];
    }

    return out;
}

Book::Book(std::string id, std::string title,
           std::vector<std::string> authors,
           std::string isbn, std::string publisher, int year,
           Money unitPrice, int edition, Binding binding)
    : Resource(std::move(id), std::move(title),
               std::move(publisher), year, unitPrice),
      authors_(std::move(authors)),
      isbn_(std::move(isbn)),
      edition_(edition),
      binding_(binding) {
    if (edition_ < 1) {
        throw std::invalid_argument("edition must be >= 1");
    }
}

Money Book::costFor(int quantity) const {
    requirePositive(quantity);

    // Start with the listed price.
    Money total = unitPrice() * quantity;

    // Q4: hardcover books cost 20% more.
    if (binding_ == Binding::Hardcover) {
        total = Money::fromMinor(
            total.minorUnits() + total.minorUnits() / 5
        );
    }

    // Q5: print items receive 10% off for bulk orders of 10 or more.
    if (quantity >= 10) {
        total = Money::fromMinor(
            total.minorUnits() * 90 / 100
        );
    }

    return total;
}

void Book::printDetails(std::ostream& os) const {
    os << "  authors: " << joinAuthors(authors_) << "\n"
       << "  isbn: " << isbn_ << "\n"
       << "  edition: " << edition_ << "\n"
       << "  binding: "
       << (binding_ == Binding::Hardcover ? "Hardcover" : "Paperback")
       << "\n";
}

}  // namespace bookmgmt