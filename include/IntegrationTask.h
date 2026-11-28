#pragma once

#include "Integration.h"

#include <cstddef>
#include <optional>

struct IntegrationResults
{
    double rectangle = 0.0;
    double trapezoid = 0.0;
    double simpson = 0.0;
    double errorEstimate = 0.0;   
    double lower = 0.0;
    double upper = 0.0;
    std::size_t partitions = 0;
};

class IntegrationTask
{
private:
    Function integrand_;
    double lower_;
    double upper_;
    std::size_t partitions_;
    double precision_;
    std::optional<IntegrationResults> results_;

    static void validatePartitions(std::size_t partitions);
    static void validatePrecision(double precision);
    static void validateFunction(const Function& f);

public:
    IntegrationTask(Function integrand, double lower, double upper,
        std::size_t partitions, double precision);

    double lower() const noexcept;
    double upper() const noexcept;
    std::size_t partitions() const noexcept;
    double precision() const noexcept;
    bool hasResults() const noexcept;
    bool isUpToDate() const noexcept;

    const IntegrationResults& results() const;
    bool meetsPrecision() const;

    void setInterval(double lower, double upper);
    void setPartitions(std::size_t partitions);
    void setPrecision(double precision);
    void setFunction(Function integrand);

    void computeAll();

    void computeAllUnsafe();
};