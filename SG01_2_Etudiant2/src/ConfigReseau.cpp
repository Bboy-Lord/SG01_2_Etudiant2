#include "ConfigReseau.h"
#include "Constantes.h"

ConfigReseau::ConfigReseau()
    : m_nom("ConfigDefaut"),
      m_adresseMulticast(ADRESSE_MULTICAST),
      m_portMulticast(PORT_MULTICAST),
      m_portReponse(PORT_REPONSE) {
}

ConfigReseau::ConfigReseau(const std::string& nom,
                           const std::string& adresseMulticast,
                           int portMulticast,
                           int portReponse)
    : m_nom(nom),
      m_adresseMulticast(adresseMulticast),
      m_portMulticast(portMulticast),
      m_portReponse(portReponse) {
}

// --- Getters ---

const std::string& ConfigReseau::getNom() const {
    return m_nom;
}

const std::string& ConfigReseau::getAdresseMulticast() const {
    return m_adresseMulticast;
}

int ConfigReseau::getPortMulticast() const {
    return m_portMulticast;
}

int ConfigReseau::getPortReponse() const {
    return m_portReponse;
}

// --- Setters ---

void ConfigReseau::setNom(const std::string& nom) {
    m_nom = nom;
}

void ConfigReseau::setAdresseMulticast(const std::string& adresseMulticast) {
    m_adresseMulticast = adresseMulticast;
}

void ConfigReseau::setPortMulticast(int portMulticast) {
    m_portMulticast = portMulticast;
}

void ConfigReseau::setPortReponse(int portReponse) {
    m_portReponse = portReponse;
}
