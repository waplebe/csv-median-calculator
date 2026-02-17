/**
 * \file config_parser.hpp
 * \brief Парсинг и валидация TOML конфигурации
 */

#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <toml++/toml.hpp>

namespace csv_median {

/**
 * \brief Структура конфигурации приложения
 */
struct config_t {
    std::filesystem::path input_dir;
    std::optional<std::filesystem::path> output_dir;
    std::vector<std::string> filename_masks;
};

/**
 * \brief Класс для парсинга и валидации конфигурации
 */
class config_parser {
public:
    /**
     * \brief Парсит конфигурационный файл
     * \param config_path_ путь к конфигурационному файлу
     * \return структура конфигурации
     * \throws std::runtime_error при ошибках парсинга или валидации
     */
    static config_t parse(
        const std::filesystem::path& config_path_);

private:
    /**
     * \brief Валидирует структуру TOML таблицы
     * \param table_ таблица для валидации
     * \throws std::runtime_error при некорректной структуре
     */
    static void validate_config(const toml::table& table_);

    /**
     * \brief Получает директорию исполняемого файла
     * \return путь к директории
     */
    static std::filesystem::path executable_directory() noexcept;
};

}  // namespace csv_median
