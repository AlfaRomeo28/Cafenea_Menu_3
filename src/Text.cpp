#include "Text.hpp"
#include <iostream>
#include <sstream>

std::string taie(const std::string& text)
{
    std::size_t inc = text.find_first_not_of(" \t\r");
    if (inc == std::string::npos)
        return "";
    std::size_t sf = text.find_last_not_of(" \t\r");
    return text.substr(inc, sf - inc + 1);
}

std::vector<std::string> imparteProduse(const std::string& linie)
{
    std::vector<std::string> produse;
    std::stringstream ss(linie);
    std::string bucata;
    while (std::getline(ss, bucata, ';'))
    {
        bucata = taie(bucata);
        if (!bucata.empty())
            produse.push_back(bucata);
    }
    return produse;
}

void raporteazaSalvare(bool reusit, const std::string& ce, const std::string& cale)
{
    if (reusit)
        std::cout << "[INFO] " << ce << " salvat in '" << cale << "'.\n";
    else
        std::cout << "[EROARE] Nu am putut scrie fisierul '" << cale << "'.\n";
}
