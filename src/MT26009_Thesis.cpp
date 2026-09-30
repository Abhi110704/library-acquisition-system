// MT26009 - Abhiyanshu Anand
#include "bookmgmt/MT26009_Thesis.h"

#include <ostream>
#include <utility>

namespace bookmgmt {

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
      supervisor_(std::move(supervisor)) {}

void Thesis::printDetails(std::ostream& os) const {
    os << "  university: " << university_ << "\n"
       << "  degree: " << degree_ << "\n"
       << "  supervisor: " << supervisor_ << "\n";
}

}  // namespace bookmgmt