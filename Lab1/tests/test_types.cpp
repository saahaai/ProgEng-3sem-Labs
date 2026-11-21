#include "TestCommon.h"

#include <algorithm>
#include <complex>
#include <iomanip>
#include <istream>
#include <ostream>

int IncrementOne(int x) { return x + 1; }
int IncrementTwo(int x) { return x + 2; }
int SquareValue(int x) { return x * x; }
int NegateValue(int x) { return -x; }
using IntFunction = int (*)(int);

struct Student {
    int id = 0;
    std::string name;
    std::string group;
    int birthYear = 0;
};

std::ostream& operator<<(std::ostream& out, const Student& value) {
    return out << value.id << ' ' << std::quoted(value.name) << ' '
               << std::quoted(value.group) << ' ' << value.birthYear;
}
std::istream& operator>>(std::istream& in, Student& value) {
    return in >> value.id >> std::quoted(value.name) >> std::quoted(value.group) >> value.birthYear;
}

struct Teacher {
    int id = 0;
    std::string name;
    std::string department;
    int birthYear = 0;
};

std::ostream& operator<<(std::ostream& out, const Teacher& value) {
    return out << value.id << ' ' << std::quoted(value.name) << ' '
               << std::quoted(value.department) << ' ' << value.birthYear;
}
std::istream& operator>>(std::istream& in, Teacher& value) {
    return in >> value.id >> std::quoted(value.name) >> std::quoted(value.department) >> value.birthYear;
}

