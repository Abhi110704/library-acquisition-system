#include "bookmgmt/Catalog.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <cstdint>
#include <iomanip>
#include <istream>
#include <limits>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

#include "bookmgmt/MT26009_AudioBook.h"
#include "bookmgmt/Book.h"
#include "bookmgmt/MT26009_EBook.h"
#include "bookmgmt/ElectronicResource.h"
#include "bookmgmt/Exceptions.h"
#include "bookmgmt/MT26009_Journal.h"
#include "bookmgmt/MT26009_Magazine.h"
#include "bookmgmt/MT26009_Thesis.h"

namespace bookmgmt {

namespace {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return s;
}

void writeString(std::ostream& os, const std::string& value) {
    os << std::quoted(value);
}

bool readString(std::istream& is, std::string& value) {
    return static_cast<bool>(is >> std::quoted(value));
}

Binding bindingFromString(const std::string& value) {
    if (value == "Hardcover") return Binding::Hardcover;
    if (value == "Paperback") return Binding::Paperback;
    throw std::invalid_argument("invalid binding in catalog file: " + value);
}

LicenseModel licenseFromString(const std::string& value) {
    if (value == "Perpetual") return LicenseModel::Perpetual;
    if (value == "Annual subscription") return LicenseModel::AnnualSubscription;
    throw std::invalid_argument("invalid license model in catalog file: " + value);
}

EBookFormat ebookFormatFromString(const std::string& value) {
    if (value == "PDF") return EBookFormat::PDF;
    if (value == "EPUB") return EBookFormat::EPUB;
    if (value == "HTML") return EBookFormat::HTML;
    throw std::invalid_argument("invalid e-book format in catalog file: " + value);
}

Money moneyFromMinor(std::int64_t minor, const std::string& currency = "INR") {
    return Money::fromMinor(minor, currency);
}

void writeAuthors(std::ostream& os, const std::vector<std::string>& authors) {
    os << authors.size();
    for (const auto& author : authors) {
        os << ' ';
        writeString(os, author);
    }
}

std::vector<std::string> readAuthors(std::istream& is) {
    std::size_t count = 0;
    if (!(is >> count) || count > 100000) {
        throw std::invalid_argument("invalid or excessive author count in catalog file");
    }

    std::vector<std::string> authors;
    authors.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        std::string author;
        if (!readString(is, author)) {
            throw std::invalid_argument("invalid author entry in catalog file");
        }
        authors.push_back(std::move(author));
    }
    return authors;
}

bool readBool(std::istream& is) {
    int value = 0;
    if (!(is >> value) || (value != 0 && value != 1)) {
        throw std::invalid_argument("invalid boolean field in catalog file");
    }
    return value != 0;
}

void writeBase(std::ostream& os, const Resource& r) {
    os << ' ';
    writeString(os, r.id());
    os << ' ';
    writeString(os, r.title());
    os << ' ';
    writeString(os, r.publisher());
    os << ' ' << r.year() << ' ' << r.unitPrice().minorUnits() << ' ';
    writeString(os, r.unitPrice().currency());
}

