#ifndef CLIENTI_HPP
#define CLIENTI_HPP

#include <string>
#include <vector>
#include "Client.hpp"

// cauta clientul dupa nume; daca nu exista, il creeaza (nume gol -> EroareDateInvalide)
Client& gasesteSauCreeazaClient(std::vector<Client>& clienti, const std::string& numeClient);

// afiseaza clientii si nivelurile lor de fidelitate
void afiseazaClienti(const std::vector<Client>& clienti);

#endif
