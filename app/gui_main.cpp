#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_stdlib.h>
#include <spdlog/sinks/ostream_sink.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <cfloat>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include "AlertaLog.hpp"
#include "Cafenea.hpp"
#include "Clienti.hpp"
#include "Exceptii.hpp"
#include "Fabrici.hpp"
#include "IncarcatorDate.hpp"
#include "ListaAprovizionare.hpp"
#include "Text.hpp"

namespace
{
    // paleta: fundal baby blue, panouri mai deschise, butoane albastre
    const ImVec4 FUNDAL(0.78f, 0.89f, 0.98f, 1.0f);
    const ImVec4 PANOU(0.88f, 0.94f, 0.99f, 1.0f);
    const ImVec4 TEXT(0.10f, 0.16f, 0.26f, 1.0f);
    const ImVec4 BUTON(0.58f, 0.76f, 0.93f, 1.0f);
    const ImVec4 BUTON_HOVER(0.46f, 0.68f, 0.90f, 1.0f);
    const ImVec4 BUTON_ACTIV(0.36f, 0.60f, 0.86f, 1.0f);
    const ImVec4 SELECTAT(0.22f, 0.48f, 0.80f, 1.0f);
    const ImVec4 MARGINE(0.55f, 0.70f, 0.85f, 1.0f);
    const ImVec4 ALB(1.0f, 1.0f, 1.0f, 1.0f);
    const float LATIME_MENIU = 290.0f;

    void aplicaTema()
    {
        ImGui::StyleColorsLight();
        ImGuiStyle& stil = ImGui::GetStyle();
        stil.WindowRounding = 0.0f;
        stil.ChildRounding = 8.0f;
        stil.FrameRounding = 6.0f;
        stil.WindowPadding = ImVec2(12.0f, 12.0f);
        stil.FramePadding = ImVec2(10.0f, 5.0f);
        stil.ItemSpacing = ImVec2(10.0f, 6.0f);

        ImVec4* culori = stil.Colors;
        culori[ImGuiCol_WindowBg] = FUNDAL;
        culori[ImGuiCol_ChildBg] = PANOU;
        culori[ImGuiCol_PopupBg] = PANOU;
        culori[ImGuiCol_Text] = TEXT;
        culori[ImGuiCol_Border] = MARGINE;
        culori[ImGuiCol_FrameBg] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        culori[ImGuiCol_Button] = BUTON;
        culori[ImGuiCol_ButtonHovered] = BUTON_HOVER;
        culori[ImGuiCol_ButtonActive] = BUTON_ACTIV;
    }

    // redirecteaza in acelasi buffer std::cout si mesajele din spdlog ([PROMO], [REAPROVIZIONARE] etc.),
    // ca tot ce scrie biblioteca sa apara in panoul de rezultat
    class CapturaCout
    {
    private:
        std::ostringstream buffer;
        std::streambuf* original;
        std::shared_ptr<spdlog::sinks::ostream_sink_mt> sinkLog;

    public:
        CapturaCout()
            : original(std::cout.rdbuf(buffer.rdbuf())),
              sinkLog(std::make_shared<spdlog::sinks::ostream_sink_mt>(buffer))
        {
            sinkLog->set_pattern("%v");   // doar mesajul, fara data si nivel
            spdlog::default_logger()->sinks().push_back(sinkLog);
        }
        CapturaCout(const CapturaCout&) = delete;
        CapturaCout& operator=(const CapturaCout&) = delete;
        ~CapturaCout()
        {
            auto& sinkuri = spdlog::default_logger()->sinks();
            sinkuri.erase(std::remove(sinkuri.begin(), sinkuri.end(), sinkLog), sinkuri.end());
            std::cout.rdbuf(original);
        }

        std::string text() const { return buffer.str(); }
    };

    // lista derulanta dintr-un vector de texte
    void alege(const char* eticheta, const std::vector<std::string>& optiuni, int& ales)
    {
        const std::size_t index = static_cast<std::size_t>(ales);
        if (ImGui::BeginCombo(eticheta, index < optiuni.size() ? optiuni[index].c_str() : ""))
        {
            for (std::size_t i = 0; i < optiuni.size(); ++i)
                if (ImGui::Selectable(optiuni[i].c_str(), i == index))
                    ales = static_cast<int>(i);
            ImGui::EndCombo();
        }
    }

    // lista cu tipurile unei fabrici + campurile cerute de tipul ales; intoarce tipul ales
    template <typename Baza>
    std::string deseneazaFormularFabrica(const Fabrica<Baza>& fabrica, const std::vector<std::string>& tipuri,
                                         int& tipAles, Parametri& campuri)
    {
        alege("Tip", tipuri, tipAles);
        const std::string tip = tipuri[static_cast<std::size_t>(tipAles)];
        for (const auto& camp : fabrica.campuri(tip))
            ImGui::InputText((camp.eticheta + "##" + camp.cheie).c_str(), &campuri[camp.cheie]);
        return tip;
    }

