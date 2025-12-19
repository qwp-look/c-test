#include <iostream>
#include <vector>
using namespace std;

/*
 * 快速排序函数
 * arr   : 要排序的数组
 * left  : 左边界
 * right : 右边界
 */
void quickSort(vector<int> &arr, int left, int right)
{
    if (left >= right)
        return;

    int i = left;
    int j = right;

    // 选择中间元素作为 pivot
    int pivot = arr[left + (right - left) / 2];

    // 分区
    while (i <= j)
    {
        while (arr[i] < pivot)
            i++;
        while (arr[j] > pivot)
            j--;

        if (i <= j)
        {
            swap(arr[i], arr[j]);
            i++;
            j--;
        }
    }

    // 递归左右区间
    if (left < j)
        quickSort(arr, left, j);
    if (i < right)
        quickSort(arr, i, right);
}

int main()
{
    int a = 0;
    vector<int> numberss;

    // 连续读入整数，Ctrl+D (Linux/macOS) 或 Ctrl+Z + Enter (Windows) 结束
    while (cin >> a)
    {
        numberss.push_back(a);
    }

    // 排序
    if (!numberss.empty())
        quickSort(numberss, 0, numberss.size() - 1);

    // 输出
    for (auto i = numberss.begin(); i != numberss.end(); ++i)
    {
        cout << *i << endl;
    }

    return 0;
}
