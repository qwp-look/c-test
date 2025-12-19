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
    vector<int> numbers;
    // 使用简单的循环添加元素，避免在迭代时修改容器
    for (int i = 1; i <= 10; ++i)
    {
        numbers.push_back(i);
    }

    // 然后遍历并输出
    for (auto i = numbers.begin(); i != numbers.end(); ++i)
    {
        cout << *i << endl;
    }
    return 0;
}