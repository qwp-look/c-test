#include <iostream>
#include "Sales_item.h"

int main() {
    Sales_item item1, item2;
    std::cout << "请输入两条销售记录 (ISBN 数量 单价)：\n";
    if (!(std::cin >> item1 >> item2)) {
        std::cerr << "❌ 输入错误：格式应为 [ISBN 数量 单价]" << std::endl;
        return 1;
    }

    if (item1.isbn() == item2.isbn()) {
        std::cout << "✅ 合计结果：" << item1 + item2 << std::endl;
    } else {
        std::cerr << "❌ ISBN 不一致，无法相加" << std::endl;
    }

    return 0;
}
