#pragma once
// Money: fixed-point amount stored in minor units with a currency code.

#include <cstdint>
#include <iosfwd>
#include <string>

namespace bookmgmt {

class Money {
public:
    Money() = default;

    // Default currency is INR for backward compatibility.
    static Money fromMinor(std::int64_t minor,
                           const std::string& currency = "INR");

    static Money of(std::int64_t major, int minor = 0,
                    const std::string& currency = "INR");

    std::int64_t minorUnits() const { return minor_; }
    const std::string& currency() const { return currency_; }

    double toDouble() const {
        return static_cast<double>(minor_) / 100.0;
    }

    std::string toString() const;

    bool isZero() const { return minor_ == 0; }
    bool isNegative() const { return minor_ < 0; }

    Money& operator+=(const Money& other);
    Money& operator-=(const Money& other);
    Money& operator*=(std::int64_t k);

    friend Money operator+(Money a, const Money& b) {
        return a += b;
    }

    friend Money operator-(Money a, const Money& b) {
        return a -= b;
    }

    friend Money operator*(Money a, std::int64_t k) {
        return a *= k;
    }

    friend Money operator*(std::int64_t k, Money a) {
        return a *= k;
    }

    friend bool operator==(const Money& a, const Money& b);
    friend bool operator!=(const Money& a, const Money& b);
    friend bool operator<(const Money& a, const Money& b);
    friend bool operator<=(const Money& a, const Money& b);
    friend bool operator>(const Money& a, const Money& b);
    friend bool operator>=(const Money& a, const Money& b);

private:
    Money(std::int64_t minor, std::string currency);

    static void validateCurrency(const std::string& currency);
    void requireSameCurrency(const Money& other) const;

    std::int64_t minor_ = 0;
    std::string currency_ = "INR";
};

std::ostream& operator<<(std::ostream& os, const Money& m);

}  // namespace bookmgmt