// Сложные данные — значения; счётчик ключей ведёт вызывающий код.
template <typename T>
void CheckData(const std::vector<T>& values) {
    AVLTree<int, T> tree;
    int id = 1;
    for (const auto& value : values) CHECK(tree.Insert(id++, value));
    CHECK_EQUAL((tree.Size()), (values.size()));
    std::vector<int> keys;
    tree.Traverse(TreeOrder::LKP, [&](int key, const T&) { keys.push_back(key); });
    CHECK_EQUAL((keys), (std::vector<int>({1,2,3,4})));
    for (TreeOrder order : {TreeOrder::KLP,TreeOrder::KPL,TreeOrder::LKP,TreeOrder::LPK,TreeOrder::PKL,TreeOrder::PLK}) {
        tree.Thread(order);
        AVLTreeTestAccess::CheckThread(tree, order);
    }
    auto mapped = tree.Map([&](const T&) { return values.front(); });
    CHECK_EQUAL((mapped.Size()), (4));
    auto filtered = tree.Where([](int key, const T&) { return key % 2 == 0; });
    CHECK_EQUAL((filtered.Size()), (2));
    CHECK_EQUAL((tree.Reduce(0, [](int sum, int key, const T&) { return sum + key; })), (10));
    auto clone = tree.Clone();
    CHECK(clone.Remove(1)); CHECK(tree.Contains(1));
    CHECK(tree.ContainsSubtree(tree.ExtractSubtree(2)));
    CHECK_EQUAL((filtered.Merge(tree).Size()), (4));
    AVLTreeTestAccess::Check(tree);
}
void VariantNumbersAndStrings() {
    CheckData<int>({-4,0,3,9});
    CheckData<double>({-3.25,0,0.12345678901234566,9.75});
    CheckData<std::string>({"", "Alice Smith", "Bob", "Иван"});
}
void VariantComplexAndFunctions() {
    CheckData<std::complex<double>>({{-2,1},{0,-0.5},{0,0.5},{3.5,-4.25}});
    CheckData<IntFunction>({&IncrementOne,&IncrementTwo,&SquareValue,&NegateValue});
    AVLTree<int, IntFunction> functions;
    int id = 1;
    for (auto f : {&IncrementOne,&IncrementTwo,&SquareValue,&NegateValue}) functions.Insert(id++,f);
    CHECK_EQUAL((functions.Reduce(0, [](int sum, IntFunction f) { return sum + f(3); })), (15));
}
void NaNKeysAndCustomOrder() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    using Tree = AVLTree<double, double>;
    for (bool populated : {false,true}) for (bool threaded : {false,true}) {
        Tree tree;
        if (populated) for (double x : {2,1,3}) tree.Insert(x,x);
        if (threaded) tree.Thread(TreeOrder::KPL);
        const auto before = tree.ToString();
        auto unchanged = [&] {
            CHECK_EQUAL((tree.ToString()), (before));
            CHECK_EQUAL((tree.IsThreaded()), (threaded));
            AVLTreeTestAccess::Check(tree);
            AVLTreeTestAccess::CheckThread(tree, TreeOrder::KPL);
        };
        ExpectInvalid([&] { tree.Insert(nan, 1); }); unchanged();
        ExpectInvalid([&] { tree.Contains(nan); }); unchanged();
        ExpectInvalid([&] { tree.Find(nan); }); unchanged();
        ExpectInvalid([&] { tree.Remove(nan); }); unchanged();
        ExpectInvalid([&] { tree.ExtractSubtree(nan); }); unchanged();
        ExpectInvalid([&] { tree = Tree::FromString("@{3:nan=1:1}(#)[#]"); }); unchanged();
        ExpectInvalid([&] { tree = Tree::FromParentPairs("(1:1=1:1,#)(1:2=1:2,3:nan)"); }); unchanged();
    }
    Tree tree;
    CHECK(tree.Insert(1, nan)); // NaN запрещён только как ключ.
    auto restored = RoundTrip(tree);
    CHECK(std::isnan(*restored.Find(1)));
    CHECK(tree.Insert(std::numeric_limits<double>::infinity(), 42));
    CHECK(tree.Contains(std::numeric_limits<double>::infinity()));
}
void FunctionPointerTextErrors() {
    using Tree = AVLTree<int, IntFunction>;
    Tree tree;
    tree.Insert(1,&IncrementOne); tree.Insert(2,&SquareValue);
    tree.Thread(TreeOrder::KPL);
    auto check = [&] { CHECK(tree.Size() == 2 && tree.IsThreaded()); CHECK_EQUAL((*tree.Find(1)), (&IncrementOne)); };
    ExpectInvalid([&] { tree.ToString(); }); check();
    ExpectInvalid([&] { Tree{}.ToString(); });
    ExpectInvalid([&] { Tree::FromString("#"); });
    ExpectInvalid([&] { Tree::FromParentPairs(""); });
    CHECK_EQUAL((tree.Map([](IntFunction f) { return f; }).Size()), (2));
    CHECK_EQUAL((tree.Where([](int key, IntFunction) { return key == 2; }).Size()), (1));
    check();
}
void VariantStudentsAndTeachers() {
    const std::vector<Student> students = {{1,"Анна","Б24-1",2006},{2,"Борис","Б24-2",2005},{3,"Вера","Б24-3",2007},{4,"Глеб","Б24-4",2006}};
    const std::vector<Teacher> teachers = {{1,"Иван","Информатика",1970},{2,"Jane","Math",1980},{3,"Karl","Physics",1975},{4,"Lena","Languages",1990}};
    CheckData(students); CheckData(teachers);
    AVLTree<int,Student> tree;
    tree.Insert(1,students[0]);
    CHECK(!tree.Insert(1,students[1]));
    CHECK_EQUAL((tree.Find(1)->name), ("Анна"));
    auto restored = RoundTrip(tree);
    CHECK_EQUAL((restored.Find(1)->group), ("Б24-1"));
    restored.Find(1)->name = "Другое имя";
    CHECK_EQUAL((tree.Find(1)->name), ("Анна"));
    AVLTree<int,Teacher> staff;
    staff.Insert(1,teachers[0]);
    CHECK_EQUAL((RoundTrip(staff).Find(1)->department), ("Информатика"));
}
