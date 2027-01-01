#include "Fabrici.hpp"
#include "LivratorFix.hpp"
#include "LivratorPrag.hpp"
#include "LivratorProcent.hpp"
#include "PromotieNPlusUnu.hpp"
#include "PromotiePragCantitate.hpp"
#include "PromotieProcent.hpp"
#include "PromotieReducereFixa.hpp"

namespace
{
    // campul "activa" este optional (lipsa = promotie oprita)
    bool esteActiva(const Parametri& p)
    {
        return p.find("activa") != p.end() && parametru<bool>(p, "activa");
    }
}

Fabrica<Promotie> creeazaFabricaPromotii()
{
    Fabrica<Promotie> fabrica("promotii");

    fabrica.inregistreaza("procent", {{"nume", "Nume promotie"}, {"produs", "Produs vizat"}, {"procent", "Reducere (%)"}}, [](const Parametri& p) {
        return std::make_unique<PromotieProcent>(parametru<std::string>(p, "nume"),
                                                 parametru<std::string>(p, "produs"),
                                                 parametru<double>(p, "procent"), esteActiva(p));
    });
    fabrica.inregistreaza("n_plus_unu", {{"nume", "Nume promotie"}, {"produs", "Produs vizat"}, {"n", "Cumperi cate bucati (a n urmatoarea e gratis)"}}, [](const Parametri& p) {
        return std::make_unique<PromotieNPlusUnu>(parametru<std::string>(p, "nume"),
                                                  parametru<std::string>(p, "produs"),
                                                  parametru<int>(p, "n"), esteActiva(p));
    });
    fabrica.inregistreaza("prag", {{"nume", "Nume promotie"}, {"produs", "Produs vizat"}, {"prag", "Prag (nr. bucati)"}, {"procent", "Reducere (%)"}}, [](const Parametri& p) {
        return std::make_unique<PromotiePragCantitate>(parametru<std::string>(p, "nume"),
                                                       parametru<std::string>(p, "produs"),
                                                       parametru<int>(p, "prag"),
                                                       parametru<double>(p, "procent"), esteActiva(p));
    });
    fabrica.inregistreaza("fixa", {{"nume", "Nume promotie"}, {"produs", "Produs vizat"}, {"suma", "Reducere pe bucata (Lei leuti)"}}, [](const Parametri& p) {
        return std::make_unique<PromotieReducereFixa>(parametru<std::string>(p, "nume"),
                                                      parametru<std::string>(p, "produs"),
                                                      parametru<double>(p, "suma"), esteActiva(p));
    });
    return fabrica;
}

Fabrica<Livrator> creeazaFabricaLivratori()
{
    Fabrica<Livrator> fabrica("livratori");

    fabrica.inregistreaza("procent", {{"firma", "Numele firmei"}, {"procent", "Comision (%)"}}, [](const Parametri& p) {
        return std::make_unique<LivratorProcent>(parametru<std::string>(p, "firma"),
                                                 parametru<double>(p, "procent"));
    });
    fabrica.inregistreaza("fix", {{"firma", "Numele firmei"}, {"taxa", "Taxa fixa (Lei leuti)"}}, [](const Parametri& p) {
        return std::make_unique<LivratorFix>(parametru<std::string>(p, "firma"),
                                             parametru<double>(p, "taxa"));
    });
    fabrica.inregistreaza("prag", {{"firma", "Numele firmei"}, {"prag", "Livrare gratuita de la (Lei leuti)"}, {"taxa", "Taxa sub prag (Lei leuti)"}}, [](const Parametri& p) {
        return std::make_unique<LivratorPrag>(parametru<std::string>(p, "firma"),
                                              parametru<double>(p, "prag"),
                                              parametru<double>(p, "taxa"));
    });
    return fabrica;
}
