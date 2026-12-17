#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <cmath>
#include <clocale>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

// Категории перечислены в порядке отображения в меню.
enum class MenuCategory {
    Salads,
    Soups,
    MainCourses,
    Desserts,
    Drinks
};

// Данные одного блюда, которые хранятся в меню и копируются в заказ.
struct MenuItem {
    std::string name;
    double price;
    MenuCategory category;
};

// Позиция чека: выбранное блюдо и количество порций.
struct OrderLine {
    MenuItem item;
    int quantity;
};

const char* const kMenuFileName = "menu.csv";
const char* const kLegacyMenuFileName = "menu.txt";
const char* const kReceiptFileName = "receipt.txt";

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

void printMenuItem(const MenuItem& item, int number) {
    std::cout << number << ". " << item.name << " — "
              << std::fixed << std::setprecision(2)
              << item.price << " руб.\n";
}

void printMenu(const MenuItem menu[], int menuSize) {
    std::cout << "\n--- Меню ресторана ---\n";
    if (menuSize == 0) {
        std::cout << "В меню пока нет блюд.\n";
        return;
    }

    for (int i = 0; i < menuSize; ++i) {
        if (i == 0 || menu[i].category != menu[i - 1].category) {
            std::cout << "\n" << getCategoryName(menu[i].category) << ":\n";
        }
        printMenuItem(menu[i], i + 1);
    }
}

// Читает целое число; при ошибке ввода очищает поток и просит повторить ввод.
bool readInteger(const std::string& prompt, int& value) {
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            return true;
        }
        if (std::cin.eof()) {
            return false;
        }

        std::cout << "Ошибка: введите целое число.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

// Не принимает нулевую, отрицательную или некорректную цену.
bool readPositivePrice(double& price) {
    while (true) {
        std::cout << "Цена (больше 0): ";
        if (std::cin >> price) {
            if (std::isfinite(price) && price > 0.0) {
                return true;
            }
            std::cout << "Цена должна быть положительным числом.\n";
            continue;
        }
        if (std::cin.eof()) {
            return false;
        }

        std::cout << "Ошибка: введите цену числом.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

void printCategoryChoices() {
    std::cout << "Категория блюда:\n"
              << "1 — Салаты\n"
              << "2 — Супы\n"
              << "3 — Горячее\n"
              << "4 — Десерты\n"
              << "5 — Напитки\n";
}

bool readCategory(MenuCategory& category) {
    while (true) {
        printCategoryChoices();
        int choice = 0;
        if (!readInteger("Выберите категорию: ", choice)) {
            return false;
        }

        switch (choice) {
            case 1:
                category = MenuCategory::Salads;
                return true;
            case 2:
                category = MenuCategory::Soups;
                return true;
            case 3:
                category = MenuCategory::MainCourses;
                return true;
            case 4:
                category = MenuCategory::Desserts;
                return true;
            case 5:
                category = MenuCategory::Drinks;
                return true;
            default:
                std::cout << "Такой категории нет. Выберите число от 1 до 5.\n";
                break;
        }
    }
}

bool readMenuItemFields(MenuItem& item) {
    std::cout << "Название блюда: ";
    if (!std::getline(std::cin >> std::ws, item.name)) {
        return false;
    }
    if (item.name.find('\t') != std::string::npos) {
        std::cout << "В названии нельзя использовать символ табуляции.\n";
        return false;
    }
    if (!readPositivePrice(item.price)) {
        return false;
    }
    return readCategory(item.category);
}

// Запрещает дубли названий; ignoredIndex используется при изменении блюда.
bool menuContainsName(const MenuItem menu[], int menuSize,
                      const std::string& name, int ignoredIndex = -1) {
    for (int i = 0; i < menuSize; ++i) {
        if (i != ignoredIndex && menu[i].name == name) {
            return true;
        }
    }
    return false;
}

// После добавления или изменения возвращает категории в заданный порядок.
void sortMenuByCategory(MenuItem menu[], int menuSize) {
    for (int i = 1; i < menuSize; ++i) {
        const MenuItem currentItem = menu[i];
        int position = i - 1;
        while (position >= 0 &&
               static_cast<int>(menu[position].category) >
                   static_cast<int>(currentItem.category)) {
            menu[position + 1] = menu[position];
            --position;
        }
        menu[position + 1] = currentItem;
    }
}

// При заполнении массива увеличивает его вместимость, сохраняя уже добавленные блюда.
void addMenuItem(MenuItem*& menu, int& menuSize, int& menuCapacity,
                 const MenuItem& item) {
    if (menuSize == menuCapacity) {
        const int newCapacity = menuCapacity * 2;
        MenuItem* expandedMenu = new MenuItem[newCapacity];
        for (int i = 0; i < menuSize; ++i) {
            expandedMenu[i] = menu[i];
        }
        delete[] menu;
        menu = expandedMenu;
        menuCapacity = newCapacity;
    }

    menu[menuSize] = item;
    ++menuSize;
    sortMenuByCategory(menu, menuSize);
}

// Разбирает одну CSV-строку, учитывая кавычки и экранированные кавычки.
bool parseCsvRow(const std::string& line, std::string& name,
                 std::string& priceText, std::string& categoryText) {
    std::string fields[3];
    int fieldIndex = 0;
    bool insideQuotes = false;
    bool quoteClosed = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char character = line[i];
        if (insideQuotes) {
            if (character == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    fields[fieldIndex] += '"';
                    ++i;
                } else {
                    insideQuotes = false;
                    quoteClosed = true;
                }
            } else {
                fields[fieldIndex] += character;
            }
        } else if (quoteClosed) {
            if (character != ',') {
                return false;
            }
            ++fieldIndex;
            quoteClosed = false;
            if (fieldIndex >= 3) {
                return false;
            }
        } else if (character == ',') {
            ++fieldIndex;
            if (fieldIndex >= 3) {
                return false;
            }
        } else if (character == '"') {
            if (!fields[fieldIndex].empty()) {
                return false;
            }
            insideQuotes = true;
        } else {
            fields[fieldIndex] += character;
        }
    }

    if (insideQuotes || fieldIndex != 2) {
        return false;
    }
    name = fields[0];
    priceText = fields[1];
    categoryText = fields[2];
    return true;
}

