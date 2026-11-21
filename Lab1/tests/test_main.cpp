#include "TestCommon.h"

#include <exception>
#include <iostream>
#include <utility>

// test_basic.cpp
void BasicOperations();
void Rotations();
void Sequences();
void TypesAndComparator();
void LifetimeAndMove();
void ComparisonExceptions();

// test_functional.cpp
void Traversals();
void MapOperation();
void WhereOperation();
void ReduceOperation();
void FunctionalComparator();
void FunctionalExceptions();

// test_subtrees_merge.cpp
void MergeCasesAndIndependence();
void MergeComparatorAndThreads();
void MergeExceptionsAndCleanup();
void MergeRandomized();
void SubtreeExtraction();
void SubtreeMatching();
void SubtreeComparator();
void SubtreeExceptions();

// test_serialization.cpp
void SerializationFormats();
void SerializationTypes();
void SerializationErrors();
void SerializationExceptions();
void RestoredTreeOperations();
void ParentPairsOrderAndShape();
void ParentPairsTypesAndComparator();
void ParentPairsErrors();
void ParentPairsExceptions();
void ParentPairsExistingOperations();

// test_threading.cpp
void ThreadOrdersAndChanges();
void ThreadMoveAndIndependentResults();
void StructureTraversal();

// test_types.cpp
void VariantNumbersAndStrings();
void VariantComplexAndFunctions();
void VariantStudentsAndTeachers();
void NaNKeysAndCustomOrder();
void FunctionPointerTextErrors();

void CustomTraversal();
void KeyValueRecords();
void TreeIterators();
void KeyValueTextAndClone();

void ResetSerializationFailures();

