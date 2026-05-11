#pragma once

#include "LecteurPhysique.h"
#include <string>
#include <chrono>

/**
 * Représente un lecteur physique vu depuis le Master.
 * Hérite de LecteurPhysique et ajoute des métadonnées de découverte réseau.
 * Utilisé par DecouverteurReseau pour stocker les lecteurs détectés (UC4).
 * Affiché dans l'interface Master (UC3) et sauvegardé en BDD (UC5).
 */
class LecteurPhysiqueDistant : public LecteurPhysique {
public:
    LecteurPhysiqueDistant();

    /**
     * Construit un LecteurPhysiqueDistant à partir d'une chaîne JSON.
     * [PROVISOIRE V0] Utilise JsonUtil - à remplacer par nlohmann/json en V1.
     * @param json Chaîne JSON reçue via UDP depuis le lecteur.
     * @return Instance initialisée.
     * @throws std::runtime_error si le JSON est invalide ou vide.
     */
    static LecteurPhysiqueDistant depuisJson(const std::string& json);

    /**
     * Affiche les informations du lecteur sur la sortie standard.
     * Réalise la visualisation UC3.
     */
    void afficher() const;

    /** @return Horodatage du dernier contact réseau. */
    std::chrono::system_clock::time_point getDernierContact() const;

private:
    std::chrono::system_clock::time_point m_dernierContact;
};
