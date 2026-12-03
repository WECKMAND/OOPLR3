#include "cli.h"

#include "Logger.h"
#include "application.h"
#include "command_chain.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <utility>

namespace {

std::string trim_copy(std::string text) {
    const auto not_space = [](unsigned char ch) { return std::isspace(ch) == 0; };

    text.erase(text.begin(),
               std::find_if(text.begin(), text.end(), not_space));
    text.erase(std::find_if(text.rbegin(), text.rend(), not_space).base(),
               text.end());
    return text;
}

}  // namespace

int run_cli(std::istream& in, std::ostream& out) {
    Application app;

    // тренировочный склад - команда add product не требует
    // warehouseId, а второй склад можно создать и перенести товар.
    const int default_warehouse = app.create_warehouse(50);

    Logger::instance().set_sink([&out](const std::string& line) {
        out << "  [log] " << line << "\n";
    });

    out << "Магазин и склад. Введите help для списка команд.\n";
    out << "Склад по умолчанию: #" << default_warehouse << " (50 позиций).\n";

    CommandChain chain(app, out);
    std::string line;

    while (true) {
        out << "shop> " << std::flush;
        if (!std::getline(in, line)) {
            out << "\n";
            break;
        }

        line = trim_copy(std::move(line));
        if (line.empty())
            continue;
        if (line == "quit" || line == "exit")
            break;

        try {
            auto command = chain.parse(line);
            if (command)
                app.execute(std::move(command));
        } catch (const CommandInputError& error) {
            out << "Ошибка ввода: " << error.what() << "\n";
        } catch (const std::exception& error) {
            out << "Ошибка: " << error.what() << "\n";
        }
    }

    out << "Выход.\n";
    Logger::instance().set_sink([](const std::string&) {});
    return 0;
}
