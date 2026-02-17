#include "csv_reader.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <ranges>
#include <sstream>
#include <stdexcept>

#include <spdlog/spdlog.h>

#include <format>

namespace csv_median {

std::vector<trade_record_t> csv_reader::read_file(
    const std::filesystem::path& file_path_)
{
    if (!std::filesystem::exists(file_path_)) {
        throw std::runtime_error(
            std::format("Файл не найден: {}",
                file_path_.string()));
    }

    std::ifstream file(file_path_);
    if (!file.is_open()) {
        throw std::runtime_error(
            std::format("Не удалось открыть файл: {}",
                file_path_.string()));
    }

    std::vector<trade_record_t> records;
    std::string line;
    size_t line_number = 0;

    // Пропускаем заголовок
    if (!std::getline(file, line)) {
        spdlog::warn("Файл пуст: {}", file_path_.string());
        return records;
    }
    line_number++;

    while (std::getline(file, line)) {
        line_number++;

        // Пропускаем пустые строки
        if (line.empty() ||
            std::all_of(line.begin(), line.end(),
                [](char c) { return std::isspace(c); })) {
            continue;
        }

        try {
            auto record = parse_line(line, file_path_, line_number);
            records.push_back(record);
        } catch (const std::exception& e) {
            spdlog::error(
                "Ошибка при парсинге строки {} в файле {}: {}",
                line_number, file_path_.string(), e.what());
            throw;
        }
    }

    spdlog::info("Прочитано записей из файла {}: {}",
        file_path_.filename().string(), records.size());
    return records;
}

trade_record_t csv_reader::parse_line(
    const std::string& line_,
    const std::filesystem::path& file_path_,
    size_t line_number_)
{
    trade_record_t record;
    std::istringstream iss(line_);
    std::string token;
    std::vector<std::string> tokens;

    // Разделяем по точке с запятой
    while (std::getline(iss, token, ';')) {
        tokens.push_back(token);
    }

    // Проверяем минимальное количество полей
    if (tokens.size() < 5) {
        throw std::runtime_error(
            std::format(
                "Недостаточно полей в строке "
                "(ожидается минимум 5, получено {})",
                tokens.size()));
    }

    try {
        // receive_ts
        record.receive_ts = std::stoll(tokens[0]);

        // exchange_ts
        record.exchange_ts = std::stoll(tokens[1]);

        // price
        record.price = std::stod(tokens[2]);

        // quantity
        record.quantity = std::stod(tokens[3]);

        // side
        record.side = tokens[4];

        // rebuild (опционально, только для level.csv)
        if (tokens.size() >= 6) {
            record.rebuild = std::stoi(tokens[5]);
        }
    } catch (const std::exception& e) {
        throw std::runtime_error(
            std::format("Ошибка преобразования данных в строке: {}",
                e.what()));
    }

    return record;
}

std::vector<std::filesystem::path> csv_reader::find_csv_files(
    const std::filesystem::path& directory_,
    const std::vector<std::string>& filename_masks_)
{
    std::vector<std::filesystem::path> csv_files;

    if (!std::filesystem::exists(directory_) ||
        !std::filesystem::is_directory(directory_)) {
        throw std::runtime_error(
            std::format(
                "Директория не существует или не является директорией: {}",
                directory_.string()));
    }

    for (const auto& entry :
        std::filesystem::directory_iterator(directory_)) {
        if (entry.is_regular_file() &&
            entry.path().extension() == ".csv") {
            if (filename_masks_.empty() ||
                matches_mask(entry.path(), filename_masks_)) {
                csv_files.push_back(entry.path());
            }
        }
    }

    std::ranges::sort(csv_files);

    spdlog::info("Найдено CSV файлов: {}", csv_files.size());
    for (const auto& file : csv_files) {
        spdlog::info("  - {}", file.filename().string());
    }

    return csv_files;
}

bool csv_reader::matches_mask(
    const std::filesystem::path& file_path_,
    const std::vector<std::string>& masks_) noexcept
{
    std::string filename = file_path_.filename().string();
    std::ranges::transform(filename, filename.begin(),
        [](unsigned char c) { return std::tolower(c); });

    for (const auto& mask : masks_) {
        std::string lower_mask = mask;
        std::ranges::transform(lower_mask, lower_mask.begin(),
            [](unsigned char c) { return std::tolower(c); });

        if (filename.find(lower_mask) != std::string::npos) {
            return true;
        }
    }

    return false;
}

}  // namespace csv_median
