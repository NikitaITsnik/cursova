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

struct MenuItem {
    std::string name;
    double price;
};

class Order {
public:
    Order() : items_(new MenuItem[5]), count_(0), capacity_(5), total_(0.0) {}

    ~Order() {
        delete[] items_;
    }

    Order(const Order&) = delete;
    Order& operator=(const Order&) = delete;

    void addItem(const MenuItem& item) {
        if (count_ == capacity_) {
            const int newCapacity = capacity_ * 2;
            MenuItem* expandedItems = new MenuItem[newCapacity];
            for (int i = 0; i < count_; ++i) {
                expandedItems[i] = items_[i];
            }
            delete[] items_;
            items_ = expandedItems;
            capacity_ = newCapacity;
        }

        items_[count_] = item;
        ++count_;
        total_ += item.price;
    }

    void printReceipt() const {
        if (count_ == 0) {
            std::cout << "Заказ пуст. Чек не сформирован.\n";
            return;
        }

        std::cout << "\n========== ЧЕК ==========\n";
        for (int i = 0; i < count_; ++i) {
            std::cout << i + 1 << ". " << items_[i].name << " — "
                      << std::fixed << std::setprecision(2)
                      << items_[i].price << " руб.\n";
        }
        std::cout << "-------------------------\n"
                  << "Итого: " << std::fixed << std::setprecision(2)
                  << total_ << " руб.\n"
                  << "=========================\n";
    }

private:
    MenuItem* items_;
    int count_;
    int capacity_;
    double total_;
};

void printMenu(const MenuItem menu[], int menuSize) {
    std::cout << "\n--- Меню ресторана ---\n";
    for (int i = 0; i < menuSize; ++i) {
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
        } else if (choice >= 1 && choice <= menuSize) {
            order.addItem(menu[choice - 1]);
            std::cout << "Добавлено в заказ: " << menu[choice - 1].name << ".\n";
        } else {
            std::cout << "Такого блюда нет. Выберите номер из меню или 0.\n";
        }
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
