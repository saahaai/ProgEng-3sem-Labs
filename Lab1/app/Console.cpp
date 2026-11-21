#include "Console.h"

#include "AVLTree.h"

#include <algorithm>
#include <charconv>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
std::string Line(const char* prompt) {
    std::cout << prompt << std::flush;
    std::string text;
    if (!std::getline(std::cin, text)) throw std::ios_base::failure("Конец ввода");
    return text;
}

template <typename T>
T Read(const char* prompt) {
    const auto text = Line(prompt);
    if constexpr (std::is_same_v<T, std::string>) {
        return text;
    } else {
        std::istringstream input(text);
        input.imbue(std::locale::classic());
        T value{};
        if (!(input >> value)) throw std::invalid_argument("Ожидалось число допустимого диапазона.");
        input >> std::ws;
        if (!input.eof()) throw std::invalid_argument("После числа обнаружены лишние символы.");
        if constexpr (std::is_floating_point_v<T>) {
            if (!std::isfinite(value)) throw std::invalid_argument("Введите конечное число, дробная часть — через точку.");
        }
        return value;
    }
}

int Choice(const char* menu, int maximum) {
    std::cout << menu;
    const int choice = Read<int>("Команда: ");
    if (choice < 0 || choice > maximum) throw std::invalid_argument("Нет такой команды.");
    return choice;
}

template <typename T>
void Value(const T& value, std::ostream& output = std::cout) {
    if constexpr (std::is_same_v<T, std::string>) output << std::quoted(value);
    else if constexpr (std::is_floating_point_v<T>) {
        // Кратчайшая запись, которая при чтении даёт то же значение.
        char buffer[std::numeric_limits<T>::max_digits10 + 16];
        const auto result = std::to_chars(std::begin(buffer), std::end(buffer), value);
        if (result.ec != std::errc{}) throw std::invalid_argument("Не удалось отобразить число.");
        output.write(buffer, result.ptr - buffer);
    } else output << value;
}

