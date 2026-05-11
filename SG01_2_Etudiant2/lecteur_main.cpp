#include "LecteurPhysiqueLocal.h"

#include <iostream>
#include <stdexcept>
#include <csignal>

/**
 * Point d'entrée du processus LecteurPhysique – V1.
 *
 * Ce programme tourne sur chaque machine lecteur du réseau.
 * Il collecte les informations système locales, puis attend
 * en boucle les requêtes de découverte du Master (multicast UDP).
 *
 * Gestion SIGINT/SIGTERM : arrêt propre avec IP_DROP_MEMBERSHIP.
 *
 * [POINT D'INTEGRATION] Ce main() peut être enrichi pour démarrer
 * la réception de vidéos (UC7 – autre étudiant).
 */

// Pointeur global vers le lecteur pour le handler de signal
static LecteurPhysiqueLocal* g_lecteur = nullptr;

static void handlerSignal(int /*signum*/) {
    if (g_lecteur) {
        g_lecteur->arreter();
    }
}

int main() {
    std::cout << "=== SG01.2 – Lecteur Physique V1 ===" << std::endl;

    try {
        LecteurPhysiqueLocal lecteur;
        g_lecteur = &lecteur;

        // Installer les handlers SIGINT (Ctrl+C) et SIGTERM (kill)
        std::signal(SIGINT,  handlerSignal);
        std::signal(SIGTERM, handlerSignal);

        // Collecter les informations de la machine locale
        std::cout << "[Lecteur] Collecte des informations systeme..." << std::endl;
        lecteur.collecterInfosLocales();

        // Afficher un résumé des informations collectées
        std::cout << "[Lecteur] Informations collectees :" << std::endl;
        std::cout << "  Nom      : " << lecteur.getNom()       << std::endl;
        std::cout << "  IP       : " << lecteur.getIp()        << std::endl;
        std::cout << "  MAC      : " << lecteur.getMac()       << std::endl;
        std::cout << "  OS       : " << lecteur.getOs()        << std::endl;
        std::cout << "  CPU      : " << lecteur.getProcesseur()<< std::endl;
        std::cout << "  Memoire  : " << lecteur.getMemoireMo() << " Mo" << std::endl;

        // Démarrer l'écoute multicast (sort proprement sur SIGINT/SIGTERM)
        std::cout << "\n[Lecteur] Demarrage de l'ecoute multicast..." << std::endl;
        lecteur.demarrerEcoute();

        g_lecteur = nullptr;
        std::cout << "[Lecteur] Arret propre." << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "[Lecteur] Erreur fatale : " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