int main() {
    const struct {
        const char* name;
        void (*run)();
        const char* input;
    } tests[] = {
        {"Пользовательский обход: случайный порядок и операции", CustomTraversal, "7 узлов; перемешивание с seed 1729; копирование итератора; Map, Where, Reduce"},
        {"Ключ и значение: независимые типы и оператор сравнения", KeyValueRecords, "Числовые ключи; объекты без сравнения; свой порядок ключей"},
        {"Итераторы: шесть порядков и независимость", TreeIterators, "Ключи 4,2,6,1,3,5,7; пустое дерево; копии итераторов; повороты и удаления"},
        {"Ключ и значение: строки, пары и Clone", KeyValueTextAndClone, "Разные ключи и значения; отказы копирования; перемещаемые значения"},
        {"Прошивка: шесть обходов и изменение структуры", ThreadOrdersAndChanges, "Пустое дерево; вставки 30,20,10,40,50,25,27,26,5,7,45,42; все шесть порядков"},
        {"Прошивка: перемещение и независимость результатов", ThreadMoveAndIndependentResults, "Ключи 4,2,6,1,3,5,7; прошивка КПЛ; перемещение и функциональные результаты"},
        {"Слияние: разные случаи, самослияние и независимость", MergeCasesAndIndependence, "Пустые, пересекающиеся и непересекающиеся деревья; последующее изменение источников"},
        {"Слияние: оператор сравнения и действующие прошивки", MergeComparatorAndThreads, "Записи с ключами 1,3,5 и 2,3,4; обратный порядок; четыре сочетания прошивок"},
        {"Слияние: исключения и очистка частичного результата", MergeExceptionsAndCleanup, "Ключи 1,3,5 и 2,3,4,6; ограничение числа копирований и сравнений"},
        {"Слияние: случайные данные и сравнение с эталоном", MergeRandomized, "Начальное состояние генератора 1729; 200 испытаний; ключи от -100 до 100"},
        {"Типы данных: целые, вещественные числа и строки", VariantNumbersAndStrings, "int: -4,0,3,9; double: -3.25,0,0.12345678901234566,9.75; пустые строки, пробелы и Unicode"},
        {"Типы данных: комплексные числа и функции", VariantComplexAndFunctions, "Четыре комплексных числа; функции прибавления 1 и 2, квадрата и смены знака"},
        {"Типы данных: студенты, преподаватели и одинаковые идентификаторы", VariantStudentsAndTeachers, "Четыре студента и преподавателя; совпадающие ID с разными остальными полями"},
        {"Обход структуры дерева", StructureTraversal, "Пустое дерево; последовательность вставки 3,2,1; глубины 0,1,1 и стороны KLP"},
        {"Базовые операции", BasicOperations, "Одиночный ключ 10; вставки 20,10,40,5,15,30,50,35; удаление листьев, корня и узлов с детьми"},
        {"Повороты LL, RR, LR, RL при вставке и удалении", Rotations, "Четыре последовательности трёх вставок и четыре случая удаления с поворотами"},
        {"Последовательности операций и сравнение с эталоном", Sequences, "Генератор 2026; 5000 случайных операций; ключи -100..100; все перестановки 0..5"},
        {"Строки и пользовательский оператор сравнения", TypesAndComparator, "Строки apple,pear,banana; записи с ключами 2,1,3,4 и обратным порядком"},
        {"Время жизни, исключения копирования и перемещение", LifetimeAndMove, "Ключи 4,2,6,1,3,5,7; счётчик живых объектов; запрет копирования; перемещение"},
        {"Исключения оператора сравнения", ComparisonExceptions, "Ключи 4,2,6,1,3,5,7; бюджеты сравнений 0,1,2; вставка 8 и поиск/удаление 7"},
        {"Шесть обходов и обход пустого дерева", Traversals, "Ключи 4,2,6,1,3,5,7; шесть заданных последовательностей; недопустимый порядок 99"},
        {"Преобразование Map и независимость результата", MapOperation, "Дерево 1..7; прибавление 10, смена знака, остаток по модулю 2 и тождественное преобразование"},
        {"Фильтрация Where и независимость результата", WhereOperation, "Дерево 1..7; предикаты для всех, ни одного и чётных ключей"},
        {"Свёртка Reduce и типы аккумуляторов", ReduceOperation, "Дерево 1..7; сумма с начальным значением 10; строковая свёртка; разные обходы"},
        {"Функциональные операции с пользовательским оператор сравненияом", FunctionalComparator, "Записи с ключами 2,1,3; обратный порядок; преобразование и фильтрация"},
        {"Исключения пользовательских функций и очистка результата", FunctionalExceptions, "Дерево 1..7; исключение при значении 4; отслеживание времени жизни объектов"},
        {"Извлечение поддерева: структура и независимость", SubtreeExtraction, "Дерево с корнем 8; извлечение листа 1, внутреннего узла 3, корня и отсутствующего ключа"},
        {"Вхождение поддерева и различия структуры", SubtreeMatching, "Пустые деревья; одинаковые ключи при разной форме; недостающие и лишние узлы"},
        {"Поддеревья с пользовательским оператор сравненияом", SubtreeComparator, "Ключи 4,2,6,1,3,5,7; обратный порядок; совпадающие ключи с разными данными"},
        {"Поддеревья: исключения копирования и сравнения", SubtreeExceptions, "Извлечение корня 4; бюджеты копирования 0,1,2,4,6; ошибки оператора сравнения"},
        {"Сериализация: форматы и точное сохранение структуры", SerializationFormats, "Двенадцать форматов; пустые, одиночные и многозвенные деревья; все шесть порядков"},
        {"Сериализация чисел, строк и записей", SerializationTypes, "Граничные int и double; бесконечности; NaN; строки с разделителями, Unicode и нулевым байтом"},
        {"Некорректные форматы, данные, порядок BST и баланс AVL", SerializationErrors, "Пропущенные и повторяющиеся поля; обрезанные строки; дубликаты; нарушение порядка и баланса"},
        {"Потоковые исключения и очистка частичного дерева", SerializationExceptions, "Ключи 1..7; отказы чтения, записи и сравнения; счётчик живых объектов"},
        {"Операции после восстановления дерева", RestoredTreeOperations, "Восстановленное дерево 1..7; вставка 8, удаление 2, Map, Where, Reduce и поддерево 6"},
        {"Пары узел–родитель: порядок записей и точная структура", ParentPairsOrderAndShape, "Пустой список; один узел; все 720 перестановок шести пар дерева с корнем 3"},
        {"Пары узел–родитель: строки, числа и оператор сравнения", ParentPairsTypesAndComparator, "Строки с разделителями и нулевым байтом; double 0.25,0.5,1.5; записи с обратным порядком"},
        {"Пары узел–родитель: повреждённые записи и связи", ParentPairsErrors, "Отсутствующие родители и корни; циклы; дубликаты; занятая сторона; нарушение BST и AVL"},
        {"Пары узел–родитель: исключения и освобождение памяти", ParentPairsExceptions, "Пары для ключей 1,2,3; отказы чтения и сравнения; повреждённые связи"},
        {"Пары узел–родитель: независимость и дальнейшие операции", ParentPairsExistingOperations, "Два независимо восстановленных дерева 1..7; вставки, удаления и функциональные операции"},
        {"NaN: недопустимый ключ и допустимое значение", NaNKeysAndCustomOrder, "NaN; пустое/непустое и прошитое/непрошитое дерево; NaN в значении"},
        {"Функции: отказ текстовых операций и сохранение прошивки", FunctionPointerTextErrors, "Четыре функции; запись и чтение строк и пар; дальнейшие Map, Where, Reduce, Merge и удаление"}
    };
    std::size_t passed = 0, failed = 0;
    std::cout << "Модульные тесты BST/AVL\n";
    for (const auto& test : tests) {
        TestReport::scenario = test.name;
        TestReport::input = test.input;
        try {
            test.run();
            ++passed;
            std::cout << "[УСПЕХ] " << test.name << '\n';
        } catch (const TestReport::Failure& error) {
            ++failed;
            std::cout << "[ОШИБКА]\n" << error.what() << "\n\n";
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "[ОШИБКА]\nСценарий: " << test.name
                      << "\nЧто вводилось: " << TestReport::input
                      << "\nЧто вывелось: необработанное исключение: " << error.what()
                      << "\nЧто ожидалось: завершение сценария без необработанных исключений\n\n";
        } catch (...) {
            ++failed;
            std::cout << "[ОШИБКА]\nСценарий: " << test.name
                      << "\nЧто вводилось: " << TestReport::input
                      << "\nЧто вывелось: неизвестное исключение"
                      << "\nЧто ожидалось: завершение сценария без необработанных исключений\n\n";
        }
        // Ошибка не должна оставлять режим искусственного отказа следующей группе.
        // Счётчики живых объектов не сбрасываем: так реальные утечки не скрываются.
        Tracked::throwOnCopy = false;
        Tracked::copiesBeforeThrow = -1;
        Tracked::comparisonsRemaining = nullptr;
        ThrowingKey::remaining = nullptr;
        ResetSerializationFailures();
    }
    std::cout << "\nИтого модульных сценариев: " << passed + failed
              << "\nПрошло: " << passed << "\nНе прошло: " << failed << '\n';
    return failed == 0 ? 0 : 1;
}