void writeResourceLine(std::ostream& os, const Resource& r, int holdings) {
    if (const auto* p = dynamic_cast<const Book*>(&r)) {
        os << "BOOK";
        writeBase(os, r);
        os << ' ';
        writeString(os, p->isbn());
        os << ' ' << p->edition() << ' '
           << (p->binding() == Binding::Hardcover ? "Hardcover" : "Paperback")
           << ' ';
        writeAuthors(os, p->authors());
        os << ' ' << holdings << '\n';
        return;
    }

    if (const auto* p = dynamic_cast<const EBook*>(&r)) {
        os << "EBOOK";
        writeBase(os, r);
        os << ' ';
        writeString(os, p->isbn());
        os << ' ';
        writeString(os, p->accessUrl());
        os << ' ';
        writeString(os, formatName(p->format()));
        os << ' ' << (p->drmProtected() ? 1 : 0)
           << ' ';
        writeString(os, licenseName(p->license()));
        os << ' ' << p->platformFee().minorUnits() << ' ';
        writeString(os, p->platformFee().currency());
        os << ' ';
        writeAuthors(os, p->authors());
        os << ' ' << holdings << '\n';
        return;
    }

    // Magazine derives from Journal, so serialize it first to preserve type.
    if (const auto* p = dynamic_cast<const Magazine*>(&r)) {
        os << "MAGAZINE";
        writeBase(os, r);
        os << ' ';
        writeString(os, p->issn());
        os << ' ' << p->issuesPerYear()
           << ' ' << p->subscriptionYears()
           << ' ' << p->postagePerIssue().minorUnits() << ' ';
        writeString(os, p->postagePerIssue().currency());
        os << ' ' << holdings << '\n';
        return;
    }

    if (const auto* p = dynamic_cast<const Journal*>(&r)) {
        os << "JOURNAL";
        writeBase(os, r);
        os << ' ';
        writeString(os, p->issn());
        os << ' ' << p->issuesPerYear()
           << ' ' << p->subscriptionYears()
           << ' ' << holdings << '\n';
        return;
    }

    if (const auto* p = dynamic_cast<const AudioBook*>(&r)) {
        os << "AUDIOBOOK";
        writeBase(os, r);
        os << ' ';
        writeString(os, p->narrator());
        os << ' ' << p->durationMinutes()
           << ' ';
        writeString(os, p->accessUrl());
        os << ' ';
        writeString(os, licenseName(p->license()));
        os << ' ' << p->platformFee().minorUnits() << ' ';
        writeString(os, p->platformFee().currency());
        os << ' ' << holdings << '\n';
        return;
    }

    if (const auto* p = dynamic_cast<const Thesis*>(&r)) {
        os << "THESIS";
        writeBase(os, r);
        os << ' ';
        writeString(os, p->university());
        os << ' ';
        writeString(os, p->degree());
        os << ' ';
        writeString(os, p->supervisor());
        os << ' ' << holdings << '\n';
        return;
    }

    if (const auto* p = dynamic_cast<const ElectronicResource*>(&r)) {
        os << "ELECTRONICRESOURCE";
        writeBase(os, r);
        os << ' ';
        writeString(os, p->accessUrl());
        os << ' ';
        writeString(os, licenseName(p->license()));
        os << ' ' << p->platformFee().minorUnits() << ' ';
        writeString(os, p->platformFee().currency());
        os << ' ' << holdings << '\n';
        return;
    }

    throw std::invalid_argument("unsupported resource type in catalog save");
}


}  // namespace

Resource& Catalog::add(std::unique_ptr<Resource> r) {
    if (!r) throw std::invalid_argument("cannot add a null resource");
    const std::string id = r->id();
    if (items_.count(id)) throw DuplicateIdError(id);
    Entry& e = items_[id];
    e.resource = std::move(r);
    return *e.resource;
}

bool Catalog::contains(const std::string& id) const { return items_.count(id) > 0; }

Resource* Catalog::find(const std::string& id) {
    auto it = items_.find(id);
    return it == items_.end() ? nullptr : it->second.resource.get();
}

const Resource* Catalog::find(const std::string& id) const {
    auto it = items_.find(id);
    return it == items_.end() ? nullptr : it->second.resource.get();
}

Resource& Catalog::get(const std::string& id) {
    if (Resource* r = find(id)) return *r;
    throw NotFoundError(id);
}

const Resource& Catalog::get(const std::string& id) const {
    if (const Resource* r = find(id)) return *r;
    throw NotFoundError(id);
}

void Catalog::remove(const std::string& id) {
    if (items_.erase(id) == 0) throw NotFoundError(id);
}

int Catalog::holdings(const std::string& id) const {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    return it->second.holdings;
}

void Catalog::addHoldings(const std::string& id, int units) {
    auto it = items_.find(id);
    if (it == items_.end()) throw NotFoundError(id);
    const std::int64_t updated =
        static_cast<std::int64_t>(it->second.holdings) + static_cast<std::int64_t>(units);
    if (updated < 0) {
        throw std::invalid_argument("holdings cannot become negative");
    }
    if (updated > std::numeric_limits<int>::max()) {
        throw std::overflow_error("catalogue holdings exceed the supported integer range");
    }
    it->second.holdings = static_cast<int>(updated);
}

std::vector<const Resource*> Catalog::where(
    const std::function<bool(const Resource&)>& pred) const {
    std::vector<const Resource*> out;
    for (const auto& [id, entry] : items_)
        if (pred(*entry.resource)) out.push_back(entry.resource.get());
    return out;
}

std::vector<const Resource*> Catalog::all() const {
    return where([](const Resource&) { return true; });
}

std::vector<const Resource*> Catalog::byCategory(ResourceCategory c) const {
    return where([c](const Resource& r) { return r.category() == c; });
}

std::vector<const Resource*> Catalog::searchTitle(const std::string& text) const {
    const std::string needle = lower(text);
    return where([&needle](const Resource& r) {
        return lower(r.title()).find(needle) != std::string::npos;
    });
}

