#include <iostream>
int main()
{
    /*
    unsigned b = 10;
    int c = -42;
    std::cout << "b + c = " << b + c << std::endl;
    std::cout << "b - c = " << b - c << std::endl;
    std::cout << "b * c = " << b * c << std::endl;
    std::cout << "b / c = " << b / c << std::endl;
    std::cout << "b % c = " << b % c << std::endl;
    int i(2);
    int &r = i;
    r = 5;
    std::cout << "i 的值是: " << i << std::endl;
    return 0;
    */
    long long a = 1145141919810;
    long long &b = a;
    long long *p = &a;
    std::cout << "a = " << *p << std::endl;
    int *p2 = nullptr;
    std::cout << "p2 = " << p2 << std::endl;
    if (p)
    {
        /* code */
        std::cout << 1 << std::endl;
        if (p2)
        {
            std::cout << 2 << std::endl;
        }
        else
        {
            std::cout << 3 << std::endl;
        }
    }
    long long **pp = &p;
    std::cout << "**pp = " << **pp << std::endl;

    std::cout << "\n"
              << b << std::endl;

    return 0;
}