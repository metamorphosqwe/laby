#include <iostream>

int main()
{
    system("chcp 65001");
    setlocale(LC_ALL, "ru_RU.UTF-8");
    char first[100];
    char second[100];

    std::cout << "Введите две строки:\n";
    std::cin.get(first, 100);
    std::cout << "Первый get: " << first << '\n';

    std::cin.get(second, 100);
    std::cout << "Второй get: " << second << '\n';

    system("pause");
    return 0;
}