std::vector<const Resource*> Catalog::searchByAuthor(const std::string& text) const {
    const std::string needle = lower(text);
    return where([&needle](const Resource& r) {
        if (const auto* book = dynamic_cast<const Book*>(&r)) {
            for (const auto& author : book->authors()) {
                if (lower(author).find(needle) != std::string::npos) return true;
            }
        }
        if (const auto* ebook = dynamic_cast<const EBook*>(&r)) {
            for (const auto& author : ebook->authors()) {
                if (lower(author).find(needle) != std::string::npos) return true;
            }
        }
        return false;
    });
}

std::vector<const Resource*> Catalog::searchByISBN(const std::string& isbn) const {
    const std::string needle = lower(isbn);
    return where([&needle](const Resource& r) {
        if (const auto* book = dynamic_cast<const Book*>(&r)) {
            return lower(book->isbn()) == needle;
        }
        if (const auto* ebook = dynamic_cast<const EBook*>(&r)) {
            return lower(ebook->isbn()) == needle;
        }
        return false;
    });
}

std::vector<const Resource*> Catalog::searchByISSN(const std::string& issn) const {
    const std::string needle = lower(issn);
    return where([&needle](const Resource& r) {
        if (const auto* journal = dynamic_cast<const Journal*>(&r)) {
            return lower(journal->issn()) == needle;
        }
        return false;
    });
}

std::vector<const Resource*> Catalog::searchIdentifier(const std::string& value) const {
    const auto isbnMatches = searchByISBN(value);
    const auto issnMatches = searchByISSN(value);

    std::vector<const Resource*> out;
    out.reserve(isbnMatches.size() + issnMatches.size());
    out.insert(out.end(), isbnMatches.begin(), isbnMatches.end());
    out.insert(out.end(), issnMatches.begin(), issnMatches.end());
    std::sort(out.begin(), out.end(),
              [](const Resource* a, const Resource* b) { return a->id() < b->id(); });
    return out;
}

std::vector<const Resource*> Catalog::searchByYearRange(
    int firstYear, int lastYear) const {
    if (firstYear > lastYear) std::swap(firstYear, lastYear);
    return where([firstYear, lastYear](const Resource& r) {
        return r.year() >= firstYear && r.year() <= lastYear;
    });
}


void Catalog::save(std::ostream& os) const {
    if (!os) throw std::invalid_argument("cannot save catalog to a bad stream");
    os << "CATALOG_V2 2\n";
    for (const auto& [id, entry] : items_) {
        writeResourceLine(os, *entry.resource, entry.holdings);
    }
    if (!os) throw std::runtime_error("failed while writing catalog");
}

void Catalog::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot open catalog file for writing: " + path);
    save(out);
}

