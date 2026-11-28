#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "Integration.h"
#include "IntegrationExceptions.h"
#include "IntegrationTask.h"

namespace
{
    const double kPi = 3.14159265358979323846;
    const double kInf = std::numeric_limits<double>::infinity();
    const double kNaN = std::numeric_limits<double>::quiet_NaN();

    const Function kSquare = [](double x) { return x * x; };
    const Function kLine = [](double x) { return x; };
    const Function kCube = [](double x) { return x * x * x; };
    const Function kSin = [](double x) { return std::sin(x); };
    const Function kLog = [](double x) { return std::log(x); };
    const Function kHuge = [](double) { return 1e308; };
    const Function kSqrtNeg = [](double x) { return std::sqrt(x - 1.0); };
}

TEST(IntegrationTest, RectangleIsExactForLinearFunction)
{
    EXPECT_NEAR(integrateRectangle(kLine, 0.0, 1.0, 10), 0.5, 1e-12);
}

TEST(IntegrationTest, TrapezoidIsExactForLinearFunction)
{
    EXPECT_NEAR(integrateTrapezoid(kLine, 0.0, 1.0, 10), 0.5, 1e-12);
}

TEST(IntegrationTest, SimpsonIsExactForCubic)
{
    EXPECT_NEAR(integrateSimpson(kCube, 0.0, 2.0, 2), 4.0, 1e-12);
}

TEST(IntegrationTest, SinIntegralWithTolerance)
{
    EXPECT_NEAR(integrateRectangle(kSin, 0.0, kPi, 1000), 2.0, 1e-5);
    EXPECT_NEAR(integrateTrapezoid(kSin, 0.0, kPi, 1000), 2.0, 1e-5);
    EXPECT_NEAR(integrateSimpson(kSin, 0.0, kPi, 100), 2.0, 1e-6);
}

TEST(IntegrationTest, MethodsConvergeWithMorePartitions)
{
    const double coarse = std::fabs(integrateTrapezoid(kSin, 0.0, kPi, 10) - 2.0);
    const double fine = std::fabs(integrateTrapezoid(kSin, 0.0, kPi, 100) - 2.0);
    EXPECT_LT(fine, coarse);
}

TEST(IntegrationTest, MinimalPartitionsWork)
{
    EXPECT_NO_THROW(integrateRectangle(kLine, 0.0, 1.0, 1));
    EXPECT_NO_THROW(integrateTrapezoid(kLine, 0.0, 1.0, 1));
    EXPECT_NO_THROW(integrateSimpson(kLine, 0.0, 1.0, 2));
}

TEST(IntegrationTest, OddPartitionsAllowedForRectangleAndTrapezoid)
{
    EXPECT_NO_THROW(integrateRectangle(kLine, 0.0, 1.0, 3));
    EXPECT_NO_THROW(integrateTrapezoid(kLine, 0.0, 1.0, 3));
}

TEST(IntegrationTest, VeryNarrowIntervalIsAccepted)
{
    EXPECT_NO_THROW(integrateTrapezoid(kLine, 1.0, 1.0 + 1e-9, 2));
}

TEST(IntegrationErrorsTest, RejectsReversedAndEmptyInterval)
{
    EXPECT_THROW(integrateTrapezoid(kLine, 5.0, 1.0, 10), InvalidIntervalException);
    EXPECT_THROW(integrateTrapezoid(kLine, 1.0, 1.0, 10), InvalidIntervalException);
}

TEST(IntegrationErrorsTest, InvalidIntervalCarriesBounds)
{
    try
    {
        integrateSimpson(kLine, 5.0, 1.0, 10);
        FAIL() << "Exception expected";
    }
    catch (const InvalidIntervalException& ex)
    {
        EXPECT_DOUBLE_EQ(ex.lower(), 5.0);
        EXPECT_DOUBLE_EQ(ex.upper(), 1.0);
    }
}

TEST(IntegrationErrorsTest, RejectsNonFiniteBounds)
{
    EXPECT_THROW(integrateRectangle(kLine, kNaN, 1.0, 10), NonFiniteValueException);
    EXPECT_THROW(integrateRectangle(kLine, 0.0, kInf, 10), NonFiniteValueException);
    EXPECT_THROW(integrateRectangle(kLine, -kInf, 1.0, 10), NonFiniteValueException);
}

TEST(IntegrationErrorsTest, NonFiniteBoundCarriesParameterName)
{
    try
    {
        integrateRectangle(kLine, 0.0, kNaN, 10);
        FAIL() << "Exception expected";
    }
    catch (const NonFiniteValueException& ex)
    {
        EXPECT_EQ(ex.parameter(), "b");
        EXPECT_TRUE(std::isnan(ex.value()));
    }
}

TEST(IntegrationErrorsTest, RejectsZeroPartitions)
{
    EXPECT_THROW(integrateRectangle(kLine, 0.0, 1.0, 0), PartitionCountException);
    EXPECT_THROW(integrateTrapezoid(kLine, 0.0, 1.0, 0), PartitionCountException);
    EXPECT_THROW(integrateSimpson(kLine, 0.0, 1.0, 0), PartitionCountException);
}

