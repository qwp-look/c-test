#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
using std::cin;
using std::cout;
using std::endl;
using std::getline;
using std::string;
int main()
{
    /*
     *    int b;
     *    string a, c, d;
     *    cin >> a >> c >> d;
     *    b = a.size();
     *    cout << "you type " << a << " " << c << " " << d << " " << "it has " << b << " letters" << endl;
     *    return 0;
     */
    string str;
    cout << "请输入一行文本: ";
    getline(cin, str);
    cout << "你输入的文本是: " << str << endl;

    // 统计字母、数字、空格、特殊字符个数
    int letter_count = 0;  // 字母个数
    int digit_count = 0;   // 数字个数
    int space_count = 0;   // 空格个数
    int special_count = 0; // 特殊字符个数
    int total_length = 0;  // 总长度

    // 遍历字符串统计各类字符
    for (char c : str)
    {
        total_length++;
        if (std::isalpha(c))
        {
            letter_count++;
        }
        else if (std::isdigit(c))
        {
            digit_count++;
        }
        else if (c == ' ')
        {
            space_count++;
        }
        else
        {
            special_count++;
        }
    }

    // 输出统计结果
    cout << "\n========== 文本统计结果 ==========" << endl;
    cout << "总长度: " << total_length << " 个字符" << endl;
    cout << "字母个数: " << letter_count << " 个" << endl;
    cout << "数字个数: " << digit_count << " 个" << endl;
    cout << "空格个数: " << space_count << " 个" << endl;
    cout << "特殊字符个数: " << special_count << " 个" << endl;
    cout << "===================================" << endl;

    return 0;
}