    // meniul din stanga (un buton pe optiune) si formularul + rezultatul in dreapta
    class InterfataCafenea
    {
    private:
        struct Optiune
        {
            std::string eticheta;
            std::function<void()> formular;    // campurile si butonul din panoul din dreapta (optional)
            std::function<void()> laAlegere;   // ruleaza imediat la apasarea butonului din stanga (optional)
        };

        Cafenea& cafenea;
        const ListaAprovizionare& lista;
        std::vector<Client> clienti;
        Fabrica<Promotie> fabricaPromotii;
        Fabrica<Livrator> fabricaLivratori;
        std::vector<std::string> bauturi;
        std::vector<std::string> tipuriPromotie;
        std::vector<std::string> tipuriLivrator;
        std::vector<Optiune> optiuni;
        std::size_t optiuneAleasa = 0;
        int bauturaAleasa = 0;
        int tipPromotie = 0;
        int tipLivrator = 0;
        double cantitate = 100.0;
        std::string ingredient;
        std::string numeClient;
        std::string produse;
        std::string numePromotie;
        std::string caleVanzari = "raport_vanzari.txt";
        std::string caleFinanciar = "raport_financiar.txt";
        std::string caleStoc = "stoc_curent.txt";
        Parametri campuriPromotie;
        Parametri campuriLivrator;
        std::string rezultat;

        // ruleaza o actiune a cafenelei si pastreaza ce a scris/erorile ca sa le afiseze
        template <typename Actiune>
        void ruleaza(Actiune actiune)
        {
            CapturaCout captura;
            try
            {
                actiune();
            }
            catch (const std::exception& e)
            {
                std::cout << "[EROARE] " << e.what() << "\n";
            }
            rezultat = captura.text();
        }

        const std::string& bauturaCurenta() const { return bauturi[static_cast<std::size_t>(bauturaAleasa)]; }

        void schimbaPromotie(bool activa)
        {
            if (cafenea.seteazaStarePromotie(numePromotie, activa))
                std::cout << "[INFO] Starea promotiei a fost schimbata.\n";
            else
                std::cout << "[EROARE] Nu exista nicio promotie cu numele '" << numePromotie << "'.\n";
        }

        void formularComanda()
        {
            alege("Bautura", bauturi, bauturaAleasa);
            if (!bauturi.empty() && ImGui::Button("Comanda"))
                ruleaza([this] { cafenea.proceseazaComanda(bauturaCurenta()); });
        }

        void formularDisponibilitate()
        {
            alege("Bautura", bauturi, bauturaAleasa);
            if (!bauturi.empty() && ImGui::Button("Verifica"))
                ruleaza([this] {
                    if (cafenea.poatePrepara(bauturaCurenta()))
                        std::cout << "[INFO] Exista stoc suficient pentru '" << bauturaCurenta() << "'.\n";
                    else
                        std::cout << "[ATENTIE] Nu se poate prepara '" << bauturaCurenta()
                                  << "' (stoc insuficient).\n";
                });
        }

        void formularReaprovizionare()
        {
            ImGui::InputText("Ingredient", &ingredient);
            ImGui::InputDouble("Cantitate", &cantitate);
            if (ImGui::Button("Reaproviziseaza"))
                ruleaza([this] { cafenea.reaprovizioneaza(ingredient, cantitate); });
        }

        void formularComandaClient()
        {
            ImGui::InputText("Nume client", &numeClient);
            ImGui::InputText("Produse (separate prin ;)", &produse);
            if (ImGui::Button("Plaseaza comanda"))
                ruleaza([this] {
                    cafenea.plaseazaComanda(gasesteSauCreeazaClient(clienti, taie(numeClient)),
                                            imparteProduse(produse));
                });
        }

        // lucreaza pe o copie a cafenelei; cea reala ramane neschimbata
        void formularSimulare()
        {
            ImGui::InputText("Produse (separate prin ;)", &produse);
            if (ImGui::Button("Simuleaza"))
                ruleaza([this] {
                    Cafenea simulare(cafenea);
                    Client simulat("Client simulat");
                    simulare.plaseazaComanda(simulat, imparteProduse(produse));
                    std::cout << "[INFO] Simulare incheiata; stocul si sold-ul real nu s-au modificat.\n";
                });
        }

        void formularSalvare(const char* ce, std::string& cale,
                             const std::function<bool(const std::string&)>& salveaza)
        {
            ImGui::InputText("Fisier", &cale);
            if (ImGui::Button("Salveaza"))
                ruleaza([&] { raporteazaSalvare(salveaza(cale), ce, cale); });
        }

