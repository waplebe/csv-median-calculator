/**
 * \file main.cpp
 * \brief Точка входа приложения для расчета медианы цен из CSV файлов
 */

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#include <boost/program_options.hpp>
#include <spdlog/spdlog.h>

#include <format>

#include "config_parser.hpp"
#include "csv_reader.hpp"
#include "median_calculator.hpp"

namespace po = boost::program_options;

/**
 * \brief Парсит аргументы командной строки
 * \param argc_ количество аргументов
 * \param argv_ массив аргументов
 * \return путь к конфигурационному файлу
 * \throws std::runtime_error если конфигурационный файл не найден
 */
std::filesystem::path parse_command_line(
    int argc_,
    char* argv_[])
{
    po::options_description desc("Опции командной строки");
    desc.add_options()
        ("config,c",
            po::value<std::string>(),
            "Путь к конфигурационному файлу")
        ("cfg",
            po::value<std::string>(),
            "Путь к конфигурационному файлу (альтернатива)")
        ("help,h", "Показать справку");

    po::variables_map vm;
    po::store(po::parse_command_line(argc_, argv_, desc), vm);
    po::notify(vm);

    if (vm.count("help")) {
        std::cout << desc << "\n";
        exit(0);
    }

    std::filesystem::path config_path;

    if (vm.count("config")) {
        config_path = vm["config"].as<std::string>();
    } else if (vm.count("cfg")) {
        config_path = vm["cfg"].as<std::string>();
    } else {
        // Ищем config.toml в директории исполняемого файла
        config_path = std::filesystem::current_path() / "config.toml";
        if (!std::filesystem::exists(config_path)) {
            throw std::runtime_error(
                "Конфигурационный файл не указан и config.toml "
                "не найден в текущей директории");
        }
    }

    return config_path;
}

/**
 * \brief Получает выходную директорию из конфигурации
 * \param config_ структура конфигурации
 * \return путь к выходной директории
 */
std::filesystem::path output_directory(
    const csv_median::config_t& config_)
{
    if (config_.output_dir.has_value()) {
        auto output_path = config_.output_dir.value();
        if (!std::filesystem::exists(output_path)) {
            std::filesystem::create_directories(output_path);
            spdlog::info("Создана выходная директория: {}",
                output_path.string());
        }
        return output_path;
    } else {
        auto output_path = std::filesystem::current_path() / "output";
        if (!std::filesystem::exists(output_path)) {
            std::filesystem::create_directories(output_path);
            spdlog::info("Создана выходная директория: {}",
                output_path.string());
        }
        return output_path;
    }
}

/**
 * \brief Записывает результаты расчета медианы в CSV файл
 * \param output_file_ путь к выходному файлу
 * \param results_ вектор результатов расчета медианы
 * \throws std::runtime_error при ошибках записи
 */
void write_result(
    const std::filesystem::path& output_file_,
    const std::vector<csv_median::median_result_t>& results_)
{
    std::ofstream file(output_file_);
    if (!file.is_open()) {
        throw std::runtime_error(
            std::format("Не удалось открыть выходной файл для записи: {}",
                output_file_.string()));
    }

    // Заголовок
    file << "receive_ts;price_median\n";

    // Данные
    for (const auto& result : results_) {
        file << std::format("{};{:.8f}\n",
            result.receive_ts, result.price_median);
    }

    spdlog::info("Результат сохранен: {}", output_file_.string());
    spdlog::info("Записано изменений медианы: {}", results_.size());
}

/**
 * \brief Главная функция приложения
 * \param argc_ количество аргументов командной строки
 * \param argv_ массив аргументов командной строки
 * \return код возврата (0 - успех, 1 - ошибка)
 */
int main(int argc_, char* argv_[])
{
    try {
        spdlog::set_pattern(
            "[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
        spdlog::info("Запуск приложения csv_median_calculator v1.0.0");

        // Парсинг аргументов командной строки
        std::filesystem::path config_path =
            parse_command_line(argc_, argv_);

        // Чтение конфигурации
        auto config = csv_median::config_parser::parse(config_path);

        // Получение выходной директории
        auto output_dir = output_directory(config);

        // Поиск CSV файлов
        auto csv_files = csv_median::csv_reader::find_csv_files(
            config.input_dir, config.filename_masks);

        if (csv_files.empty()) {
            spdlog::warn("Не найдено CSV файлов для обработки");
            return 0;
        }

        // Чтение всех файлов и объединение данных
        std::vector<csv_median::trade_record_t> all_records;
        for (const auto& file_path : csv_files) {
            try {
                auto records =
                    csv_median::csv_reader::read_file(file_path);
                all_records.insert(all_records.end(),
                    records.begin(), records.end());
            } catch (const std::exception& e) {
                spdlog::error("Ошибка при чтении файла {}: {}",
                    file_path.string(), e.what());
                throw;
            }
        }

        spdlog::info("Всего прочитано записей: {}",
            all_records.size());

        // Сортировка по receive_ts
        std::ranges::sort(all_records,
            [](const csv_median::trade_record_t& a,
               const csv_median::trade_record_t& b) {
                return a.receive_ts < b.receive_ts;
            });

        // Инкрементальный расчет медианы
        csv_median::median_calculator calculator;
        std::vector<csv_median::median_result_t> results;

        for (const auto& record : all_records) {
            auto new_median = calculator.add_price(
                record.price, record.receive_ts);
            if (new_median.has_value()) {
                results.push_back(
                    {record.receive_ts, new_median.value()});
            }
        }

        // Запись результатов
        auto output_file = output_dir / "median_result.csv";
        write_result(output_file, results);

        spdlog::info("Завершение работы");

    } catch (const std::exception& e) {
        spdlog::error("Критическая ошибка: {}", e.what());
        return 1;
    } catch (...) {
        spdlog::error("Неизвестная критическая ошибка");
        return 1;
    }

    return 0;
}
