#include "DecouverteReseau.h"
#include "Constantes.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/select.h>
#include <cstring>
#include <iostream>
#include <stdexcept>

DecouverteReseau::DecouverteReseau(const ConfigReseau& config)
    : m_config(config),
      m_socketEnvoi(-1),
      m_socketReception(-1) {

    // Créer le socket UDP pour l'envoi multicast
    m_socketEnvoi = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_socketEnvoi < 0) {
        throw std::runtime_error("[DecouverteurReseau] Impossible de créer le socket d'envoi");
    }

    // Limiter le TTL multicast à 1 (réseau local uniquement)
    int ttl = 1;
    setsockopt(m_socketEnvoi, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(ttl));

    // Créer le socket UDP pour la réception des réponses
    m_socketReception = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_socketReception < 0) {
        close(m_socketEnvoi);
        throw std::runtime_error("[DecouverteurReseau] Impossible de créer le socket de réception");
    }

    // Permettre la réutilisation immédiate du port en cas de redémarrage
    int reuse = 1;
    setsockopt(m_socketReception, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    // Lier le socket de réception sur le port de réponse
    sockaddr_in addrReception{};
    addrReception.sin_family      = AF_INET;
    addrReception.sin_port        = htons(m_config.getPortReponse());
    addrReception.sin_addr.s_addr = INADDR_ANY;

    if (bind(m_socketReception,
             reinterpret_cast<sockaddr*>(&addrReception),
             sizeof(addrReception)) < 0) {
        close(m_socketEnvoi);
        close(m_socketReception);
        throw std::runtime_error(
            "[DecouverteurReseau] Impossible de lier le socket sur le port " +
            std::to_string(m_config.getPortReponse()));
    }
}

DecouverteReseau::~DecouverteReseau() {
    if (m_socketEnvoi >= 0) {
        close(m_socketEnvoi);
    }
    if (m_socketReception >= 0) {
        close(m_socketReception);
    }
}

void DecouverteReseau::lancerDecouverte() {
    m_lecteurs.clear();
    envoyerRequeteDecouverte();
    attendreReponses(TIMEOUT_DECOUVERTE_MS);
}

void DecouverteReseau::envoyerRequeteDecouverte() {
    sockaddr_in addrMulticast{};
    addrMulticast.sin_family = AF_INET;
    addrMulticast.sin_port   = htons(m_config.getPortMulticast());
    inet_pton(AF_INET, m_config.getAdresseMulticast().c_str(), &addrMulticast.sin_addr);

    const char* msg = MSG_DECOUVERTE;
    ssize_t envoye = sendto(m_socketEnvoi, msg, strlen(msg), 0,
                            reinterpret_cast<sockaddr*>(&addrMulticast),
                            sizeof(addrMulticast));

    if (envoye < 0) {
        std::cerr << "[DecouverteurReseau] Erreur lors de l'envoi de la requête." << std::endl;
    } else {
        std::cout << "[DecouverteurReseau] Requête envoyée sur "
                  << m_config.getAdresseMulticast() << ":"
                  << m_config.getPortMulticast() << std::endl;
    }
}

void DecouverteReseau::attendreReponses(int timeoutMs) {
    char buffer[4096];
    sockaddr_in addrEmetteur{};
    socklen_t tailleAddr = sizeof(addrEmetteur);

    // Configurer le délai d'expiration pour select()
    timeval tv{};
    tv.tv_sec  = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;

    std::cout << "[DecouverteurReseau] Attente des réponses ("
              << timeoutMs << " ms)..." << std::endl;

    while (true) {
        fd_set ensemble;
        FD_ZERO(&ensemble);
        FD_SET(m_socketReception, &ensemble);

        // select() modifie tv à chaque appel, donc on travaille avec une copie
        timeval tvCopie = tv;
        int pret = select(m_socketReception + 1, &ensemble, nullptr, nullptr, &tvCopie);

        if (pret < 0) {
            std::cerr << "[DecouverteurReseau] Erreur select()." << std::endl;
            break;
        }
        if (pret == 0) {
            break; // Timeout : fin de l'attente
        }

        if (FD_ISSET(m_socketReception, &ensemble)) {
            int nbOctets = recvfrom(m_socketReception,
                                    buffer, sizeof(buffer) - 1, 0,
                                    reinterpret_cast<sockaddr*>(&addrEmetteur),
                                    &tailleAddr);
            if (nbOctets <= 0) {
                continue;
            }

            buffer[nbOctets] = '\0';
            std::string json(buffer);

            try {
                LecteurPhysiqueDistant lecteur = LecteurPhysiqueDistant::depuisJson(json);
                m_lecteurs.push_back(lecteur);
                std::cout << "[DecouverteurReseau] Lecteur trouvé : "
                          << lecteur.getNom() << " (" << lecteur.getIp() << ")" << std::endl;
            } catch (const std::exception& e) {
                char ipSrc[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &addrEmetteur.sin_addr, ipSrc, sizeof(ipSrc));
                std::cerr << "[DecouverteurReseau] Réponse invalide depuis "
                          << ipSrc << " : " << e.what() << std::endl;
            }

            // Réinitialiser le timeout pour continuer d'écouter les autres lecteurs
            tv.tv_sec  = timeoutMs / 1000;
            tv.tv_usec = (timeoutMs % 1000) * 1000;
        }
    }

    std::cout << "[DecouverteurReseau] " << m_lecteurs.size()
              << " lecteur(s) détecté(s)." << std::endl;
}

const std::vector<LecteurPhysiqueDistant>& DecouverteReseau::getLecteursTrouves() const {
    return m_lecteurs;
}

void DecouverteReseau::afficherLecteurs() const {
    if (m_lecteurs.empty()) {
        std::cout << "\nAucun lecteur physique détecté sur le réseau." << std::endl;
        return;
    }

    std::cout << "\n======================================" << std::endl;
    std::cout << "  LECTEURS PHYSIQUES DÉTECTÉS (UC3)" << std::endl;
    std::cout << "======================================" << std::endl;

    int i = 1;
    for (const auto& lecteur : m_lecteurs) {
        std::cout << "\n[Lecteur " << i++ << "]" << std::endl;
        lecteur.afficher();
        std::cout << "--------------------------------------" << std::endl;
    }
}