        void formularPromotii()
        {
            if (ImGui::Button("Afiseaza promotiile"))
                ruleaza([this] { cafenea.afiseazaPromotii(); });

            ImGui::SeparatorText("Activare / dezactivare");
            ImGui::InputText("Promotie existenta", &numePromotie);
            if (ImGui::Button("Activeaza"))
                ruleaza([this] { schimbaPromotie(true); });
            ImGui::SameLine();
            if (ImGui::Button("Dezactiveaza"))
                ruleaza([this] { schimbaPromotie(false); });

            ImGui::SeparatorText("Adauga o promotie");
            const std::string tip =
                deseneazaFormularFabrica(fabricaPromotii, tipuriPromotie, tipPromotie, campuriPromotie);
            if (ImGui::Button("Adauga promotia"))
                ruleaza([this, &tip] {
                    cafenea.adaugaPromotie(fabricaPromotii.creeaza(tip, campuriPromotie));
                    std::cout << "[INFO] Promotie adaugata (oprita); porneste-o cu butonul Activeaza.\n";
                });
        }

        // campurile formularului vin din fabrica, deci apar singure pentru orice tip nou
        void formularLivrare()
        {
            ImGui::InputText("Produse (separate prin ;)", &produse);
            const std::string tip =
                deseneazaFormularFabrica(fabricaLivratori, tipuriLivrator, tipLivrator, campuriLivrator);
            if (ImGui::Button("Inregistreaza livrarea"))
                ruleaza([this, &tip] {
                    std::unique_ptr<Livrator> livrator = fabricaLivratori.creeaza(tip, campuriLivrator);
                    cafenea.inregistreazaLivrare(imparteProduse(produse), *livrator);
                    cafenea.afiseazaLivrari();
                });
        }

        // aceleasi 17 optiuni ca in meniul din terminal
        void construiesteOptiuni()
        {
            optiuni.push_back({"1. Stare cafenea", nullptr,
                               [this] { ruleaza([this] { std::cout << cafenea << "\n"; }); }});
            optiuni.push_back({"2. Comanda o bautura", [this] { formularComanda(); }, nullptr});
            optiuni.push_back({"3. Verifica disponibilitate", [this] { formularDisponibilitate(); }, nullptr});
            optiuni.push_back({"4. Raport rentabilitate", nullptr,
                               [this] { ruleaza([this] { cafenea.afiseazaRaportProfitabilitate(); }); }});
            optiuni.push_back({"5. Reaproviziseaza ingredient", [this] { formularReaprovizionare(); }, nullptr});
            optiuni.push_back({"6. Comanda pentru client", [this] { formularComandaClient(); }, nullptr});
            optiuni.push_back({"7. Clienti si fidelitate", nullptr,
                               [this] { ruleaza([this] { afiseazaClienti(clienti); }); }});
            optiuni.push_back({"8. Istoric vanzari", nullptr,
                               [this] { ruleaza([this] { cafenea.afiseazaIstoric(); }); }});
            optiuni.push_back({"9. Salveaza raport vanzari",
                               [this] {
                                   formularSalvare("Raport", caleVanzari, [this](const std::string& cale) {
                                       return cafenea.salveazaRaportVanzari(cale);
                                   });
                               },
                               nullptr});
            optiuni.push_back({"10. Promotii", [this] { formularPromotii(); },
                               [this] { ruleaza([this] { cafenea.afiseazaPromotii(); }); }});
            optiuni.push_back({"11. Raport financiar", nullptr,
                               [this] { ruleaza([this] { cafenea.afiseazaRaportFinanciar(); }); }});
            optiuni.push_back({"12. Salveaza raport financiar",
                               [this] {
                                   formularSalvare("Raport financiar", caleFinanciar,
                                                   [this](const std::string& cale) {
                                                       return cafenea.raportFinanciar().salveazaInFisier(cale);
                                                   });
                               },
                               nullptr});
            optiuni.push_back({"13. Salveaza stocul curent",
                               [this] {
                                   formularSalvare("Stoc", caleStoc, [this](const std::string& cale) {
                                       return cafenea.salveazaStocInFisier(cale);
                                   });
                               },
                               nullptr});
            optiuni.push_back({"14. Simuleaza o comanda", [this] { formularSimulare(); }, nullptr});
            optiuni.push_back({"15. Inregistreaza o livrare", [this] { formularLivrare(); }, nullptr});
            optiuni.push_back({"16. Afiseaza livrarile", nullptr,
                               [this] { ruleaza([this] { cafenea.afiseazaLivrari(); }); }});
            optiuni.push_back({"17. Lista de aprovizionare", nullptr,
                               [this] { ruleaza([this] { std::cout << lista << "\n"; }); }});
        }