template <typename T>
void Show(const AVLTree<T, T>& tree) {
    if (tree.Empty()) { std::cout << "Дерево пусто.\n"; return; }
    std::vector<std::tuple<std::size_t, char, std::string>> nodes;
    tree.TraverseStructure([&](const T& key, const T& value, std::size_t depth, char side) {
        std::ostringstream output;
        output.imbue(std::locale::classic());
        Value(key, output);
        output << " : ";
        Value(value, output);
        std::string text;
        for (unsigned char c : output.str()) {
            // Значение с переводом строки не должно разрывать рисунок.
            if (c == '\n') text += "\\n";
            else if (c == '\r') text += "\\r";
            else if (c == '\t') text += "\\t";
            else if (c < 32 || c == 127) {
                const char* hex = "0123456789ABCDEF";
                text += "\\x";
                text += hex[c / 16];
                text += hex[c % 16];
            } else text += static_cast<char>(c);
        }
        nodes.emplace_back(depth, side, std::move(text));
    });

    // Рисунок поддерева: строки, ширина и столбец его корня.
    using Picture = std::tuple<std::vector<std::string>, std::size_t, std::size_t>;
    std::size_t position = 0;
    auto draw = [&](auto&& self) -> Picture {
        const auto& node = nodes[position++];
        const auto depth = std::get<0>(node);
        const auto& text = std::get<2>(node);
        // Русская буква UTF-8 занимает два байта, но один столбец.
        const std::size_t width = std::count_if(text.begin(), text.end(), [](unsigned char c) {
            return (c & 0xC0) != 0x80;
        });
        auto hasChild = [&](char side) {
            return position < nodes.size() && std::get<0>(nodes[position]) == depth + 1
                   && std::get<1>(nodes[position]) == side;
        };
        auto [left, leftWidth, leftRoot] = hasChild('L') ? self(self) : Picture{};
        auto [right, rightWidth, rightRoot] = hasChild('P') ? self(self) : Picture{};
        if (left.empty() && right.empty()) return {{text}, width, width / 2};

        const bool hasLeft = !left.empty(), hasRight = !right.empty();
        std::size_t leftStart = 0, rightStart = 0, root = 0, distance = 2;
        if (hasLeft && hasRight) {
            rightStart = leftWidth + width;
            // Оба ребёнка равноудалены от родителя: ветви идут по диагонали.
            if ((rightStart + rightRoot - leftRoot) % 2 != 0) ++rightStart;
            root = (leftRoot + rightStart + rightRoot) / 2;
            distance = root - leftRoot;
        } else if (hasLeft) {
            root = leftRoot + distance;
            if (root < width / 2) {
                leftStart = width / 2 - root;
                root += leftStart;
            }
        } else {
            root = std::max(width / 2, rightRoot > distance ? rightRoot - distance : 0);
            rightStart = root + distance - rightRoot;
        }
        const auto labelStart = root - width / 2;
        const auto pictureWidth = std::max(labelStart + width,
                                          std::max(leftStart + leftWidth, rightStart + rightWidth));
        std::vector<std::string> rows;
        rows.push_back(std::string(labelStart, ' ') + text
                       + std::string(pictureWidth - labelStart - width, ' '));
        const auto branchRows = distance > 1 ? distance - 1 : 1;
        for (std::size_t row = 1; row <= branchRows; ++row) {
            std::string branches(pictureWidth, ' ');
            const auto offset = std::min(row, distance);
            if (hasLeft) branches[root - offset] = '/';
            if (hasRight) branches[root + offset] = '\\';
            rows.push_back(std::move(branches));
        }
        const auto height = std::max(left.size(), right.size());
        left.resize(height, std::string(leftWidth, ' '));
        right.resize(height, std::string(rightWidth, ' '));
        for (std::size_t row = 0; row < height; ++row) {
            std::string line;
            std::size_t used = 0;
            if (hasLeft) {
                line = std::string(leftStart, ' ') + left[row];
                used = leftStart + leftWidth;
            }
            if (hasRight) {
                line += std::string(rightStart - used, ' ') + right[row];
                used = rightStart + rightWidth;
            }
            rows.push_back(line + std::string(pictureWidth - used, ' '));
        }
        return {std::move(rows), pictureWidth, root};
    };
    const auto picture = draw(draw);
    for (const auto& row : std::get<0>(picture)) {
        const auto end = row.find_last_not_of(' ');
        std::cout << (end == std::string::npos ? "" : row.substr(0, end + 1)) << '\n';
    }
}

template <typename T>
void List(const AVLTree<T, T>& tree, typename AVLTree<T, T>::Order order, bool threaded = false) {
    if (threaded && !tree.IsThreaded()) {
        std::cout << "Нет действующей прошивки. Сначала создайте её.\n";
        return;
    }
    std::cout << "Элементы: ";
    auto print = [](const T& key, const T& value) { Value(key); std::cout << " : "; Value(value); std::cout << "  "; };
    if (threaded) tree.TraverseThreaded(print);
    else {
        auto list = [&](auto first, auto last) {
            for (; first != last; ++first) print(first->GetKey(), first->GetValue());
        };
        using O = typename AVLTree<T, T>::Order;
        switch (order) {
        case O::KLP: list(tree.template begin<O::KLP>(), tree.template end<O::KLP>()); break;
        case O::KPL: list(tree.template begin<O::KPL>(), tree.template end<O::KPL>()); break;
        case O::LKP: list(tree.template begin<O::LKP>(), tree.template end<O::LKP>()); break;
        case O::LPK: list(tree.template begin<O::LPK>(), tree.template end<O::LPK>()); break;
        case O::PKL: list(tree.template begin<O::PKL>(), tree.template end<O::PKL>()); break;
        case O::PLK: list(tree.template begin<O::PLK>(), tree.template end<O::PLK>()); break;
        }
    }
    std::cout << (tree.Empty() ? "(пусто)\n" : "\n");
}

template <typename T>
bool SelectOrder(typename AVLTree<T, T>::Order& order) {
    const int selected = Choice("1. КЛП  2. КПЛ  3. ЛКП  4. ЛПК  5. ПКЛ  6. ПЛК\n0. Назад\n", 6);
    if (!selected) return false;
    order = static_cast<typename AVLTree<T, T>::Order>(selected - 1);
    return true;
}

