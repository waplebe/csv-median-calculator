#include "config_parser.hpp"

#include <fstream>
#include <stdexcept>

#include <spdlog/spdlog.h>
#include <toml++/toml.hpp>

#include <format>

namespace csv_median {

config_t config_parser::parse(
    const std::filesystem::path& config_path_)
{
    if (!std::filesystem::exists(config_path_)) {
        throw std::runtime_error(
            std::format("Конфигурационный файл не найден: {}",
                config_path_.string()));
    }

    spdlog::info("Чтение конфигурации: {}",
        config_path_.string());

    toml::table table;
    try {
        table = toml::parse_file(config_path_.string());
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(
            std::format("Ошибка парсинга TOML файла {}: {}",
                config_path_.string(), e.what()));
    }

    validate_config(table);

    config_t config;
    const auto& main_section = table["main"].as_table();

    // Обязательный параметр input
    if (!main_section->contains("input")) {
        throw std::runtime_error(
            "Отсутствует обязательный параметр 'input' "
            "в секции [main]");
    }
    config.input_dir =
        main_section->at("input").value<std::string>().value();

    if (!std::filesystem::exists(config.input_dir)) {
        throw std::runtime_error(
            std::format("Входная директория не существует: {}",
                config.input_dir.string()));
    }

    if (!std::filesystem::is_directory(config.input_dir)) {
        throw std::runtime_error(
            std::format("Путь не является директорией: {}",
                config.input_dir.string()));
    }

    spdlog::info("Входная директория: {}",
        config.input_dir.string());

    // Опциональный параметр output
    if (main_section->contains("output")) {
        config.output_dir =
            main_section->at("output").value<std::string>().value();
        spdlog::info("Выходная директория: {}",
            config.output_dir->string());
    } else {
        spdlog::info(
            "Выходная директория не указана, "
            "будет использована директория 'output'");
    }

    // Опциональный параметр filename_mask
    if (main_section->contains("filename_mask")) {
        const auto& mask_array =
            main_section->at("filename_mask").as_array();
        for (const auto& item : *mask_array) {
            if (item.is_string()) {
                config.filename_masks.push_back(
                    item.value<std::string>().value());
            }
        }
        spdlog::info("Найдено масок для фильтрации файлов: {}",
            config.filename_masks.size());
    }

    return config;
}

void config_parser::validate_config(
    const toml::table& table_)
{
    if (!table_.contains("main")) {
        throw std::runtime_error(
            "Отсутствует секция [main] "
            "в конфигурационном файле");
    }

    if (!table_["main"].is_table()) {
        throw std::runtime_error(
            "Секция [main] должна быть таблицей");
    }
}

std::filesystem::path config_parser::executable_directory()
    noexcept
{
    // В Windows можно использовать GetModuleFileName,
    // но для простоты используем текущую директорию
    return std::filesystem::current_path();
}

}  // namespace csv_median
