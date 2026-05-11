#include "LecteurPhysiqueDistant.h"
#include "JsonUtil.h"

#include <iostream>
#include <stdexcept>
#include <iomanip>
#include <ctime>

LecteurPhysiqueDistant::LecteurPhysiqueDistant()
    : m_dernierContact(std::chrono::system_clock::now()) {
}

LecteurPhysiqueDistant LecteurPhysiqueDistant::depuisJson(const std::string& json) {
    if (json.empty()) {
        throw std::runtime_error("JSON vide, impossible de créer un LecteurPhysiqueDistant");
    }

    auto champs = JsonUtil::parser(json);

    LecteurPhysiqueDistant lecteur;

    // Remplissage des attributs depuis le JSON parsé
    // On utilise des valeurs par défaut si un champ est absent
    lecteur.m_nom             = champs.count("nom")            ? champs["nom"]             : "Inconnu";
    lecteur.m_ip              = champs.count("ip")             ? champs["ip"]              : "0.0.0.0";
    lecteur.m_mac             = champs.count("mac")            ? champs["mac"]             : "00:00:00:00:00:00";
    lecteur.m_os              = champs.count("os")             ? champs["os"]              : "";
    lecteur.m_typeMachine     = champs.count("typeMachine")    ? champs["typeMachine"]     : "";
    lecteur.m_resolution      = champs.count("resolution")     ? champs["resolution"]      : "N/A";
    lecteur.m_processeur      = champs.count("processeur")     ? champs["processeur"]      : "";
    lecteur.m_lecteurVideo    = champs.count("lecteurVideo")   ? champs["lecteurVideo"]    : "";
    lecteur.m_layoutAffichage = champs.count("layoutAffichage")? champs["layoutAffichage"] : "plein_ecran";

    // Conversion des champs numériques (avec protection contre les valeurs invalides)
    try {
        lecteur.m_tailleEcranPouces = champs.count("tailleEcran")
            ? std::stoi(champs["tailleEcran"]) : 0;
    } catch (...) {
        lecteur.m_tailleEcranPouces = 0;
    }

    try {
        lecteur.m_memoireMo = champs.count("memoire")
            ? std::stoi(champs["memoire"]) : 0;
    } catch (...) {
        lecteur.m_memoireMo = 0;
    }

    try {
        lecteur.m_nbMaxVideos = champs.count("nbMaxVideos")
            ? std::stoi(champs["nbMaxVideos"]) : 1;
    } catch (...) {
        lecteur.m_nbMaxVideos = 1;
    }

    lecteur.m_dernierContact = std::chrono::system_clock::now();

    return lecteur;
}

void LecteurPhysiqueDistant::afficher() const {
    // UC3 : Visualiser les lecteurs physiques
    auto t = std::chrono::system_clock::to_time_t(m_dernierContact);

    std::cout << "  Nom          : " << m_nom                    << "\n";
    std::cout << "  IP           : " << m_ip                     << "\n";
    std::cout << "  MAC          : " << m_mac                    << "\n";
    std::cout << "  OS           : " << m_os                     << "\n";
    std::cout << "  Type machine : " << m_typeMachine            << "\n";
    std::cout << "  Processeur   : " << m_processeur             << "\n";
    std::cout << "  Mémoire      : " << m_memoireMo << " Mo"     << "\n";
    std::cout << "  Résolution   : " << m_resolution             << "\n";
    std::cout << "  Lecteur vidéo: " << m_lecteurVideo           << "\n";
    std::cout << "  Layout       : " << m_layoutAffichage        << "\n";
    std::cout << "  Max vidéos   : " << m_nbMaxVideos            << "\n";
    std::cout << "  Vu le        : " << std::put_time(std::localtime(&t), "%H:%M:%S") << "\n";
}

std::chrono::system_clock::time_point LecteurPhysiqueDistant::getDernierContact() const {
    return m_dernierContact;
}
