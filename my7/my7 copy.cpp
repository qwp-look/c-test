#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
using std::cin;
using std::cout;
using std::endl;
using std::getline;
using std::sort;
using std::string;
using std::vector;
int main()
{
    int numberspush = 0;
    vector<int> numbers(10, 0);
    for (auto i = numbers.begin(); i != numbers.end(); ++i)
    {
        numberspush++;
        numbers.push_back(numberspush);
        cout << *i << endl;
    }
    return 0;
}