        void deseneazaButon(std::size_t i)
        {
            const bool aleasa = (i == optiuneAleasa);
            if (aleasa)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, SELECTAT);
                ImGui::PushStyleColor(ImGuiCol_Text, ALB);
            }
            if (ImGui::Button(optiuni[i].eticheta.c_str(), ImVec2(-FLT_MIN, 0.0f)))
            {
                optiuneAleasa = i;
                rezultat.clear();
                if (optiuni[i].laAlegere)
                    optiuni[i].laAlegere();
            }
            if (aleasa)
                ImGui::PopStyleColor(2);
        }

    public:
        InterfataCafenea(Cafenea& cafeneaDeAfisat, const ListaAprovizionare& listaStoc)
            : cafenea(cafeneaDeAfisat), lista(listaStoc), fabricaPromotii(creeazaFabricaPromotii()),
              fabricaLivratori(creeazaFabricaLivratori()), bauturi(cafeneaDeAfisat.numeBauturi()),
              tipuriPromotie(fabricaPromotii.tipuri()), tipuriLivrator(fabricaLivratori.tipuri())
        {
            construiesteOptiuni();
            if (optiuni[optiuneAleasa].laAlegere)
                optiuni[optiuneAleasa].laAlegere();   // la pornire se vede starea cafenelei
        }

        // lambda-urile din optiuni retin "this": obiectul nu se copiaza
        InterfataCafenea(const InterfataCafenea&) = delete;
        InterfataCafenea& operator=(const InterfataCafenea&) = delete;

        void deseneaza()
        {
            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            ImGui::Begin("Cafenea", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

            ImGui::BeginChild("meniu", ImVec2(LATIME_MENIU, 0.0f), ImGuiChildFlags_Borders);
            ImGui::TextUnformatted("MENIU CAFENEA");
            ImGui::Separator();
            ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.0f, 0.5f));
            for (std::size_t i = 0; i < optiuni.size(); ++i)
                deseneazaButon(i);
            ImGui::PopStyleVar();
            ImGui::EndChild();

            ImGui::SameLine();
            ImGui::BeginChild("continut", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
            ImGui::TextUnformatted(optiuni[optiuneAleasa].eticheta.c_str());
            ImGui::Separator();
            if (optiuni[optiuneAleasa].formular)
            {
                optiuni[optiuneAleasa].formular();
                ImGui::Separator();
            }
            ImGui::TextUnformatted("Rezultat:");
            ImGui::BeginChild("rezultat", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_HorizontalScrollbar);
            ImGui::TextUnformatted(rezultat.c_str());
            ImGui::EndChild();
            ImGui::EndChild();
            ImGui::End();
        }
    };
}

int main()
{
    try
    {
        Cafenea cafenea("Bobis_Bob_Caffe", 1500.0);
        IncarcatorDate::populeaza(cafenea);

        std::shared_ptr<ListaAprovizionare> lista = std::make_shared<ListaAprovizionare>();
        cafenea.adaugaObservator(std::make_shared<AlertaLog>());
        cafenea.adaugaObservator(lista);

        if (!glfwInit())
            throw EroareCafenea("nu pot porni GLFW.");
#ifdef __APPLE__
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
        const char* versiuneGlsl = "#version 150";
#else
        const char* versiuneGlsl = "#version 130";
#endif
        GLFWwindow* fereastra = glfwCreateWindow(1200, 760, "Cafenea", nullptr, nullptr);
        if (fereastra == nullptr)
        {
            glfwTerminate();
            throw EroareCafenea("nu pot crea fereastra.");
        }
        glfwMakeContextCurrent(fereastra);
        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().FontGlobalScale = 1.2f;
        aplicaTema();
        ImGui_ImplGlfw_InitForOpenGL(fereastra, true);
        ImGui_ImplOpenGL3_Init(versiuneGlsl);

        InterfataCafenea interfata(cafenea, *lista);
        while (!glfwWindowShouldClose(fereastra))
        {
            glfwPollEvents();
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();
            interfata.deseneaza();
            ImGui::Render();

            int latime = 0, inaltime = 0;
            glfwGetFramebufferSize(fereastra, &latime, &inaltime);
            glViewport(0, 0, latime, inaltime);
            glClearColor(FUNDAL.x, FUNDAL.y, FUNDAL.z, FUNDAL.w);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(fereastra);
        }

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(fereastra);
        glfwTerminate();
    }
    catch (const std::exception& e)
    {
        std::cout << "[EROARE] " << e.what() << "\n";
        return 1;
    }
    return 0;
}
