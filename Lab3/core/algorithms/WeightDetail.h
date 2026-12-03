#ifndef LAB3_WEIGHT_DETAIL_H
#define LAB3_WEIGHT_DETAIL_H

#include "../../errors/exceptions.h"

#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <type_traits>

namespace graph_algorithms::detail {

template<typename WeightOf, typename E>
using EdgeWeight = std::decay_t<std::invoke_result_t<WeightOf&, const E&>>;

template<typename WeightOf, typename E>
EdgeWeight<WeightOf, E> ReadWeight(WeightOf& weightOf, const E& data) {
    using Weight = EdgeWeight<WeightOf, E>;

    static_assert(std::is_arithmetic_v<Weight> && !std::is_same_v<Weight, bool>,
                  "Edge weights must be arithmetic types other than bool");

    const Weight weight = std::invoke(weightOf, data);
    if constexpr (std::is_floating_point_v<Weight>) {
        if (!std::isfinite(weight)) {
            throw InvalidArgumentException("Вес ребра должен быть конечным");
        }
    }
    return weight;
}

template<typename Weight>
std::optional<Weight> AddWeights(Weight left, Weight right) {
    if constexpr (std::is_integral_v<Weight>) {
        if (right > 0 && left > std::numeric_limits<Weight>::max() - right) {
            return std::nullopt;
        }
        if constexpr (std::is_signed_v<Weight>) {
            if (right < 0 && left < std::numeric_limits<Weight>::lowest() - right) {
                return std::nullopt;
            }
        }
    }
    const Weight sum = static_cast<Weight>(left + right);
    if constexpr (std::is_floating_point_v<Weight>) {
        if (!std::isfinite(sum)) {
            return std::nullopt;
        }
    }
    return sum;
}

} // namespace graph_algorithms::detail

#endif
