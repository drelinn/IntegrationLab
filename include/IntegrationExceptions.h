#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

// Базовий клас усіх винятків бібліотеки
class IntegrationException : public std::runtime_error
{
public:
    explicit IntegrationException(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

// Недопустимий інтервал інтегрування (a >= b)
class InvalidIntervalException : public IntegrationException
{
private:
    double lower_;
    double upper_;

public:
    InvalidIntervalException(double lower, double upper)
        : IntegrationException(
            "Invalid integration interval: lower bound must be less than upper bound"),
        lower_(lower),
        upper_(upper)
    {
    }

    double lower() const noexcept { return lower_; }
    double upper() const noexcept { return upper_; }
};

// NaN або Inf у параметрі чи значенні підінтегральної функції
class NonFiniteValueException : public IntegrationException
{
private:
    std::string parameter_;
    double value_;

public:
    NonFiniteValueException(const std::string& parameter, double value)
        : IntegrationException("Non-finite value: " + parameter),
        parameter_(parameter),
        value_(value)
    {
    }

    const std::string& parameter() const noexcept { return parameter_; }
    double value() const noexcept { return value_; }
};

// Нульова або непарна (для Сімпсона) кількість розбиттів
class PartitionCountException : public IntegrationException
{
private:
    std::size_t partitions_;

public:
    PartitionCountException(std::size_t partitions, const std::string& message)
        : IntegrationException(message),
        partitions_(partitions)
    {
    }

    std::size_t partitions() const noexcept { return partitions_; }
};

// Переповнення результату інтегрування
class ResultOverflowException : public IntegrationException
{
private:
    std::string method_;

public:
    explicit ResultOverflowException(const std::string& method)
        : IntegrationException("Integration result overflow in method: " + method),
        method_(method)
    {
    }

    const std::string& method() const noexcept { return method_; }
};