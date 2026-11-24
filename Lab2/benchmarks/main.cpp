#include "Experiments.h"

#include <charconv>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>

template <class Integer>
Integer Number(std::string_view argument) {
    Integer value{};
    const auto end = argument.data() + argument.size();
    const auto parsed = std::from_chars(argument.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::invalid_argument("Ожидалось целое число");
    return value;
}

int main(int argc, char* argv[]) {
    try {
        if (argc != 2 && argc != 8) {
            std::cerr << "Использование: lab2_benchmarks Файл.csv [N U повторы корзины рост seed]\n";
            return 2;
        }

        using namespace experiments;
        std::vector<Result> results;
        if (argc == 8) {
            const Settings config{Number<std::size_t>(argv[2]), Number<std::size_t>(argv[3]),
                                  Number<int>(argv[4]), Number<std::size_t>(argv[5]),
                                  Number<std::size_t>(argv[6]), Number<std::uint32_t>(argv[7])};
            results = Run(Kind::All, config);
        } else {
            for (std::size_t unique : {1000, 5000, 20000}) {
                Settings config;
                config.unique = unique;
                config.occurrences = 4 * unique;
                auto batch = Run(Kind::All, config);
                results.insert(results.end(), batch.begin(), batch.end());
            }
        }
        std::ofstream output(argv[1]);
        WriteCsv(output, results);
        output.close();
        if (!output) throw std::runtime_error("Не удалось сохранить CSV");
        std::cout << "Сохранено конфигураций: " << results.size() << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
