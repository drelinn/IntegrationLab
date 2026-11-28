#include <cmath>
#include <exception>
#include <iostream>

#include "IntegrationExceptions.h"
#include "IntegrationTask.h"
#include "ScopeLogger.h"


void printResults(const IntegrationTask& task)
{
    const auto& r = task.results();
    std::cout << "  rectangle = " << r.rectangle << '\n'
        << "  trapezoid = " << r.trapezoid << '\n'
        << "  simpson   = " << r.simpson << '\n'
        << "  error est = " << r.errorEstimate << '\n';
}

void demoScenarios()
{
    std::cout << "=== A. Normal computation: integral of sin(x) on [0, pi] ===\n";
    IntegrationTask task([](double x) { return std::sin(x); },
        0.0, 3.14159265358979323846, 100, 1e-3);
    task.computeAll();
    printResults(task);
    std::cout << "  meets precision: " << std::boolalpha << task.meetsPrecision() << '\n';

    std::cout << "\n=== A. Error scenarios ===\n";

    auto run = [](const char* title, auto&& action)
        {
            std::cout << title << '\n';
            try
            {
                action();
            }
            catch (const InvalidIntervalException& ex)
            {
                std::cout << "  InvalidIntervalException: " << ex.what()
                    << " [" << ex.lower() << ", " << ex.upper() << "]\n";
            }
            catch (const NonFiniteValueException& ex)
            {
                std::cout << "  NonFiniteValueException: " << ex.what()
                    << " (value = " << ex.value() << ")\n";
            }
            catch (const PartitionCountException& ex)
            {
                std::cout << "  PartitionCountException: " << ex.what()
                    << " (n = " << ex.partitions() << ")\n";
            }
            catch (const ResultOverflowException& ex)
            {
                std::cout << "  ResultOverflowException: " << ex.what() << '\n';
            }
            catch (const IntegrationException& ex)
            {
                std::cout << "  IntegrationException: " << ex.what() << '\n';
            }
            catch (const std::exception& ex)
            {
                std::cout << "  std::exception: " << ex.what() << '\n';
            }
        };

    auto one = [](double) { return 1.0; };
    const double nan = std::nan("");

    run("1) reversed interval [5, 1]",
        [&] { IntegrationTask t(one, 5.0, 1.0, 10, 1e-3); });
    run("2) NaN bound",
        [&] { IntegrationTask t(one, nan, 1.0, 10, 1e-3); });
    run("3) zero partitions",
        [&] { IntegrationTask t(one, 0.0, 1.0, 0, 1e-3); });
    run("4) odd partitions for Simpson",
        [&] { IntegrationTask t(one, 0.0, 1.0, 5, 1e-3); t.computeAll(); });
    run("5) integrand is infinite at the bound: ln(x) on [0, 1]",
        [&] { IntegrationTask t([](double x) { return std::log(x); }, 0.0, 1.0, 10, 1e-3);
    t.computeAll(); });
    run("6) result overflow: constant 1e308 on [0, 10]",
        [&] { IntegrationTask t([](double) { return 1e308; }, 0.0, 10.0, 10, 1e-3);
    t.computeAll(); });
    run("7) non-positive precision",
        [&] { IntegrationTask t(one, 0.0, 1.0, 10, -1.0); });
}

void demoStrongGuarantee()
{
    std::cout << "\n=== B. Strong guarantee of computeAll() ===\n";
    IntegrationTask task([](double x) { return x * x; }, 0.0, 1.0, 4, 1e-2);
    task.computeAll();
    std::cout << "Before failed operation:\n";
    printResults(task);

    try
    {
        task.setPartitions(5);   
        task.computeAll();
    }
    catch (const PartitionCountException& ex)
    {
        std::cout << "\nException: " << ex.what() << '\n';
    }

    std::cout << "\nAfter failed operation (results unchanged, partitions = "
        << task.partitions() << ", up to date: " << std::boolalpha
        << task.isUpToDate() << "):\n";
    printResults(task);
}


void level3()
{
    ScopeLogger logger("level3");
    std::cout << "Creating invalid task...\n";
    IntegrationTask task([](double x) { return x; }, 10.0, 5.0, 10, 1e-3);
}

void level2()
{
    ScopeLogger logger("level2");
    try
    {
        level3();
    }
    catch (const IntegrationException& ex)
    {
        std::cout << "[LOG] level2 caught: " << ex.what() << '\n';
        throw;   // повторне генерування
    }
}

void level1()
{
    ScopeLogger logger("level1");
    level2();
}

void demoUnwinding()
{
    std::cout << "\n=== C. Stack unwinding with ScopeLogger ===\n";
    try
    {
        level1();
    }
    catch (const InvalidIntervalException& ex)
    {
        std::cout << "[MAIN] InvalidIntervalException preserved: " << ex.what() << '\n';
    }
    catch (const std::exception& ex)
    {
        std::cout << "[MAIN] Exception: " << ex.what() << '\n';
    }
    std::cout << "Program continues normally.\n";
}

int main()
{
    demoScenarios();
    demoStrongGuarantee();
    demoUnwinding();
    return 0;
}