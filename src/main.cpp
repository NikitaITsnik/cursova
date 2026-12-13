#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <clocale>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

enum class MenuCategory {
    Salads,
    Soups,
    MainCourses,
    Desserts,
    Drinks
};

struct MenuItem {
    std::string name;
    double price;
    MenuCategory category;
};

struct OrderLine {
    MenuItem item;
    int quantity;
};

const char* getCategoryName(MenuCategory category) {
    switch (category) {
        case MenuCategory::Salads:
            return "Салаты";
        case MenuCategory::Soups:
            return "Супы";
        case MenuCategory::MainCourses:
            return "Горячее";
        case MenuCategory::Desserts:
            return "Десерты";
        case MenuCategory::Drinks:
            return "Напитки";
    }
    return "Другое";
}

class Order {
public:
    Order() : items_(new OrderLine[5]), count_(0), capacity_(5), total_(0.0) {}

    ~Order() {
        delete[] items_;
    }

    Order(const Order&) = delete;
    Order& operator=(const Order&) = delete;

    void addItem(const MenuItem& item, int quantity) {
        for (int i = 0; i < count_; ++i) {
            if (items_[i].item.name == item.name) {
                items_[i].quantity += quantity;
                total_ += item.price * quantity;
                return;
            }
        }

        if (count_ == capacity_) {
            const int newCapacity = capacity_ * 2;
            OrderLine* expandedItems = new OrderLine[newCapacity];
            for (int i = 0; i < count_; ++i) {
                expandedItems[i] = items_[i];
            }
            delete[] items_;
            items_ = expandedItems;
            capacity_ = newCapacity;
        }

        items_[count_].item = item;
        items_[count_].quantity = quantity;
        ++count_;
        total_ += item.price * quantity;
    }

    void printReceipt() const {
        if (count_ == 0) {
            std::cout << "Заказ пуст. Чек не сформирован.\n";
            return;
        }

        std::cout << "\n========== ЧЕК ==========\n";
        for (int i = 0; i < count_; ++i) {
            const double lineTotal = items_[i].item.price * items_[i].quantity;
            std::cout << i + 1 << ". " << items_[i].item.name << " — "
                      << std::fixed << std::setprecision(2)
                      << items_[i].item.price << " руб. x "
                      << items_[i].quantity << " = "
                      << lineTotal << " руб.\n";
        }
        std::cout << "-------------------------\n"
                  << "Итого: " << std::fixed << std::setprecision(2)
                  << total_ << " руб.\n"
                  << "=========================\n";
    }

private:
    OrderLine* items_;
    int count_;
    int capacity_;
    double total_;
};

void printMenu(const MenuItem menu[], int menuSize) {
    std::cout << "\n--- Меню ресторана ---\n";

    for (int i = 0; i < menuSize; ++i) {
        if (i == 0 || menu[i].category != menu[i - 1].category) {
            std::cout << "\n" << getCategoryName(menu[i].category) << ":\n";
        }
        std::cout << i + 1 << ". " << menu[i].name << " — "
                  << std::fixed << std::setprecision(2)
                  << menu[i].price << " руб.\n";
    }
}

void createOrder(const MenuItem menu[], int menuSize) {
    Order order;
    bool isAddingItems = true;

    while (isAddingItems) {
        printMenu(menu, menuSize);
        std::cout << "0. Завершить заказ\n"
                  << "Введите номер блюда: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) {
                std::cout << "\nВвод завершён.\n";
                break;
            }
            std::cout << "Ошибка: введите номер блюда цифрами.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) {
            isAddingItems = false;
            continue;
        }
        if (choice < 1 || choice > menuSize) {
            std::cout << "Такого блюда нет. Выберите номер из меню или 0.\n";
            continue;
        }

        int quantity = 0;
        std::cout << "Количество порций (от 1 до 99): ";
        if (!(std::cin >> quantity)) {
            if (std::cin.eof()) {
                std::cout << "\nВвод завершён.\n";
                break;
            }
            std::cout << "Ошибка: введите количество цифрами.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        if (quantity < 1 || quantity > 99) {
            std::cout << "Количество должно быть от 1 до 99.\n";
            continue;
        }

        order.addItem(menu[choice - 1], quantity);
        std::cout << "Добавлено: " << menu[choice - 1].name
                  << " — " << quantity << " порц.\n";
    }

    order.printReceipt();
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
        {"Салат «Цезарь»", 390.0, MenuCategory::Salads},
        {"Салат овощной", 280.0, MenuCategory::Salads},
        {"Борщ", 350.0, MenuCategory::Soups},
        {"Крем-суп грибной", 320.0, MenuCategory::Soups},
        {"Пельмени", 420.0, MenuCategory::MainCourses},
        {"Курица с рисом", 520.0, MenuCategory::MainCourses},
        {"Чизкейк", 300.0, MenuCategory::Desserts},
        {"Чай", 120.0, MenuCategory::Drinks},
        {"Лимонад", 180.0, MenuCategory::Drinks}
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
            if (std::cin.eof()) {
                std::cout << "\nЗавершение программы.\n";
                break;
            }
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
                createOrder(menu, menuSize);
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
