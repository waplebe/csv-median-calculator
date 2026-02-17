/**
 * \file csv_reader.hpp
 * \brief Чтение CSV файлов и поиск файлов в директории
 */

#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace csv_median {

/**
 * \brief Структура записи торговых данных
 */
struct trade_record_t {
    int64_t receive_ts;
    int64_t exchange_ts;
    double price;
    double quantity;
    std::string side;
    std::optional<int> rebuild;  // Только для level.csv
};

/**
 * \brief Класс для чтения CSV файлов
 */
class csv_reader {
public:
    /**
     * \brief Читает CSV файл и возвращает список записей
     * \param file_path_ путь к CSV файлу
     * \return вектор записей торговых данных
     * \throws std::runtime_error при ошибках чтения или парсинга
     */
    static std::vector<trade_record_t> read_file(
        const std::filesystem::path& file_path_);

    /**
     * \brief Находит все CSV файлы в директории,
     *        соответствующие маскам
     * \param directory_ директория для поиска
     * \param filename_masks_ список масок для фильтрации
     * \return вектор путей к найденным файлам
     * \throws std::runtime_error при ошибках доступа к директории
     */
    static std::vector<std::filesystem::path> find_csv_files(
        const std::filesystem::path& directory_,
        const std::vector<std::string>& filename_masks_);

private:
    /**
     * \brief Парсит строку CSV в структуру записи
     * \param line_ строка для парсинга
     * \param file_path_ путь к файлу (для сообщений об ошибках)
     * \param line_number_ номер строки (для сообщений об ошибках)
     * \return структура записи торговых данных
     * \throws std::runtime_error при ошибках парсинга
     */
    static trade_record_t parse_line(
        const std::string& line_,
        const std::filesystem::path& file_path_,
        size_t line_number_);

    /**
     * \brief Проверяет, соответствует ли имя файла маскам
     * \param file_path_ путь к файлу
     * \param masks_ список масок для проверки
     * \return true если файл соответствует хотя бы одной маске
     */
    static bool matches_mask(
        const std::filesystem::path& file_path_,
        const std::vector<std::string>& masks_) noexcept;
};

}  // namespace csv_median
