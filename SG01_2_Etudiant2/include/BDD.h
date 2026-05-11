#pragma once

#include "ConfigReseau.h"
#include "LecteurPhysiqueDistant.h"
#include <sqlite3.h>
#include <string>
#include <vector>

/**
 * Gère la persistance locale via SQLite.
 * Réalise UC5 : enregistrer et relire la configuration réseau
 * ainsi que les caractéristiques des lecteurs physiques détectés.
 * Alignée sur le nom "BDD" des diagrammes UML.
 *
 * Prérequis système : libsqlite3-dev (sudo apt install libsqlite3-dev).
 */
class BDD {
public:
    /**
     * Prépare l'accès à la base de données.
     * @param cheminFichier Chemin vers le fichier SQLite (ex: "sg01_config.db").
     */
    explicit BDD(const std::string& cheminFichier);

    /**
     * Ferme la connexion SQLite proprement.
     */
    ~BDD();

    /**
     * Ouvre la connexion et crée les tables si elles n'existent pas encore.
     * @return true si l'initialisation réussit.
     */
    bool initialiser();

    /**
     * Enregistre une configuration réseau dans la BDD.
     * Si une configuration avec le même nom existe déjà, elle est ignorée.
     * @param config Configuration à sauvegarder.
     * @return ID SQLite de la configuration (>0), ou -1 en cas d'erreur.
     */
    int enregistrerConfigReseau(const ConfigReseau& config);

    /**
     * Enregistre un lecteur physique associé à une configuration.
     * Si un lecteur avec la même IP existe déjà pour cette config, il est mis à jour.
     * @param configId ID de la configuration parente.
     * @param lecteur  Lecteur à sauvegarder.
     * @return true si l'opération réussit.
     */
    bool enregistrerLecteur(int configId, const LecteurPhysiqueDistant& lecteur);

    /**
     * Charge tous les lecteurs associés à une configuration depuis la BDD.
     * @param configId ID de la configuration.
     * @return Vecteur de lecteurs chargés.
     */
    std::vector<LecteurPhysiqueDistant> chargerLecteurs(int configId) const;

    /**
     * Charge une configuration réseau par son nom.
     * @param nom Nom de la configuration recherchée.
     * @return ConfigReseau chargée (vide si non trouvée).
     */
    ConfigReseau chargerConfigReseau(const std::string& nom) const;

private:
    /**
     * Crée les tables config_reseau et lecteur_physique si absentes.
     * @return true si la création réussit.
     */
    bool creerTables();

    /**
     * Affiche un message d'erreur SQLite sur stderr.
     * @param msg Message contextuel.
     */
    void logErreur(const std::string& msg) const;

    std::string m_cheminFichier;
    sqlite3*    m_db;
};
