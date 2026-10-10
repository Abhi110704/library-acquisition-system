#pragma once
// Money: fixed-point currency amount stored in minor units (e.g. paise/cents).
// A three-letter currency code travels with every amount. Arithmetic and
// comparisons between different currencies are rejected.

#include <cstdint>
#include <iosfwd>
#include <string>

namespace bookmgmt {

class Money {
public:
    Money();

    // Construct from minor units: Money::fromMinor(12550) == 125.50 INR
    static Money fromMinor(
        std::int64_t minor,
        const std::string& currency = "INR"
    );

    // Construct from major + minor parts: Money::of(125, 50) == 125.50 INR
    static Money of(
        std::int64_t major,
        int minor = 0,
        const std::string& currency = "INR"
    );

    std::int64_t minorUnits() const { return minor_; }
    double toDouble() const {
        return static_cast<double>(minor_) / 100.0;
    }
    std::string toString() const;  // "1234.50" / "-3.05"

    const std::string& currency() const { return currency_; }

    bool isZero() const { return minor_ == 0; }
    bool isNegative() const { return minor_ < 0; }

    // Return this amount multiplied by a non-negative percentage, truncating
    // fractional minor units toward zero. Uses overflow-checked arithmetic.
    Money percentOf(int percent) const;

    Money& operator+=(Money o);
    Money& operator-=(Money o);
    Money& operator*=(std::int64_t k);

    friend Money operator+(Money a, Money b) { return a += b; }
    friend Money operator-(Money a, Money b) { return a -= b; }
    friend Money operator*(Money a, std::int64_t k) { return a *= k; }
    friend Money operator*(std::int64_t k, Money a) { return a *= k; }

    friend bool operator==(Money a, Money b);
    friend bool operator!=(Money a, Money b);
    friend bool operator<(Money a, Money b);
    friend bool operator<=(Money a, Money b);
    friend bool operator>(Money a, Money b);
    friend bool operator>=(Money a, Money b);

private:
    explicit Money(std::int64_t minor, std::string currency);

    void requireSameCurrency(const Money& other) const;

    std::int64_t minor_ = 0;
    std::string currency_ = "INR";
};

std::ostream& operator<<(std::ostream& os, Money m);

}  // namespace bookmgmt
