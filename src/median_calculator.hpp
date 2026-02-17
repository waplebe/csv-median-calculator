/**
 * \file median_calculator.hpp
 * \brief Инкрементальный расчет медианы цен
 */

#pragma once

#include <optional>
#include <vector>

#include <boost/accumulators/accumulators.hpp>
#include <boost/accumulators/statistics/median.hpp>
#include <boost/accumulators/statistics/stats.hpp>

#include "csv_reader.hpp"

namespace csv_median {

using accumulator_t = boost::accumulators::accumulator_set<
    double,
    boost::accumulators::stats<boost::accumulators::tag::median>>;

/**
 * \brief Результат расчета медианы
 */
struct median_result_t {
    int64_t receive_ts;
    double price_median;
};

/**
 * \brief Класс для инкрементального расчета медианы
 */
class median_calculator {
public:
    /**
     * \brief Конструктор по умолчанию
     */
    median_calculator() noexcept;

    /**
     * \brief Добавляет новую цену и возвращает новую медиану,
     *        если она изменилась
     * \param price_ цена для добавления
     * \param receive_ts_ временная метка (не используется,
     *                   но сохраняется для совместимости)
     * \return новое значение медианы, если оно изменилось,
     *         иначе std::nullopt
     */
    std::optional<double> add_price(
        double price_,
        int64_t receive_ts_) noexcept;

    /**
     * \brief Получить текущую медиану без добавления нового значения
     * \return текущее значение медианы
     */
    double current_median() const noexcept;

private:
    accumulator_t _accumulator;
    std::optional<double> _last_median;

    // Используем вектор для точного расчета медианы
    // Boost.Accumulators может давать приближенные результаты
    std::vector<double> _prices;
};

}  // namespace csv_median