template <typename T>
T NumericMap(T value, T parameter, int operation) {
    if constexpr (std::is_same_v<T, int>) {
        const long long a = value, b = parameter;
        const long long mapped = operation == 1 ? a + b : operation == 2 ? a * b : -a;
        if (mapped < std::numeric_limits<int>::min() || mapped > std::numeric_limits<int>::max())
            throw std::invalid_argument("Результат преобразования выходит за диапазон целого числа.");
        return static_cast<int>(mapped);
    } else {
        const T mapped = operation == 1 ? value + parameter : operation == 2 ? value * parameter : -value;
        if (!std::isfinite(mapped)) throw std::invalid_argument("Переполнение при преобразовании числа.");
        return mapped;
    }
}

template <typename T>
bool MapTree(const AVLTree<T, T>& tree, AVLTree<T, T>& result) {
    if constexpr (std::is_same_v<T, std::string>) {
        const int op = Choice("Преобразование: 1. Добавить префикс  2. Добавить суффикс\n0. Назад\n", 2);
        if (!op) return false;
        const auto text = Line("Текст: ");
        result = tree.Map([&](const T& value) { return op == 1 ? text + value : value + text; });
    } else {
        const int op = Choice("Преобразование: 1. Прибавить число  2. Умножить на число  3. Сменить знак\n0. Назад\n", 3);
        if (!op) return false;
        const T parameter = op == 3 ? T{} : Read<T>("Параметр: ");
        result = tree.Map([&](T value) { return NumericMap(value, parameter, op); });
    }
    return true;
}

template <typename T>
bool FilterTree(const AVLTree<T, T>& tree, AVLTree<T, T>& result) {
    if constexpr (std::is_same_v<T, std::string>) {
        const int op = Choice("Фильтр: 1. Содержит текст  2. Начинается с текста  3. Длина не меньше заданной\n0. Назад\n", 3);
        if (!op) return false;
        if (op == 3) {
            const int length = Read<int>("Минимальная длина в байтах: ");
            if (length < 0) throw std::invalid_argument("Длина не может быть отрицательной.");
            result = tree.Where([&](const T& value) { return value.size() >= static_cast<std::size_t>(length); });
        } else {
            const auto text = Line("Текст: ");
            result = tree.Where([&](const T& value) {
                return op == 1 ? value.find(text) != T::npos : value.compare(0, text.size(), text) == 0;
            });
        }
    } else {
        const int op = Choice("Фильтр: 1. Больше границы  2. Меньше границы  3. В закрытом интервале\n0. Назад\n", 3);
        if (!op) return false;
        const T lower = Read<T>(op == 3 ? "Нижняя граница: " : "Граница: ");
        const T upper = op == 3 ? Read<T>("Верхняя граница: ") : lower;
        if (op == 3 && upper < lower) throw std::invalid_argument("Верхняя граница меньше нижней.");
        result = tree.Where([&](T value) {
            return op == 1 ? value > lower : op == 2 ? value < lower : value >= lower && value <= upper;
        });
    }
    return true;
}

template <typename T>
void FoldTree(const AVLTree<T, T>& tree, typename AVLTree<T, T>::Order order) {
    if constexpr (std::is_same_v<T, std::string>) {
        const int op = Choice("Свёртка: 1. Соединить строки  2. Сумма длин в байтах\n0. Назад\n", 2);
        if (!op) return;
        if (op == 1) {
            const auto separator = Line("Разделитель: ");
            bool first = true;
            const auto text = tree.Reduce(std::string{}, [&](std::string acc, const T& value) {
                if (!first) acc += separator;
                first = false;
                return acc + value;
            }, order);
            std::cout << "Результат: " << std::quoted(text) << '\n';
        } else {
            const auto length = tree.Reduce(std::size_t{}, [](std::size_t sum, const T& value) {
                if (value.size() > std::numeric_limits<std::size_t>::max() - sum)
                    throw std::invalid_argument("Переполнение суммы длин.");
                return sum + value.size();
            }, order);
            std::cout << "Сумма длин: " << length << '\n';
        }
    } else {
        const int op = Choice("Свёртка: 1. Сумма  2. Произведение  3. Минимум  4. Максимум\n0. Назад\n", 4);
        if (!op) return;
        if (tree.Empty() && op >= 3) { std::cout << "У пустого дерева нет экстремума.\n"; return; }
        const long double initial = op == 1 ? 0 : op == 2 ? 1 : op == 3
            ? std::numeric_limits<long double>::infinity() : -std::numeric_limits<long double>::infinity();
        const auto value = tree.Reduce(initial, [&](long double acc, T item) {
            const long double next = op == 1 ? acc + item : op == 2 ? acc * item : op == 3
                ? std::min(acc, static_cast<long double>(item)) : std::max(acc, static_cast<long double>(item));
            if (!std::isfinite(next)) throw std::invalid_argument("Переполнение результата свёртки.");
            return next;
        }, order);
        std::cout << "Результат: " << std::setprecision(std::numeric_limits<long double>::max_digits10) << value << '\n';
    }
}

