#include <iostream>
int main()
{
    int allsum = 0, val = 0;
    std::cout << "请输入一系列整数 (以非数字结束)：\n";
    if (std::cin >> allsum)
    {
        int count = 1;
        /* code */
        while (std::cin >> val)
        {
            if (val == allsum)
            {
                ++count;
            }
            else
            {
                std::cout << "数字 " << allsum << " 出现了 " << count << " 次" << std::endl;
                allsum = val;
                count = 1;
            }
        }
        std::cout << "数字 " << allsum << " 出现了 " << count << " 次" << std::endl;
    }
    return 0;
}