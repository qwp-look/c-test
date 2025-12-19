#include <iostream>
#include <vector>
using namespace std;
int main()
{
    int a = 0;
    std::vector<int> numberss;
    while (cin >> a)
    {
        numberss.push_back(a);
    }
    for (auto i = numberss.begin(); i != numberss.end(); ++i)
    {
        cout << *i << endl;
    }
    return 0;
}