template <typename T>
void Run(const char* type) {
    using Tree = AVLTree<T, T>;
    Tree a, b, result;
    bool activeB = false, ready = false;
    auto order = Tree::Order::LKP;
    // Порядок относится к конкретному дереву; актуальность проверяет IsThreaded().
    auto threadOrderA = order, threadOrderB = order;
    int category = 0;
    const char* orders[] = {"КЛП", "КПЛ", "ЛКП", "ЛПК", "ПКЛ", "ПЛК"};
    while (true) {
        try {
            Tree& active = activeB ? b : a;
            auto& threadOrder = activeB ? threadOrderB : threadOrderA;
            std::cout << "\nТип: " << type << " | Активное дерево: " << (activeB ? 'B' : 'A')
                      << " | Обход: " << orders[static_cast<int>(order)] << '\n';
            if (!category) {
                category = Choice(
                    "1. Выбрать A или B\n2. Создание и элементы\n3. Просмотр и обходы\n"
                    "4. Прошивка\n5. Обработка: преобразование, фильтр, свёртка\n"
                    "6. Слияние и поддеревья\n7. Сохранение и восстановление строк\n"
                    "8. Последний результат\n0. К выбору типа (данные этого режима удаляются)\n", 8);
                if (!category) return;
            }
            switch (category) {
            case 1: {
                const int op = Choice("1. Дерево A  2. Дерево B\n0. Назад\n", 2);
                if (!op) { category = 0; break; }
                activeB = op == 2;
                break;
            }
            case 2: {
                const int op = Choice("1. Создать пустое / очистить\n2. Добавить\n3. Удалить\n4. Найти\n0. Назад\n", 4);
                if (!op) { category = 0; break; }
                if (op == 1) { active = Tree{}; std::cout << "Создано пустое дерево.\n"; }
                if (op == 2) {
                    const auto key = Read<T>("Ключ: ");
                    const auto value = Read<T>("Значение: ");
                    std::cout << (active.Insert(key, value) ? "Запись добавлена.\n" : "Такой ключ уже есть.\n");
                }
                if (op == 3) std::cout << (active.Remove(Read<T>("Ключ: ")) ? "Элемент удалён.\n" : "Элемент не найден.\n");
                if (op == 4) {
                    const auto key = Read<T>("Ключ: ");
                    const auto* value = active.Find(key);
                    if (value) { std::cout << "Значение: "; Value(*value); std::cout << '\n'; }
                    else std::cout << "Ключ не найден.\n";
                }
                break;
            }
            case 3: {
                const int op = Choice("1. Структура дерева\n2. Размер и пустота\n3. Выбрать обход\n4. Обойти дерево\n0. Назад\n", 4);
                if (!op) { category = 0; break; }
                if (op == 1) Show(active);
                if (op == 2) std::cout << "Размер: " << active.Size() << "; " << (active.Empty() ? "дерево пусто.\n" : "дерево непустое.\n");
                if (op == 3 && SelectOrder<T>(order)) std::cout << "Обход выбран.\n";
                if (op == 4) List(active, order);
                break;
            }
            case 4: {
                const int op = Choice("1. Создать прошивку\n2. Обойти по прошивке\n3. Состояние прошивки\n0. Назад\n", 3);
                if (!op) { category = 0; break; }
                if (op == 1) {
                    auto selected = order;
                    if (SelectOrder<T>(selected)) {
                        active.Thread(selected);
                        threadOrder = selected;
                        std::cout << "Прошивка создана. Порядок: "
                                  << orders[static_cast<int>(threadOrder)] << ".\n";
                    }
                }
                if ((op == 2 || op == 3) && active.IsThreaded()) {
                    std::cout << "Прошивка дерева " << (activeB ? 'B' : 'A')
                              << " действительна. Порядок: "
                              << orders[static_cast<int>(threadOrder)] << ".\n";
                }
                if (op == 2) List(active, threadOrder, true);
                if (op == 3 && !active.IsThreaded()) std::cout << "Действующей прошивки нет.\n";
                break;
            }
            case 5: {
                const int op = Choice("1. Преобразование → результат\n2. Фильтр → результат\n3. Свёртка\n0. Назад\n", 3);
                if (!op) { category = 0; break; }
                bool created = false;
                if (op == 1) created = MapTree(active, result);
                if (op == 2) created = FilterTree(active, result);
                if (op == 3) FoldTree(active, order);
                if (created) { ready = true; std::cout << "Результат создан; исходные деревья сохранены.\n"; Show(result); }
                break;
            }
            case 6: {
                const int op = Choice("1. Слияние A и B → результат\n2. Извлечь поддерево → результат\n"
                                      "3. Содержит ли активное дерево второе дерево?\n0. Назад\n", 3);
                if (!op) { category = 0; break; }
                if (op == 1) { result = a.Merge(b); ready = true; }
                if (op == 2) {
                    const auto value = Read<T>("Ключ корня поддерева: ");
                    if (!active.Contains(value)) { std::cout << "Корень не найден.\n"; break; }
                    result = active.ExtractSubtree(value); ready = true;
                }
                if (op == 3) std::cout << (active.ContainsSubtree(activeB ? a : b) ? "Поддерево входит.\n" : "Поддерево не входит.\n");
                if (op == 1 || op == 2) { std::cout << "Результат создан; A и B сохранены.\n"; Show(result); }
                break;
            }
            case 7: {
                const int op = Choice("1. Сохранить в строку\n2. Восстановить из строки\n"
                    "3. Сохранить с форматом\n4. Восстановить с форматом\n5. Прочитать пары узел–родитель\n0. Назад\n", 5);
                if (!op) { category = 0; break; }
                std::string format = "{К}(Л)[П]";
                if (op == 3 || op == 4) {
                    std::cout << "Формат содержит К, Л, П по одному разу; пример: [П]{К}(Л).\n";
                    format = Line("Формат: ");
                }
                if (op == 1 || op == 3) { std::cout << "Строка дерева: " << active.ToString(format) << '\n'; break; }
                std::cout << "Запись: длина:ключ=длина:значение; длины в байтах; # — пустое поддерево.\n";
                if (op == 5) std::cout << "Пример для чисел: (1:2=1:2,#)(1:1=1:1,1:2)(1:3=1:3,1:2)\n";
                const auto text = Line("Строка: ");
                auto restored = op == 5 ? Tree::FromParentPairs(text) : Tree::FromString(text, format);
                if constexpr (std::is_same_v<T, double>) {
                    restored.Traverse(Tree::Order::LKP, [](double key, double value) {
                        if (!std::isfinite(key) || !std::isfinite(value)) {
                            throw std::invalid_argument("Восстановление допускает только конечные вещественные числа. Дерево не изменено.");
                        }
                    });
                }
                active = std::move(restored);
                std::cout << "Дерево восстановлено; прошивку нужно создать заново.\n";
                Show(active);
                break;
            }
            case 8: {
                if (!ready) { std::cout << "Результат ещё не создан.\n"; category = 0; break; }
                const int op = Choice("1. Показать результат\n2. Скопировать результат в A\n3. Скопировать результат в B\n0. Назад\n", 3);
                if (!op) { category = 0; break; }
                if (op == 1) Show(result);
                if (op == 2 || op == 3) {
                    auto copy = result.Clone();
                    if (op == 2) a = std::move(copy); else b = std::move(copy);
                    std::cout << "Результат скопирован в " << (op == 2 ? 'A' : 'B') << "; прежнее содержимое заменено.\n";
                }
                break;
            }
            }
        } catch (const std::ios_base::failure&) { throw; }
        catch (const LabException& error) {
            std::cout << "Ошибка операции дерева: " << error.what() << '\n';
        } catch (const std::invalid_argument& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        } catch (const std::exception&) {
            std::cout << "Не удалось выполнить операцию: недостаточно ресурсов или ошибка обработки данных.\n";
        }
    }
}
// Демонстрация работает с отдельным деревом и не заменяет данные пользователя.
void Demonstrate() {
    std::ifstream input(std::string(LAB1_DATA_DIR) + "/demo.txt");
    if (!input) throw std::invalid_argument("Не удалось открыть файл демонстрации data/demo.txt.");
    AVLTree<int,int> tree;
    std::string line;
    while (std::getline(input,line)) {
        std::istringstream row(line);
        int key, value;
        if (!(row >> key >> value)) throw std::invalid_argument("Некорректная запись в файле демонстрации.");
        row >> std::ws;
        if (!row.eof() || !tree.Insert(key,value))
            throw std::invalid_argument("Лишние данные или повторный ключ в файле демонстрации.");
    }
    if (input.bad()) throw std::invalid_argument("Ошибка чтения файла демонстрации.");
    if (tree.Size() != 15) throw std::invalid_argument("Для этого сценария ожидаются 15 записей.");
    auto pause = [] { Line("Enter — следующий шаг: "); };
    std::cout << "Демонстрация. Из файла загружено 15 записей.\n";
    Show(tree); pause();
    const auto* found = tree.Find(7);
    if (!found) throw std::invalid_argument("В демонстрационных данных отсутствует ключ 7.");
    std::cout << "Поиск ключа 7: значение " << *found << ".\n"; pause();
    const bool inserted = tree.Insert(7,999);
    std::cout << "Повторная вставка ключа 7: " << (inserted ? "добавлен" : "отклонена")
              << "; сохранено значение " << *tree.Find(7) << "; размер " << tree.Size() << ".\n"; pause();
    tree.Insert(16,160);
    std::cout << "Добавлена запись 16 : 160. Размер: " << tree.Size() << ".\n"; Show(tree); pause();
    tree.Remove(4);
    std::cout << "Удалён ключ 4. Размер: " << tree.Size() << ".\n"; Show(tree); pause();
    const char* names[] = {"КЛП","КПЛ","ЛКП","ЛПК","ПКЛ","ПЛК"};
    for (int index = 0; index < 6; ++index) {
        std::cout << names[index] << ": "; List(tree,static_cast<TreeOrder>(index));
    }
    pause();
    auto mapped = tree.Map([](int value) { return value*2; });
    std::cout << "Map: значения удвоены, ключи сохранены.\n"; Show(mapped); pause();
    auto filtered = tree.Where([](int value) { return value > 100; });
    std::cout << "Where: значения больше 100.\n"; Show(filtered); pause();
    std::cout << "Reduce: сумма значений = " << tree.Reduce(0,[](int sum,int value) { return sum+value; }) << ".\n";
    std::cout << "Демонстрация завершена. Исходное дерево содержит " << tree.Size() << " записей.\n";
}
} // namespace

void RunConsole() {
    std::cout << "Лабораторная работа №1. Двоичные деревья поиска с балансировкой AVL.\n"
                 "Каждая команда вводится отдельной строкой. Строковые значения вводятся без кавычек.\n";
    while (true) {
        try {
            const int type = Choice("\nТип ключа и значения: 1. Целые числа  2. Вещественные числа  3. Строки\n4. Запустить демонстрацию\n0. Выход\n", 4);
            if (!type) break;
            if (type == 1) Run<int>("целые числа");
            if (type == 2) Run<double>("вещественные числа");
            if (type == 3) Run<std::string>("строки");
            if (type == 4) Demonstrate();
        } catch (const std::ios_base::failure&) { break; }
        catch (const std::exception& error) { std::cout << "Ошибка: " << error.what() << "\nВыберите пункт меню от 0 до 4.\n"; }
    }
    std::cout << "Работа завершена.\n";
}
