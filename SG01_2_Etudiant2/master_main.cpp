#include "DecouverteReseau.h"
#include "ConfigReseau.h"
#include "BDD.h"

#include <iostream>
#include <stdexcept>

/**
 * Point d'entrée du processus Master – V0.
 *
 * Enchaîne :
 *   UC4 → Rechercher les lecteurs physiques (découverte multicast)
 *   UC3 → Visualiser les lecteurs physiques (affichage console)
 *   UC5 → Enregistrer la configuration réseau (persistance SQLite)
 *
 * [PROVISOIRE V0] La configuration réseau est codée en dur.
 * En V1, elle sera lue depuis la BDD ou une IHM.
 *
 * [POINT D'INTÉGRATION] Ce main() sera remplacé ou appelé depuis
 * la classe Master de l'architecture globale.
 */
int main() {
    std::cout << "=== SG01.2 – Master V0 ===" << std::endl;

    // ----------------------------------------------------------
    // [PROVISOIRE V0] Configuration codée en dur
    // À terme : lue depuis la BDD ou configurée via IHM
    // ----------------------------------------------------------
    ConfigReseau config("ConfigV0", "239.0.0.1", 5000, 5001);

    try {
        // -------------------------------------------------------
        // UC4 : Rechercher les lecteurs physiques
        // -------------------------------------------------------
        std::cout << "\n[UC4] Lancement de la découverte réseau..." << std::endl;
        DecouverteReseau decouvreur(config);
        decouvreur.lancerDecouverte();

        // -------------------------------------------------------
        // UC3 : Visualiser les lecteurs physiques
        // -------------------------------------------------------
        decouvreur.afficherLecteurs();

        // -------------------------------------------------------
        // UC5 : Enregistrer la configuration réseau en BDD
        // -------------------------------------------------------
        std::cout << "\n[UC5] Enregistrement de la configuration en base..." << std::endl;
        BDD bdd("sg01_config.db");

        if (!bdd.initialiser()) {
            std::cerr << "[UC5] Erreur : impossible d'initialiser la base de données." << std::endl;
            return 1;
        }

        int configId = bdd.enregistrerConfigReseau(config);
        if (configId <= 0) {
            std::cerr << "[UC5] Erreur : impossible d'enregistrer la configuration réseau." << std::endl;
            return 1;
        }

        std::cout << "[UC5] Configuration enregistrée (id=" << configId << ")." << std::endl;

        for (const auto& lecteur : decouvreur.getLecteursTrouves()) {
            if (bdd.enregistrerLecteur(configId, lecteur)) {
                std::cout << "[UC5] Lecteur enregistré : " << lecteur.getNom() << std::endl;
            } else {
                std::cerr << "[UC5] Erreur lors de l'enregistrement du lecteur : "
                          << lecteur.getNom() << std::endl;
            }
        }

        std::cout << "\n[Master] V0 terminée avec succès." << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "[Master] Erreur fatale : " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
