#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <clocale>
#include <iostream>
#include <limits>
#include <string>

struct MenuItem {
    std::string name;
    double price;
};

void printMenu(const MenuItem menu[], int menuSize) {
    std::cout << "\n--- Меню ресторана ---\n";
    for (int i = 0; i < menuSize; ++i) {
        std::cout << i + 1 << ". " << menu[i].name << " — "
                  << menu[i].price << " руб.\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::setlocale(LC_ALL, ".UTF8");
#else
    std::setlocale(LC_ALL, "");
#endif

    const MenuItem menu[] = {
        {"Борщ", 350.0},
        {"Пельмени", 420.0},
        {"Чай", 120.0}
    };
    const int menuSize = static_cast<int>(sizeof(menu) / sizeof(menu[0]));

    bool isRunning = true;
    while (isRunning) {
        std::cout << "\nВведите номер действия:\n"
                  << "1 — Меню\n"
                  << "2 — Заказ\n"
                  << "0 — Выход\n"
                  << "Ваш выбор: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            std::cout << "Ошибка: введите число из меню.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        switch (choice) {
            case 1:
                printMenu(menu, menuSize);
                break;
            case 2:
                std::cout << "Раздел заказов добавим следующим шагом.\n";
                break;
            case 0:
                isRunning = false;
                std::cout << "До свидания!\n";
                break;
            default:
                std::cout << "Такого пункта нет. Выберите 1, 2 или 0.\n";
                break;
        }
    }

    return 0;
}
