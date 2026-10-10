// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_Thesis.h"

#include <cctype>
#include <ostream>
#include <stdexcept>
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

Thesis::Thesis(std::string id, std::string title,
               std::string university,
               std::string degree,
               std::string supervisor,
               std::string publisher,
               int year,
               Money price)
    : Resource(std::move(id), std::move(title),
               std::move(publisher), year, price),
      university_(std::move(university)),
      degree_(std::move(degree)),
      supervisor_(std::move(supervisor)) {
    if (isBlank(university_)) {
        throw std::invalid_argument("thesis university must not be empty or whitespace");
    }
    if (isBlank(degree_)) {
        throw std::invalid_argument("thesis degree must not be empty or whitespace");
    }
    if (isBlank(supervisor_)) {
        throw std::invalid_argument("thesis supervisor must not be empty or whitespace");
    }
}

void Thesis::printDetails(std::ostream& os) const {
    os << "  university: " << university_ << "\n"
       << "  degree: " << degree_ << "\n"
       << "  supervisor: " << supervisor_ << "\n";
}

}  // namespace bookmgmt