#include "Clienti.hpp"
#include <iostream>

Client& gasesteSauCreeazaClient(std::vector<Client>& clienti, const std::string& numeClient)
{
    for (Client& c : clienti)
        if (c.getNume() == numeClient)
            return c;
    clienti.emplace_back(numeClient);
    return clienti.back();
}

void afiseazaClienti(const std::vector<Client>& clienti)
{
    if (clienti.empty())
        std::cout << "Nu exista clienti inregistrati.\n";
    for (const Client& c : clienti)
        std::cout << " * " << c << "\n";
}
