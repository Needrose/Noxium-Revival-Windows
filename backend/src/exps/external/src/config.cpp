





////////////////////////////////////////////////////////
////////////////////////////
//////////////
// PLEASE USE 'config.jsonc' TO EDIT THE CONFIG OPTIONS             <---------------------------------
//////////////
////////////////////////////
////////////////////////////////////////////////////////
// -yeenrux






#include "dm.hpp"
#include <fstream>

namespace config {

Data settings;

Data load(const std::string& path) {
    std::ifstream file(path);
    std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    settings = parse(text);
    return settings;
}

}
