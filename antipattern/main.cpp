#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

void throwInt() { throw 42; }
void throwString() { throw std::string("Invalid integration interval"); }
void throwStd() { throw std::invalid_argument("Invalid integration interval"); }

void sliced()
{
    try { throw std::invalid_argument("Invalid argument"); }
    catch (const std::exception& ex)
    {
        (void)ex;
        throw ex;          
    }
}

void notSliced()
{
    try { throw std::invalid_argument("Invalid argument"); }
    catch (const std::exception&)
    {
        throw;           
    }
}

int main()
{
    std::cout << "=== 1. int exception ===\n";
    try
    {
        try { throwInt(); }
        catch (const std::exception& ex)
        {
            std::cout << "std::exception handler: " << ex.what() << '\n';   
        }
    }
    catch (...)
    {
        std::cout << "Caught only by catch (...) - no type, no what()\n";
    }

    std::cout << "\n=== 2. std::string exception ===\n";
    try
    {
        try { throwString(); }
        catch (const std::exception& ex)
        {
            std::cout << "std::exception handler: " << ex.what() << '\n';   
        }
    }
    catch (...)
    {
        std::cout << "Caught only by catch (...) - no type, no what()\n";
    }

    std::cout << "\n=== 3. std::invalid_argument (recommended) ===\n";
    try { throwStd(); }
    catch (const std::exception& ex)
    {
        std::cout << "Caught std::exception: " << ex.what() << '\n';
    }

    std::cout << "\n=== 4. throw ex; (object slicing) ===\n";
    try { sliced(); }
    catch (const std::invalid_argument&) { std::cout << "Caught invalid_argument\n"; }
    catch (const std::exception&) { std::cout << "Caught base std::exception (type lost)\n"; }

    std::cout << "\n=== 5. throw; (correct rethrow) ===\n";
    try { notSliced(); }
    catch (const std::invalid_argument&) { std::cout << "Caught invalid_argument\n"; }
    catch (const std::exception&) { std::cout << "Caught base std::exception\n"; }

    return 0;
}