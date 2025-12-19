#include <iostream>
int main()
{
    int a = 0, b = 0,c = 0;
    /* while (b <= 10)
    {
        a = a + b;
        ++b;
    }
    std::cout << "The sum of numbers from 0 to 10 is: " << a << std::endl;
    return 0;
    */

    /*for (size_t i = 50; i < 101; i++)

    {
        a += i;
    }
    std::cout << "The sum of numbers from 50 to 101 is: " << a << std::endl;
    */

    std::cin >> b >> c;
    for (size_t i = b; i <= c; i++)
    {
        a += i;
    }
    std::cout << "The sum of numbers from " << b << " to " << c << " is: " << a << std::endl;
    return 0;
}