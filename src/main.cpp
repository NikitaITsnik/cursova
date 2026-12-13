#include <iostream>
#include <string>

struct MenuItem {
    std::string name;
    double price;
};

void printMenu(const MenuItem menu[], int menuSize) {
    std::cout << "\n--- Меню ---\n";
    for (int i = 0; i < menuSize; ++i) {
        std::cout << i + 1 << ". " << menu[i].name << " — "
                  << menu[i].price << " руб.\n";
    }
}

int main() {
    const MenuItem menu[] = {
        {"Борщ", 350.0},
        {"Пельмени", 420.0},
        {"Чай", 120.0}
    };
    const int menuSize = static_cast<int>(sizeof(menu) / sizeof(menu[0]));

    bool isRunning = true;
    while (isRunning) {
        std::cout << "\n=== Ресторан: заказы ===\n"
                  << "1. Показать меню\n"
                  << "0. Выход\n"
                  << "Выберите действие: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            std::cout << "Ошибка: введите номер пункта меню.\n";
            return 1;
        }

        switch (choice) {
            case 1:
                printMenu(menu, menuSize);
                break;
            case 0:
                isRunning = false;
                std::cout << "До свидания!\n";
                break;
            default:
                std::cout << "Такого пункта нет. Попробуйте ещё раз.\n";
                break;
        }
    }

    return 0;
}