Catalog Catalog::load(std::istream& is) {
    if (!is) throw std::invalid_argument("cannot load catalog from a bad stream");

    Catalog catalog;
    std::string type;
    bool currencyAware = false;

    if (!(is >> type)) {
        return catalog;
    }
    if (type == "CATALOG_V2") {
        int version = 0;
        if (!(is >> version) || version != 2) {
            throw std::invalid_argument("unsupported catalogue file version");
        }
        currencyAware = true;
        if (!(is >> type)) {
            return catalog;
        }
    }

    do {
        std::string id;
        std::string title;
        std::string publisher;
        int year = 0;
        std::int64_t minorPrice = 0;
        int holdings = 0;

        if (!readString(is, id) ||
            !readString(is, title) ||
            !readString(is, publisher) ||
            !(is >> year >> minorPrice)) {
            throw std::invalid_argument("malformed catalog record");
        }
        std::string priceCurrency = "INR";
        if (currencyAware && !readString(is, priceCurrency)) {
            throw std::invalid_argument("malformed catalogue price currency");
        }

        const Money price = moneyFromMinor(minorPrice, priceCurrency);
        std::unique_ptr<Resource> resource;

        if (type == "BOOK") {
            std::string isbn;
            int edition = 0;
            std::string bindingText;
            if (!readString(is, isbn) || !(is >> edition) ||
                !readString(is, bindingText)) {
                throw std::invalid_argument("malformed BOOK record");
            }
            auto authors = readAuthors(is);
            if (!(is >> holdings)) {
                throw std::invalid_argument("malformed BOOK holdings");
            }
            resource = std::make_unique<Book>(
                id, title, std::move(authors), isbn, publisher, year, price,
                edition, bindingFromString(bindingText));
        } else if (type == "EBOOK") {
            std::string isbn;
            std::string accessUrl;
            std::string formatText;
            std::string licenseText;
            std::int64_t platformMinor = 0;
            if (!readString(is, isbn) ||
                !readString(is, accessUrl) ||
                !readString(is, formatText)) {
                throw std::invalid_argument("malformed EBOOK record");
            }
            const bool drm = readBool(is);
            if (!readString(is, licenseText) || !(is >> platformMinor)) {
                throw std::invalid_argument("malformed EBOOK pricing fields");
            }
            std::string platformCurrency = priceCurrency;
            if (currencyAware && !readString(is, platformCurrency)) {
                throw std::invalid_argument("malformed EBOOK platform-fee currency");
            }
            auto authors = readAuthors(is);
            if (!(is >> holdings)) {
                throw std::invalid_argument("malformed EBOOK holdings");
            }
            resource = std::make_unique<EBook>(
                id, title, std::move(authors), isbn, publisher, year, price,
                accessUrl, ebookFormatFromString(formatText), drm,
                licenseFromString(licenseText), moneyFromMinor(platformMinor, platformCurrency));
        } else if (type == "MAGAZINE") {
            std::string issn;
            int issues = 0;
            int subscriptionYears = 0;
            std::int64_t postageMinor = 0;
            if (!readString(is, issn) ||
                !(is >> issues >> subscriptionYears >> postageMinor)) {
                throw std::invalid_argument("malformed MAGAZINE record");
            }
            std::string postageCurrency = priceCurrency;
            if (currencyAware && !readString(is, postageCurrency)) {
                throw std::invalid_argument("malformed MAGAZINE postage currency");
            }
            if (!(is >> holdings)) {
                throw std::invalid_argument("malformed MAGAZINE holdings");
            }
            resource = std::make_unique<Magazine>(
                id, title, issn, issues, publisher, year, price,
                moneyFromMinor(postageMinor, postageCurrency), subscriptionYears);
        } else if (type == "JOURNAL") {
            std::string issn;
            int issues = 0;
            int subscriptionYears = 0;
            if (!readString(is, issn) || !(is >> issues >> subscriptionYears >> holdings)) {
                throw std::invalid_argument("malformed JOURNAL record");
            }
            resource = std::make_unique<Journal>(
                id, title, issn, issues, publisher, year, price, subscriptionYears);
        } else if (type == "AUDIOBOOK") {
            std::string narrator;
            int duration = 0;
            std::string accessUrl;
            std::string licenseText;
            std::int64_t platformMinor = 0;
            if (!readString(is, narrator) || !(is >> duration) ||
                !readString(is, accessUrl) || !readString(is, licenseText) ||
                !(is >> platformMinor)) {
                throw std::invalid_argument("malformed AUDIOBOOK record");
            }
            std::string platformCurrency = priceCurrency;
            if (currencyAware && !readString(is, platformCurrency)) {
                throw std::invalid_argument("malformed AUDIOBOOK platform-fee currency");
            }
            if (!(is >> holdings)) {
                throw std::invalid_argument("malformed AUDIOBOOK holdings");
            }
            resource = std::make_unique<AudioBook>(
                id, title, narrator, duration, publisher, year, price,
                accessUrl, licenseFromString(licenseText), moneyFromMinor(platformMinor, platformCurrency));
        } else if (type == "THESIS") {
            std::string university;
            std::string degree;
            std::string supervisor;
            if (!readString(is, university) ||
                !readString(is, degree) ||
                !readString(is, supervisor) ||
                !(is >> holdings)) {
                throw std::invalid_argument("malformed THESIS record");
            }
            resource = std::make_unique<Thesis>(
                id, title, university, degree, supervisor, publisher, year, price);
        } else if (type == "ELECTRONICRESOURCE") {
            std::string accessUrl;
            std::string licenseText;
            std::int64_t platformMinor = 0;
            if (!readString(is, accessUrl) ||
                !readString(is, licenseText) ||
                !(is >> platformMinor)) {
                throw std::invalid_argument("malformed ELECTRONICRESOURCE record");
            }
            std::string platformCurrency = priceCurrency;
            if (currencyAware && !readString(is, platformCurrency)) {
                throw std::invalid_argument("malformed ELECTRONICRESOURCE platform-fee currency");
            }
            if (!(is >> holdings)) {
                throw std::invalid_argument("malformed ELECTRONICRESOURCE holdings");
            }
            resource = std::make_unique<ElectronicResource>(
                id, title, publisher, year, price, accessUrl,
                licenseFromString(licenseText), moneyFromMinor(platformMinor, platformCurrency));
        } else {
            throw std::invalid_argument("unknown resource type in catalog file: " + type);
        }

        if (holdings < 0) {
            throw std::invalid_argument("catalog holdings cannot be negative");
        }

        Resource& added = catalog.add(std::move(resource));
        catalog.addHoldings(added.id(), holdings);
    } while (is >> type);

    if (!is.eof() && is.fail()) {
        throw std::invalid_argument("failed while reading catalog");
    }

    return catalog;
}

Catalog Catalog::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open catalog file for reading: " + path);
    return load(in);
}

}  // namespace bookmgmt
