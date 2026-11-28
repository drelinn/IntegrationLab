#include "Integration.h"
#include "IntegrationExceptions.h"

#include <cmath>
#include <stdexcept>

namespace
{
    double evaluate(const Function& f, double x)
    {
        const double value = f(x);
        if (!std::isfinite(value))
            throw NonFiniteValueException("f(x)", value);
        return value;
    }

    void validateCommon(const Function& f, double a, double b, std::size_t n)
    {
        if (!f)
            throw std::invalid_argument("Integrand function is empty");
        validateInterval(a, b);
        if (n == 0)
            throw PartitionCountException(n, "Number of partitions must be positive");
    }

    double checkResult(double result, const char* method)
    {
        if (!std::isfinite(result))
            throw ResultOverflowException(method);
        return result;
    }
}

void validateInterval(double a, double b)
{
    if (!std::isfinite(a))
        throw NonFiniteValueException("a", a);
    if (!std::isfinite(b))
        throw NonFiniteValueException("b", b);
    if (a >= b)
        throw InvalidIntervalException(a, b);
    if (!std::isfinite(b - a))
        throw std::overflow_error("Interval length overflow");
}

double integrateRectangle(const Function& f, double a, double b, std::size_t n)
{
    validateCommon(f, a, b, n);

    const double h = (b - a) / static_cast<double>(n);
    double sum = 0.0;
    for (std::size_t i = 0; i < n; ++i)
        sum += evaluate(f, a + (static_cast<double>(i) + 0.5) * h);

    return checkResult(h * sum, "rectangle");
}

double integrateTrapezoid(const Function& f, double a, double b, std::size_t n)
{
    validateCommon(f, a, b, n);

    const double h = (b - a) / static_cast<double>(n);
    double sum = 0.5 * evaluate(f, a) + 0.5 * evaluate(f, b);
    for (std::size_t i = 1; i < n; ++i)
        sum += evaluate(f, a + static_cast<double>(i) * h);

    return checkResult(h * sum, "trapezoid");
}

double integrateSimpson(const Function& f, double a, double b, std::size_t n)
{
    validateCommon(f, a, b, n);
    if (n % 2 != 0)
        throw PartitionCountException(
            n, "Simpson's rule requires an even number of partitions");

    const double h = (b - a) / static_cast<double>(n);
    double sum = evaluate(f, a) + evaluate(f, b);
    for (std::size_t i = 1; i < n; ++i)
    {
        const double fx = evaluate(f, a + static_cast<double>(i) * h);
        sum += (i % 2 == 1) ? 4.0 * fx : 2.0 * fx;
    }

    return checkResult(h / 3.0 * sum, "simpson");
}