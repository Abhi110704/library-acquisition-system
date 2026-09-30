#include "bookmgmt/Money.h"

#include <ostream>
#include <stdexcept>
#include <string>

namespace bookmgmt {

namespace {

void validateCurrency(const std::string& currency) {
    if (currency.empty()) {
        throw std::invalid_argument("currency code must not be empty");
    }
}

}  // namespace

Money::Money()
    : minor_(0), currency_("INR") {}

Money::Money(std::int64_t minor, std::string currency)
    : minor_(minor), currency_(std::move(currency)) {
    validateCurrency(currency_);
}

Money Money::fromMinor(
    std::int64_t minor,
    const std::string& currency) {

    validateCurrency(currency);
    return Money(minor, currency);
}

Money Money::of(
    std::int64_t major,
    int minor,
    const std::string& currency) {

    if (minor < 0 || minor > 99) {
        throw std::invalid_argument("minor part must be in 0..99");
    }

    validateCurrency(currency);

    const std::int64_t sign = major < 0 ? -1 : 1;
    return Money(major * 100 + sign * minor, currency);
}

void Money::requireSameCurrency(const Money& other) const {
    if (currency_ != other.currency_) {
        throw std::invalid_argument(
            "currency mismatch: " + currency_ +
            " vs " + other.currency_
        );
    }
}

Money& Money::operator+=(Money o) {
    requireSameCurrency(o);
    minor_ += o.minor_;
    return *this;
}

Money& Money::operator-=(Money o) {
    requireSameCurrency(o);
    minor_ -= o.minor_;
    return *this;
}

Money& Money::operator*=(std::int64_t k) {
    minor_ *= k;
    return *this;
}

bool operator==(Money a, Money b) {
    a.requireSameCurrency(b);
    return a.minor_ == b.minor_;
}

bool operator!=(Money a, Money b) {
    a.requireSameCurrency(b);
    return a.minor_ != b.minor_;
}

bool operator<(Money a, Money b) {
    a.requireSameCurrency(b);
    return a.minor_ < b.minor_;
}

bool operator<=(Money a, Money b) {
    a.requireSameCurrency(b);
    return a.minor_ <= b.minor_;
}

bool operator>(Money a, Money b) {
    a.requireSameCurrency(b);
    return a.minor_ > b.minor_;
}

bool operator>=(Money a, Money b) {
    a.requireSameCurrency(b);
    return a.minor_ >= b.minor_;
}

std::string Money::toString() const {
    const std::int64_t absMinor = minor_ < 0 ? -minor_ : minor_;
    std::string s = std::to_string(absMinor / 100);
    const auto frac = absMinor % 100;
    s += '.';
    if (frac < 10) s += '0';
    s += std::to_string(frac);
    return minor_ < 0 ? "-" + s : s;
}

std::ostream& operator<<(std::ostream& os, Money m) {
    return os << m.toString();
}

}  // namespace bookmgmt
