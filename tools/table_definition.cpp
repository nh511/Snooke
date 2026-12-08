#include <Snooker/Data/TableDefinition.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char** argv)
{
    if (argc != 3) {
        std::cerr << "usage: snooker_table_definition <input.snooker> <output.snooker>\n";
        return 1;
    }

    std::ifstream input(argv[1], std::ios::binary);
    if (!input) {
        std::cerr << "cannot read table definition: " << argv[1] << '\n';
        return 1;
    }
    const std::string text((std::istreambuf_iterator<char>(input)), {});
    Snooker::TableDefinition table;
    std::string error;
    if (!Snooker::TableDefinition::Deserialize(text, table, &error)) {
        std::cerr << "invalid table definition: " << error << '\n';
        return 1;
    }

    std::ofstream output(argv[2], std::ios::binary);
    output << table.Serialize();
    output.close();
    if (!output) {
        std::cerr << "cannot write table definition: " << argv[2] << '\n';
        return 1;
    }
    return 0;
}
