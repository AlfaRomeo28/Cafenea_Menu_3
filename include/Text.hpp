#ifndef TEXT_HPP
#define TEXT_HPP

#include <string>
#include <vector>

std::string taie(const std::string& text);

// "Espresso; Cappuccino" -> {"Espresso", "Cappuccino"}
std::vector<std::string> imparteProduse(const std::string& linie);

// mesajul standard dupa salvarea unui raport intr-un fisier
void raporteazaSalvare(bool reusit, const std::string& ce, const std::string& cale);

#endif
