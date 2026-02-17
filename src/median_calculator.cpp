#include "median_calculator.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>

namespace csv_median {

median_calculator::median_calculator() noexcept
    : _last_median(std::nullopt)
{
}

std::optional<double> median_calculator::add_price(
    double price_,
    int64_t receive_ts_) noexcept
{
    (void)receive_ts_;  // Не используется, но сохраняем для API
    _prices.push_back(price_);
    _accumulator(price_);

    // Вычисляем медиану точно из отсортированного массива
    std::vector<double> sorted_prices = _prices;
    std::ranges::sort(sorted_prices);

    double current_median;
    size_t size = sorted_prices.size();

    if (size == 1) {
        current_median = sorted_prices[0];
    } else if (size % 2 == 0) {
        // Четное количество элементов - среднее двух центральных
        current_median =
            (sorted_prices[size / 2 - 1] + sorted_prices[size / 2]) / 2.0;
    } else {
        // Нечетное количество элементов - центральный элемент
        current_median = sorted_prices[size / 2];
    }

    // Проверяем, изменилась ли медиана
    // Используем сравнение с учетом погрешности
    // для чисел с плавающей точкой
    bool median_changed = true;
    if (_last_median.has_value()) {
        const double epsilon = 1e-10;
        median_changed =
            std::abs(current_median - _last_median.value()) > epsilon;
    }

    if (median_changed) {
        _last_median = current_median;
        return current_median;
    }

    return std::nullopt;
}

double median_calculator::current_median() const noexcept
{
    if (_prices.empty()) {
        return 0.0;
    }

    std::vector<double> sorted_prices = _prices;
    std::ranges::sort(sorted_prices);

    size_t size = sorted_prices.size();
    if (size == 1) {
        return sorted_prices[0];
    } else if (size % 2 == 0) {
        return (sorted_prices[size / 2 - 1] +
            sorted_prices[size / 2]) / 2.0;
    } else {
        return sorted_prices[size / 2];
    }
}

}  // namespace csv_median
