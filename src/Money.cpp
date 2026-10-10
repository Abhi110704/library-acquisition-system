#include "bookmgmt/Money.h"

#include <cstdint>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace bookmgmt {

namespace {

void validateCurrency(const std::string& currency) {
    if (currency.size() != 3) {
        throw std::invalid_argument("currency code must be exactly three uppercase letters");
    }
    for (char ch : currency) {
        if (ch < 'A' || ch > 'Z') {
            throw std::invalid_argument("currency code must be exactly three uppercase letters");
        }
    }
}

std::int64_t checkedAdd(std::int64_t a, std::int64_t b) {
    const auto max = std::numeric_limits<std::int64_t>::max();
    const auto min = std::numeric_limits<std::int64_t>::min();
    if ((b > 0 && a > max - b) || (b < 0 && a < min - b)) {
        throw std::overflow_error("Money arithmetic overflow");
    }
    return a + b;
}

std::int64_t checkedSubtract(std::int64_t a, std::int64_t b) {
    const auto max = std::numeric_limits<std::int64_t>::max();
    const auto min = std::numeric_limits<std::int64_t>::min();
    if ((b > 0 && a < min + b) || (b < 0 && a > max + b)) {
        throw std::overflow_error("Money arithmetic overflow");
    }
    return a - b;
}

std::int64_t checkedMultiply(std::int64_t a, std::int64_t b) {
    const auto max = std::numeric_limits<std::int64_t>::max();
    const auto min = std::numeric_limits<std::int64_t>::min();

    if (a == 0 || b == 0) return 0;
    if ((a == -1 && b == min) || (b == -1 && a == min)) {
        throw std::overflow_error("Money arithmetic overflow");
    }
    if (a > 0) {
        if ((b > 0 && a > max / b) ||
            (b < 0 && b < min / a)) {
            throw std::overflow_error("Money arithmetic overflow");
        }
    } else {
        if ((b > 0 && a < min / b) ||
            (b < 0 && a < max / b)) {
            throw std::overflow_error("Money arithmetic overflow");
        }
    }
    return a * b;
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
    const std::int64_t base = checkedMultiply(major, 100);
    const std::int64_t adjustment = major < 0
        ? -static_cast<std::int64_t>(minor)
        : static_cast<std::int64_t>(minor);
    return Money(checkedAdd(base, adjustment), currency);
}

Money Money::percentOf(int percent) const {
    if (percent < 0) {
        throw std::invalid_argument("percentage must not be negative");
    }

    // Divide first to avoid overflowing minor_ * percent in common cases.
    // This is equivalent to (minor_ * percent) / 100 with integer
    // truncation toward zero, while checking the remaining operations.
    const std::int64_t whole = checkedMultiply(minor_ / 100, percent);
    const std::int64_t fractional =
        (minor_ % 100) * static_cast<std::int64_t>(percent) / 100;
    return Money(checkedAdd(whole, fractional), currency_);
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
    minor_ = checkedAdd(minor_, o.minor_);
    return *this;
}

Money& Money::operator-=(Money o) {
    requireSameCurrency(o);
    minor_ = checkedSubtract(minor_, o.minor_);
    return *this;
}

Money& Money::operator*=(std::int64_t k) {
    minor_ = checkedMultiply(minor_, k);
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
    // Avoid negating INT64_MIN directly, which would itself overflow.
    const std::uint64_t absMinor = minor_ < 0
        ? static_cast<std::uint64_t>(-(minor_ + 1)) + 1U
        : static_cast<std::uint64_t>(minor_);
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