// Экранирует CSV-поле, если в нем есть запятая, кавычка или перевод строки.
void writeCsvField(std::ostream& output, const std::string& value) {
    const bool needsQuotes = value.find(',') != std::string::npos ||
                             value.find('"') != std::string::npos ||
                             value.find('\n') != std::string::npos ||
                             value.find('\r') != std::string::npos;
    if (!needsQuotes) {
        output << value;
        return;
    }

    output << '"';
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '"') {
            output << '"';
        }
        output << value[i];
    }
    output << '"';
}

// Сохраняет меню в CSV: название, цена и номер категории.
bool saveMenuToFile(const MenuItem menu[], int menuSize) {
    std::ofstream output(kMenuFileName, std::ios::out | std::ios::trunc);
    if (!output) {
        return false;
    }

    output << "название,цена,категория\n";
    for (int i = 0; i < menuSize; ++i) {
        writeCsvField(output, menu[i].name);
        output << ',' << std::setprecision(17) << menu[i].price << ','
               << static_cast<int>(menu[i].category) << '\n';
    }
    return output.good();
}

// Читает CSV или прежний TSV; неверные записи пропускает с предупреждением.
bool loadMenuFromFile(MenuItem*& menu, int& menuSize, int& menuCapacity,
                      const char* fileName, bool isCsv) {
    std::ifstream input(fileName);
    if (!input) {
        return false;
    }

    int loadedSize = 0;
    int loadedCapacity = 10;
    int invalidRows = 0;
    MenuItem* loadedMenu = new MenuItem[loadedCapacity];
    std::string line;
    bool isFirstLine = true;

    while (std::getline(input, line)) {
        if (isFirstLine && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        isFirstLine = false;

        if (line.empty() || (isCsv && line == "название,цена,категория")) {
            continue;
        }

        std::string name;
        std::string priceText;
        std::string categoryText;
        bool rowParsed = false;
        if (isCsv) {
            rowParsed = parseCsvRow(line, name, priceText, categoryText);
        } else {
            std::istringstream row(line);
            std::string unexpectedField;
            rowParsed = std::getline(row, name, '\t') &&
                        std::getline(row, priceText, '\t') &&
                        std::getline(row, categoryText) &&
                        !std::getline(row, unexpectedField);
        }
        if (!rowParsed) {
            ++invalidRows;
            continue;
        }

        double price = 0.0;
        int categoryNumber = -1;
        char extraCharacter = '\0';
        std::istringstream priceInput(priceText);
        std::istringstream categoryInput(categoryText);
        if (name.empty() || !(priceInput >> price) ||
            (priceInput >> extraCharacter) || !std::isfinite(price) || price <= 0.0 ||
            !(categoryInput >> categoryNumber) || (categoryInput >> extraCharacter) ||
            categoryNumber < static_cast<int>(MenuCategory::Salads) ||
            categoryNumber > static_cast<int>(MenuCategory::Drinks) ||
            menuContainsName(loadedMenu, loadedSize, name)) {
            ++invalidRows;
            continue;
        }

        MenuItem item = {name, price, static_cast<MenuCategory>(categoryNumber)};
        addMenuItem(loadedMenu, loadedSize, loadedCapacity, item);
    }

    if (input.bad()) {
        delete[] loadedMenu;
        return false;
    }

    delete[] menu;
    menu = loadedMenu;
    menuSize = loadedSize;
    menuCapacity = loadedCapacity;

    if (invalidRows > 0) {
        std::cout << "Предупреждение: пропущено некорректных строк файла: "
                  << invalidRows << ".\n";
    }
    return true;
}

void searchMenu(const MenuItem menu[], int menuSize) {
    std::string query;
    std::cout << "Введите часть названия блюда: ";
    if (!std::getline(std::cin >> std::ws, query)) {
        return;
    }

    int matches = 0;
    for (int i = 0; i < menuSize; ++i) {
        if (menu[i].name.find(query) != std::string::npos) {
            std::cout << getCategoryName(menu[i].category) << " — ";
            printMenuItem(menu[i], i + 1);
            ++matches;
        }
    }
    if (matches == 0) {
        std::cout << "Блюда по запросу не найдены.\n";
    }
}

bool readYesNo(const std::string& prompt, bool& answer) {
    while (true) {
        int choice = -1;
        if (!readInteger(prompt, choice)) {
            return false;
        }
        if (choice == 0 || choice == 1) {
            answer = choice == 1;
            return true;
        }
        std::cout << "Введите 1 для ответа «Да» или 0 для ответа «Нет».\n";
    }
}

void editMenuItem(MenuItem menu[], int menuSize) {
    if (menuSize == 0) {
        std::cout << "Меню пустое. Изменять нечего.\n";
        return;
    }

    printMenu(menu, menuSize);
    int number = 0;
    if (!readInteger("Номер блюда для изменения: ", number)) {
        return;
    }
    if (number < 1 || number > menuSize) {
        std::cout << "Блюда с таким номером нет.\n";
        return;
    }

    MenuItem updatedItem = menu[number - 1];
    bool changeName = false;
    if (!readYesNo("Нужно изменить название? 1 — Да, 0 — Нет: ", changeName)) {
        return;
    }
    if (changeName) {
        std::cout << "Новое название блюда: ";
        if (!std::getline(std::cin >> std::ws, updatedItem.name)) {
            return;
        }
        if (updatedItem.name.find('\t') != std::string::npos) {
            std::cout << "В названии нельзя использовать символ табуляции.\n";
            return;
        }
    } else {
        std::cout << "Название останется прежним: " << updatedItem.name << ".\n";
    }
    if (!readPositivePrice(updatedItem.price)) {
        return;
    }
    std::cout << "Категория останется прежней: "
              << getCategoryName(updatedItem.category) << ".\n";

    if (menuContainsName(menu, menuSize, updatedItem.name, number - 1)) {
        std::cout << "Блюдо с таким названием уже есть. Изменения отменены.\n";
        return;
    }
    menu[number - 1] = updatedItem;
    sortMenuByCategory(menu, menuSize);
    if (saveMenuToFile(menu, menuSize)) {
        std::cout << "Блюдо обновлено; меню сохранено в файл "
                  << kMenuFileName << ".\n";
    } else {
        std::cout << "Блюдо обновлено в программе, но сохранить файл не удалось.\n";
    }
}

void removeMenuItem(MenuItem menu[], int& menuSize) {
    if (menuSize == 0) {
        std::cout << "Меню пустое. Удалять нечего.\n";
        return;
    }

    printMenu(menu, menuSize);
    int number = 0;
    if (!readInteger("Номер блюда для удаления: ", number)) {
        return;
    }
    if (number < 1 || number > menuSize) {
        std::cout << "Блюда с таким номером нет.\n";
        return;
    }

    int confirmation = 0;
    if (!readInteger("Удалить блюдо? 1 — Да, 0 — Нет: ", confirmation)) {
        return;
    }
    if (confirmation != 1) {
        std::cout << "Удаление отменено.\n";
        return;
    }

    for (int i = number - 1; i < menuSize - 1; ++i) {
        menu[i] = menu[i + 1];
    }
    --menuSize;
    if (saveMenuToFile(menu, menuSize)) {
        std::cout << "Блюдо удалено; меню сохранено в файл "
                  << kMenuFileName << ".\n";
    } else {
        std::cout << "Блюдо удалено из программы, но сохранить файл не удалось.\n";
    }
}

// Заказ владеет динамическим массивом позиций и освобождает память в деструкторе.
class Order {
public:
    Order() : items_(new OrderLine[5]), count_(0), capacity_(5), total_(0.0) {}

    ~Order() {
        // Освобождаем буфер, выделенный конструктором или при расширении массива.
        delete[] items_;
    }

    Order(const Order&) = delete;
    Order& operator=(const Order&) = delete;

    // Повторно выбранное блюдо объединяется с уже имеющейся позицией.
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

    int itemCount() const {
        return count_;
    }

    // Пересчитывает итоговую сумму после изменения числа порций.
    bool updateQuantity(int position, int newQuantity) {
        if (position < 1 || position > count_ || newQuantity < 1 || newQuantity > 99) {
            return false;
        }

        OrderLine& line = items_[position - 1];
        total_ += line.item.price * (newQuantity - line.quantity);
        line.quantity = newQuantity;
        return true;
    }

    // Удаляет позицию и сдвигает оставшиеся элементы массива.
    bool removeItem(int position) {
        if (position < 1 || position > count_) {
            return false;
        }

        const int index = position - 1;
        total_ -= items_[index].item.price * items_[index].quantity;
        for (int i = index; i < count_ - 1; ++i) {
            items_[i] = items_[i + 1];
        }
        --count_;
        if (count_ == 0) {
            total_ = 0.0;
        }
        return true;
    }

    // Очищает заказ, не освобождая буфер, чтобы его можно было использовать повторно.
    void clear() {
        count_ = 0;
        total_ = 0.0;
    }

    void printReceipt() const {
        if (count_ == 0) {
            std::cout << "Заказ пуст. Чек не сформирован.\n";
            return;
        }
        printReceiptTo(std::cout);
    }

    // Добавляет чек в конец файла, не стирая чеки предыдущих заказов.
    bool appendReceiptToFile() const {
        if (count_ == 0) {
            return false;
        }

        std::ofstream output(kReceiptFileName, std::ios::out | std::ios::app);
        if (!output) {
            return false;
        }
        output << '\n';
        printReceiptTo(output);
        output << '\n';
        return output.good();
    }

private:
    // Одинаково форматирует чек для вывода в консоль и записи в файл.
    void printReceiptTo(std::ostream& output) const {
        output << "========== ЧЕК ==========\n";
        for (int i = 0; i < count_; ++i) {
            const double lineTotal = items_[i].item.price * items_[i].quantity;
            output << i + 1 << ". " << items_[i].item.name << " — "
                   << std::fixed << std::setprecision(2)
                   << items_[i].item.price << " руб. x "
                   << items_[i].quantity << " = "
                   << lineTotal << " руб.\n";
        }
        output << "-------------------------\n"
               << "Итого: " << std::fixed << std::setprecision(2)
               << total_ << " руб.\n"
               << "=========================\n";
    }

    OrderLine* items_;
    int count_;
    int capacity_;
    double total_;
};

// Управляет заказом до подтверждения завершения оформления.
void createOrder(const MenuItem menu[], int menuSize) {
    Order order;
    bool isManagingOrder = true;

    while (isManagingOrder) {
        std::cout << "\n--- Работа с заказом ---\n"
                  << "1 — Добавить блюдо\n"
                  << "2 — Изменить количество\n"
                  << "3 — Удалить позицию\n"
                  << "4 — Показать заказ\n"
                  << "5 — Очистить заказ\n"
                  << "0 — Завершить оформление\n";

        int action = -1;
        if (!readInteger("Выберите действие: ", action)) {
            std::cout << "\nВвод завершён.\n";
            break;
        }

        switch (action) {
            case 1: {
                if (menuSize == 0) {
                    std::cout << "Сначала добавьте блюда в меню.\n";
                    break;
                }
                printMenu(menu, menuSize);
                int dishNumber = 0;
                if (!readInteger("Номер блюда: ", dishNumber)) {
                    isManagingOrder = false;
                    break;
                }
                if (dishNumber < 1 || dishNumber > menuSize) {
                    std::cout << "Блюда с таким номером нет.\n";
                    break;
                }

                int quantity = 0;
                if (!readInteger("Количество порций (от 1 до 99): ", quantity)) {
                    isManagingOrder = false;
                    break;
                }
                if (quantity < 1 || quantity > 99) {
                    std::cout << "Количество должно быть от 1 до 99.\n";
                    break;
                }
                order.addItem(menu[dishNumber - 1], quantity);
                std::cout << "Добавлено: " << menu[dishNumber - 1].name
                          << " — " << quantity << " порц.\n";
                break;
            }
            case 2: {
                if (order.itemCount() == 0) {
                    std::cout << "Заказ пуст.\n";
                    break;
                }
                order.printReceipt();
                int position = 0;
                if (!readInteger("Номер позиции для изменения: ", position)) {
                    isManagingOrder = false;
                    break;
                }
                int quantity = 0;
                if (!readInteger("Новое количество порций (от 1 до 99): ", quantity)) {
                    isManagingOrder = false;
                    break;
                }
                if (!order.updateQuantity(position, quantity)) {
                    std::cout << "Проверьте номер позиции и количество порций.\n";
                } else {
                    std::cout << "Количество обновлено.\n";
                }
                break;
            }
            case 3: {
                if (order.itemCount() == 0) {
                    std::cout << "Заказ пуст.\n";
                    break;
                }
                order.printReceipt();
                int position = 0;
                if (!readInteger("Номер позиции для удаления: ", position)) {
                    isManagingOrder = false;
                    break;
                }
                if (position < 1 || position > order.itemCount()) {
                    std::cout << "Позиции с таким номером нет.\n";
                    break;
                }
                int confirmation = 0;
                if (!readInteger("Удалить позицию? 1 — Да, 0 — Нет: ", confirmation)) {
                    isManagingOrder = false;
                    break;
                }
                if (confirmation == 1 && order.removeItem(position)) {
                    std::cout << "Позиция удалена.\n";
                } else {
                    std::cout << "Удаление отменено.\n";
                }
                break;
            }
            case 4:
                order.printReceipt();
                break;
            case 5: {
                if (order.itemCount() == 0) {
                    std::cout << "Заказ уже пуст.\n";
                    break;
                }
                int confirmation = 0;
                if (!readInteger("Очистить весь заказ? 1 — Да, 0 — Нет: ", confirmation)) {
                    isManagingOrder = false;
                    break;
                }
                if (confirmation == 1) {
                    order.clear();
                    std::cout << "Заказ очищен.\n";
                } else {
                    std::cout << "Очистка отменена.\n";
                }
                break;
            }
            case 0:
                isManagingOrder = false;
                break;
            default:
                std::cout << "Такого пункта нет. Выберите число от 0 до 5.\n";
                break;
        }
    }

    order.printReceipt();
    if (order.itemCount() > 0) {
        if (order.appendReceiptToFile()) {
            std::cout << "Чек сохранён в файл " << kReceiptFileName << ".\n";
        } else {
            std::cout << "Не удалось сохранить чек в файл "
                      << kReceiptFileName << ".\n";
        }
    }
}

// Обрабатывает поиск и операции добавления, изменения и удаления блюд.
void manageMenu(MenuItem*& menu, int& menuSize, int& menuCapacity) {
    bool isManaging = true;
    while (isManaging) {
        std::cout << "\n--- Управление меню ---\n"
                  << "1 — Показать блюда\n"
                  << "2 — Найти блюдо\n"
                  << "3 — Добавить блюдо\n"
                  << "4 — Изменить блюдо\n"
                  << "5 — Удалить блюдо\n"
                  << "0 — Назад\n";

        int action = -1;
        if (!readInteger("Выберите действие: ", action)) {
            return;
        }

        switch (action) {
            case 1:
                printMenu(menu, menuSize);
                break;
            case 2:
                searchMenu(menu, menuSize);
                break;
            case 3: {
                MenuItem newItem;
                if (readMenuItemFields(newItem)) {
                    if (menuContainsName(menu, menuSize, newItem.name)) {
                        std::cout << "Блюдо с таким названием уже есть.\n";
                    } else {
                        addMenuItem(menu, menuSize, menuCapacity, newItem);
                        if (saveMenuToFile(menu, menuSize)) {
                            std::cout << "Блюдо добавлено; меню сохранено в файл "
                                      << kMenuFileName << ".\n";
                        } else {
                            std::cout << "Блюдо добавлено в программу, но сохранить файл не удалось.\n";
                        }
                    }
                }
                break;
            }
            case 4:
                editMenuItem(menu, menuSize);
                break;
            case 5:
                removeMenuItem(menu, menuSize);
                break;
            case 0:
                isManaging = false;
                break;
            default:
                std::cout << "Такого пункта нет. Выберите число от 0 до 5.\n";
                break;
        }
    }
}

// Показывает приветственную заставку перед началом работы с меню.
void printWelcomeScreen() {
    std::cout << "\n"
              << "============================================================\n"
              << "                 РЕСТОРАН — МЕНЮ И ЗАКАЗЫ\n"
              << "          Консольная система оформления заказов\n"
              << "============================================================\n"
              << "Добро пожаловать!\n\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::setlocale(LC_ALL, ".UTF8");
#else
    std::setlocale(LC_ALL, "");
#endif

    printWelcomeScreen();

    const MenuItem sampleMenu[] = {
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
    const int sampleMenuSize = static_cast<int>(sizeof(sampleMenu) / sizeof(sampleMenu[0]));
    int menuCapacity = 10;
    int menuSize = sampleMenuSize;
    MenuItem* menu = new MenuItem[menuCapacity];
    for (int i = 0; i < menuSize; ++i) {
        menu[i] = sampleMenu[i];
    }

    if (loadMenuFromFile(menu, menuSize, menuCapacity, kMenuFileName, true)) {
        std::cout << "Меню загружено из файла " << kMenuFileName << ".\n";
    } else if (loadMenuFromFile(menu, menuSize, menuCapacity,
                                kLegacyMenuFileName, false)) {
        std::cout << "Меню перенесено из старого файла "
                  << kLegacyMenuFileName << ".\n";
        if (saveMenuToFile(menu, menuSize)) {
            std::cout << "Копия меню сохранена в формате CSV: "
                      << kMenuFileName << ".\n";
        } else {
            std::cout << "Не удалось сохранить меню в файл "
                      << kMenuFileName << ".\n";
        }
    } else {
        std::cout << "Файлы меню не найдены или недоступны. Используются примеры.\n";
        if (!saveMenuToFile(menu, menuSize)) {
            std::cout << "Не удалось создать файл меню " << kMenuFileName << ".\n";
        }
    }

    bool isRunning = true;
    while (isRunning) {
        std::cout << "\nВведите номер действия:\n"
                  << "1 — Показать меню\n"
                  << "2 — Оформить заказ\n"
                  << "3 — Управление меню\n"
                  << "0 — Выход\n";

        int choice = -1;
        if (!readInteger("Ваш выбор: ", choice)) {
            std::cout << "\nЗавершение программы.\n";
            break;
        }

        switch (choice) {
            case 1:
                printMenu(menu, menuSize);
                break;
            case 2:
                createOrder(menu, menuSize);
                break;
            case 3:
                manageMenu(menu, menuSize, menuCapacity);
                break;
            case 0:
                isRunning = false;
                std::cout << "До свидания!\n";
                break;
            default:
                std::cout << "Такого пункта нет. Выберите 1, 2, 3 или 0.\n";
                break;
        }
    }

    delete[] menu;
    return 0;
}
