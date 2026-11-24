#include "Test.h"
#include "Experiments.h"
#include "exceptions.h"

#include <algorithm>
#include <cmath>
#include <sstream>

using namespace experiments;

int main() {
    static const Settings settings{1000, 200, 2, 4, 5, 633};
    return Run({
        {"Три серии и внутренние инварианты метрик", [] {
            const auto rows = experiments::Run(Kind::All, settings);
            CHECK(rows.size() == 15);
            CHECK(rows[0].structure == Structure::Hash && rows[1].structure == Structure::AVL);
            for (const auto& row : rows) {
                CHECK(row.settings.occurrences == 1000 && row.settings.unique == 200);
                CHECK(row.layoutMs == rows[0].layoutMs && std::isfinite(row.layoutMs) && row.layoutMs >= 0);
                CHECK(std::isfinite(row.buildMs) && row.buildMs >= 0);
                CHECK(std::isfinite(row.hitNs) && std::isfinite(row.missNs));
                CHECK(row.structuralBytes > 0 && row.positionBytes > 0);
                if (row.structure == Structure::AVL) continue;
                CHECK(row.nonEmptyBuckets + row.collisions == 200);
                CHECK(row.load == 200.0 / row.finalBuckets);
                CHECK(row.maxChain > 0 && row.nonEmptyBuckets <= row.finalBuckets);
                if (row.kind == Kind::Fixed)
                    CHECK(row.finalBuckets == row.settings.initialBuckets && row.rehashes == 0);
                else
                    CHECK(row.load <= 0.75 && row.rehashes > 0);
            }
            std::stringstream csv;
            WriteCsv(csv, rows);
            std::string line;
            while (std::getline(csv, line)) CHECK(std::count(line.begin(), line.end(), ',') == 20);
        }},
        {"Ошибочные параметры и единственный ключ", [] {
            auto invalid = settings;
            invalid.unique = invalid.occurrences + 1;
            Throws<InvalidArgumentException>([&] { experiments::Run(Kind::All, invalid); });
            auto tiny = settings;
            tiny.unique = tiny.occurrences = 1;
            auto rows = experiments::Run(Kind::Fixed, tiny);
            CHECK(rows.size() == 2 && rows[0].maxChain == 1 && rows[1].collisions == 0);
        }}
    });
}
