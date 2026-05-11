#pragma once

#include <string>

/**
 * Représente une configuration réseau du système SG01.2.
 * Contient les paramètres nécessaires à la découverte multicast.
 * Sauvegardée et relue depuis la BDD dans le cadre de UC5.
 * Alignée sur le nom "ConfigReseau" des diagrammes UML.
 */
class ConfigReseau {
public:
    /**
     * Constructeur par défaut avec valeurs provisoires V0.
     */
    ConfigReseau();

    /**
     * Constructeur complet.
     * @param nom             Nom identifiant cette configuration.
     * @param adresseMulticast Adresse IP multicast (ex: "239.0.0.1").
     * @param portMulticast   Port d'envoi de la découverte (ex: 5000).
     * @param portReponse     Port d'écoute des réponses côté Master (ex: 5001).
     */
    ConfigReseau(const std::string& nom,
                 const std::string& adresseMulticast,
                 int portMulticast,
                 int portReponse);

    // --- Getters ---

    const std::string& getNom() const;
    const std::string& getAdresseMulticast() const;
    int getPortMulticast() const;
    int getPortReponse() const;

    // --- Setters ---

    void setNom(const std::string& nom);
    void setAdresseMulticast(const std::string& adresseMulticast);
    void setPortMulticast(int portMulticast);
    void setPortReponse(int portReponse);

private:
    std::string m_nom;
    std::string m_adresseMulticast;
    int         m_portMulticast;
    int         m_portReponse;
};
