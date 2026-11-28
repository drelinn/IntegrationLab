#include "IntegrationTask.h"
#include "IntegrationExceptions.h"

#include <cmath>
#include <stdexcept>
#include <utility>

void IntegrationTask::validatePartitions(std::size_t partitions)
{
    if (partitions == 0)
        throw PartitionCountException(partitions, "Number of partitions must be positive");
}

void IntegrationTask::validatePrecision(double precision)
{
    if (!std::isfinite(precision))
        throw NonFiniteValueException("precision", precision);
    if (precision <= 0.0)
        throw std::invalid_argument("Precision must be positive");
}

void IntegrationTask::validateFunction(const Function& f)
{
    if (!f)
        throw std::invalid_argument("Integrand function is empty");
}

IntegrationTask::IntegrationTask(Function integrand, double lower, double upper,
    std::size_t partitions, double precision)
    : integrand_(), lower_(lower), upper_(upper),
    partitions_(partitions), precision_(precision)
{
    validateFunction(integrand);
    validateInterval(lower, upper);
    validatePartitions(partitions);
    validatePrecision(precision);
    integrand_ = std::move(integrand);
}

double IntegrationTask::lower() const noexcept { return lower_; }
double IntegrationTask::upper() const noexcept { return upper_; }
std::size_t IntegrationTask::partitions() const noexcept { return partitions_; }
double IntegrationTask::precision() const noexcept { return precision_; }
bool IntegrationTask::hasResults() const noexcept { return results_.has_value(); }

bool IntegrationTask::isUpToDate() const noexcept
{
    return results_.has_value()
        && results_->lower == lower_
        && results_->upper == upper_
        && results_->partitions == partitions_;
}

const IntegrationResults& IntegrationTask::results() const
{
    if (!results_)
        throw std::logic_error("No integration results have been computed yet");
    return *results_;
}

bool IntegrationTask::meetsPrecision() const
{
    return results().errorEstimate <= precision_;
}

void IntegrationTask::setInterval(double lower, double upper)
{
    validateInterval(lower, upper);   
    lower_ = lower;                  
    upper_ = upper;
}

void IntegrationTask::setPartitions(std::size_t partitions)
{
    validatePartitions(partitions);
    partitions_ = partitions;
}

void IntegrationTask::setPrecision(double precision)
{
    validatePrecision(precision);
    precision_ = precision;
}

void IntegrationTask::setFunction(Function integrand)
{
    validateFunction(integrand);
    integrand_.swap(integrand);      
}

void IntegrationTask::computeAll()
{

    IntegrationResults tmp;
    tmp.rectangle = integrateRectangle(integrand_, lower_, upper_, partitions_);
    tmp.trapezoid = integrateTrapezoid(integrand_, lower_, upper_, partitions_);
    tmp.simpson = integrateSimpson(integrand_, lower_, upper_, partitions_);

    const double half = integrateTrapezoid(integrand_, lower_, upper_, partitions_ / 2);
    tmp.errorEstimate = std::fabs(tmp.trapezoid - half) / 3.0;
    tmp.lower = lower_;
    tmp.upper = upper_;
    tmp.partitions = partitions_;

    results_ = tmp;
}

void IntegrationTask::computeAllUnsafe()
{
    if (!results_)
        results_ = IntegrationResults{};
    results_->rectangle = integrateRectangle(integrand_, lower_, upper_, partitions_);
    results_->trapezoid = integrateTrapezoid(integrand_, lower_, upper_, partitions_);
    results_->simpson = integrateSimpson(integrand_, lower_, upper_, partitions_);
    results_->lower = lower_;
    results_->upper = upper_;
    results_->partitions = partitions_;
}