TEST(IntegrationErrorsTest, SimpsonRejectsOddPartitions)
{
    EXPECT_THROW(integrateSimpson(kLine, 0.0, 1.0, 5), PartitionCountException);
}

TEST(IntegrationErrorsTest, RejectsNonFiniteFunctionValue)
{
    EXPECT_THROW(integrateTrapezoid(kLog, 0.0, 1.0, 10), NonFiniteValueException);
    EXPECT_THROW(integrateRectangle(kSqrtNeg, 0.0, 1.0, 10), NonFiniteValueException);
    EXPECT_THROW(integrateSimpson(kLog, 0.0, 1.0, 10), NonFiniteValueException);
}

TEST(IntegrationErrorsTest, DetectsResultOverflow)
{
    EXPECT_THROW(integrateRectangle(kHuge, 0.0, 10.0, 10), ResultOverflowException);
    EXPECT_THROW(integrateTrapezoid(kHuge, 0.0, 10.0, 10), ResultOverflowException);
    EXPECT_THROW(integrateSimpson(kHuge, 0.0, 10.0, 10), ResultOverflowException);
}

TEST(IntegrationErrorsTest, IntervalLengthOverflowIsStdOverflowError)
{
    EXPECT_THROW(integrateTrapezoid(kLine, -1e308, 1e308, 10), std::overflow_error);
}

TEST(IntegrationErrorsTest, EmptyFunctionIsInvalidArgument)
{
    EXPECT_THROW(integrateTrapezoid(Function{}, 0.0, 1.0, 10), std::invalid_argument);
}

TEST(IntegrationErrorsTest, ExceptionHierarchy)
{
    EXPECT_THROW(integrateTrapezoid(kLine, 5.0, 1.0, 10), IntegrationException);
    EXPECT_THROW(integrateTrapezoid(kLine, 5.0, 1.0, 10), std::runtime_error);
    EXPECT_THROW(integrateTrapezoid(kLine, 5.0, 1.0, 10), std::exception);
}

TEST(IntegrationTaskTest, CreatesValidTask)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    EXPECT_DOUBLE_EQ(task.lower(), 0.0);
    EXPECT_DOUBLE_EQ(task.upper(), 1.0);
    EXPECT_EQ(task.partitions(), 10u);
    EXPECT_DOUBLE_EQ(task.precision(), 1e-3);
    EXPECT_FALSE(task.hasResults());
}

TEST(IntegrationTaskTest, ConstructorRejectsInvalidArguments)
{
    EXPECT_THROW(IntegrationTask(kSquare, 5.0, 1.0, 10, 1e-3), InvalidIntervalException);
    EXPECT_THROW(IntegrationTask(kSquare, kNaN, 1.0, 10, 1e-3), NonFiniteValueException);
    EXPECT_THROW(IntegrationTask(kSquare, 0.0, 1.0, 0, 1e-3), PartitionCountException);
    EXPECT_THROW(IntegrationTask(kSquare, 0.0, 1.0, 10, 0.0), std::invalid_argument);
    EXPECT_THROW(IntegrationTask(kSquare, 0.0, 1.0, 10, -1.0), std::invalid_argument);
    EXPECT_THROW(IntegrationTask(kSquare, 0.0, 1.0, 10, kNaN), NonFiniteValueException);
    EXPECT_THROW(IntegrationTask(Function{}, 0.0, 1.0, 10, 1e-3), std::invalid_argument);
}

TEST(IntegrationTaskTest, ResultsThrowBeforeFirstComputation)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    EXPECT_THROW(task.results(), std::logic_error);
    EXPECT_THROW(task.meetsPrecision(), std::logic_error);
}

TEST(IntegrationTaskTest, ComputeAllGivesCorrectResults)
{
    IntegrationTask task(kSquare, 0.0, 3.0, 100, 1e-3);
    task.computeAll();
    ASSERT_TRUE(task.hasResults());
    const auto& r = task.results();
    EXPECT_NEAR(r.rectangle, 9.0, 1e-3);
    EXPECT_NEAR(r.trapezoid, 9.0, 1e-3);
    EXPECT_NEAR(r.simpson, 9.0, 1e-9);
    EXPECT_TRUE(task.isUpToDate());
}

TEST(IntegrationTaskTest, MeetsPrecisionDependsOnTolerance)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-2);
    task.computeAll();
    EXPECT_TRUE(task.meetsPrecision());
    task.setPrecision(1e-6);
    EXPECT_FALSE(task.meetsPrecision());
}

TEST(IntegrationTaskTest, ResultsBecomeStaleAfterParameterChange)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    task.computeAll();
    EXPECT_TRUE(task.isUpToDate());
    task.setPartitions(20);
    EXPECT_FALSE(task.isUpToDate());
    task.computeAll();
    EXPECT_TRUE(task.isUpToDate());
}

TEST(IntegrationTaskTest, SettersAcceptValidValues)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    task.setInterval(-1.0, 2.0);
    task.setPartitions(40);
    task.setPrecision(1e-6);
    EXPECT_DOUBLE_EQ(task.lower(), -1.0);
    EXPECT_DOUBLE_EQ(task.upper(), 2.0);
    EXPECT_EQ(task.partitions(), 40u);
    EXPECT_DOUBLE_EQ(task.precision(), 1e-6);
}


TEST(IntegrationStrongGuaranteeTest, SetIntervalPreservesStateOnException)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    EXPECT_THROW(task.setInterval(5.0, 1.0), InvalidIntervalException);
    EXPECT_THROW(task.setInterval(kNaN, 1.0), NonFiniteValueException);
    EXPECT_DOUBLE_EQ(task.lower(), 0.0);
    EXPECT_DOUBLE_EQ(task.upper(), 1.0);
}

TEST(IntegrationStrongGuaranteeTest, SetPartitionsPreservesStateOnException)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    EXPECT_THROW(task.setPartitions(0), PartitionCountException);
    EXPECT_EQ(task.partitions(), 10u);
}

TEST(IntegrationStrongGuaranteeTest, SetPrecisionPreservesStateOnException)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    EXPECT_THROW(task.setPrecision(-1.0), std::invalid_argument);
    EXPECT_THROW(task.setPrecision(kInf), NonFiniteValueException);
    EXPECT_DOUBLE_EQ(task.precision(), 1e-3);
}

TEST(IntegrationStrongGuaranteeTest, SetFunctionPreservesFunctionOnException)
{
    IntegrationTask task(kSquare, 0.0, 3.0, 100, 1e-3);
    EXPECT_THROW(task.setFunction(Function{}), std::invalid_argument);
    task.computeAll();  
    EXPECT_NEAR(task.results().simpson, 9.0, 1e-9);
}


TEST(IntegrationStrongGuaranteeTest, FailedFirstComputeLeavesNoResults)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 5, 1e-3);   
    EXPECT_THROW(task.computeAll(), PartitionCountException);
    EXPECT_FALSE(task.hasResults());
}

TEST(IntegrationStrongGuaranteeTest, ComputeAllPreservesResultsWhenSimpsonFails)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 4, 1e-2);
    task.computeAll();
    const IntegrationResults before = task.results();

    task.setPartitions(5);   
    EXPECT_THROW(task.computeAll(), PartitionCountException);

    ASSERT_TRUE(task.hasResults());
    const IntegrationResults& after = task.results();
    EXPECT_DOUBLE_EQ(after.rectangle, before.rectangle);
    EXPECT_DOUBLE_EQ(after.trapezoid, before.trapezoid);
    EXPECT_DOUBLE_EQ(after.simpson, before.simpson);
    EXPECT_DOUBLE_EQ(after.errorEstimate, before.errorEstimate);
    EXPECT_DOUBLE_EQ(after.lower, before.lower);
    EXPECT_DOUBLE_EQ(after.upper, before.upper);
    EXPECT_EQ(after.partitions, before.partitions);
}

TEST(IntegrationStrongGuaranteeTest, ComputeAllPreservesResultsWhenIntegrandFails)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-2);
    task.computeAll();
    const IntegrationResults before = task.results();

    task.setFunction(kLog);
    EXPECT_THROW(task.computeAll(), NonFiniteValueException);

    EXPECT_DOUBLE_EQ(task.results().rectangle, before.rectangle);
    EXPECT_DOUBLE_EQ(task.results().trapezoid, before.trapezoid);
    EXPECT_DOUBLE_EQ(task.results().simpson, before.simpson);
}

TEST(IntegrationStrongGuaranteeTest, ComputeAllPreservesResultsOnOverflow)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-2);
    task.computeAll();
    const double oldSimpson = task.results().simpson;

    task.setFunction(kHuge);
    task.setInterval(0.0, 10.0);
    EXPECT_THROW(task.computeAll(), ResultOverflowException);
    EXPECT_DOUBLE_EQ(task.results().simpson, oldSimpson);
}


TEST(IntegrationNoThrowTest, GettersAreNoexcept)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 10, 1e-3);
    EXPECT_TRUE(noexcept(task.lower()));
    EXPECT_TRUE(noexcept(task.upper()));
    EXPECT_TRUE(noexcept(task.partitions()));
    EXPECT_TRUE(noexcept(task.precision()));
    EXPECT_TRUE(noexcept(task.hasResults()));
    EXPECT_TRUE(noexcept(task.isUpToDate()));
    EXPECT_TRUE(std::is_nothrow_destructible_v<IntegrationTask>);
}

TEST(IntegrationStrongGuaranteeTest, DISABLED_UnsafeComputeViolatesStrongGuarantee)
{
    IntegrationTask task(kSquare, 0.0, 1.0, 4, 1e-2);
    task.computeAll();
    const IntegrationResults before = task.results();

    task.setPartitions(5);
    EXPECT_THROW(task.computeAllUnsafe(), PartitionCountException);

    ASSERT_TRUE(task.hasResults());
    EXPECT_DOUBLE_EQ(task.results().rectangle, before.rectangle);
    EXPECT_DOUBLE_EQ(task.results().trapezoid, before.trapezoid);
    EXPECT_DOUBLE_EQ(task.results().simpson, before.simpson);
}