#include "LecteurPhysiqueLocal.h"
#include "JsonUtil.h"
#include "Constantes.h"

#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <unistd.h>
#include <cstring>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>

LecteurPhysiqueLocal::LecteurPhysiqueLocal()
    : m_socketEcoute(-1),
      m_arreter(0) {
    // [PROVISOIRE V0] Valeurs par défaut non détectées automatiquement
    m_layoutAffichage = "plein_ecran";
    m_nbMaxVideos     = 1;
    m_lecteurVideo    = "VLC"; // À détecter dynamiquement en V1 (which vlc)
    m_resolution      = "N/A"; // Nécessite X11/Wayland en V1
    m_tailleEcranPouces = 0;   // Non détectable automatiquement sans base matérielle
}

LecteurPhysiqueLocal::~LecteurPhysiqueLocal() {
    if (m_socketEcoute >= 0) {
        close(m_socketEcoute);
        m_socketEcoute = -1;
    }
}

void LecteurPhysiqueLocal::arreter() {
    m_arreter = 1;
}

void LecteurPhysiqueLocal::collecterInfosLocales() {
    collecterNom();
    collecterIpEtMac();
    collecterOs();
    collecterCpu();
    collecterMemoire();
    m_typeMachine = "Linux"; // [PROVISOIRE V0] à affiner en V1 (détection RPi, PC, etc.)
}

void LecteurPhysiqueLocal::collecterNom() {
    char hostname[256];
    if (gethostname(hostname, sizeof(hostname)) == 0) {
        m_nom = std::string(hostname);
    } else {
        m_nom = "LecteurInconnu";
    }
}

void LecteurPhysiqueLocal::collecterIpEtMac() {
    ifaddrs* interfaces = nullptr;
    if (getifaddrs(&interfaces) != 0) {
        m_ip  = "0.0.0.0";
        m_mac = "00:00:00:00:00:00";
        return;
    }

    std::string ifaceRetenue;

    for (ifaddrs* it = interfaces; it != nullptr; it = it->ifa_next) {
        if (it->ifa_addr == nullptr) {
            continue;
        }
        std::string nomIface(it->ifa_name);
        if (nomIface == "lo") {
            continue; // Ignorer le loopback
        }

        // Récupérer la première adresse IPv4 non-loopback
        if (it->ifa_addr->sa_family == AF_INET && m_ip.empty()) {
            char ipStr[INET_ADDRSTRLEN];
            auto* addr = reinterpret_cast<sockaddr_in*>(it->ifa_addr);
            inet_ntop(AF_INET, &addr->sin_addr, ipStr, sizeof(ipStr));
            m_ip = std::string(ipStr);
            ifaceRetenue = nomIface;
        }
    }
    freeifaddrs(interfaces);

    // Lire l'adresse MAC depuis /sys/class/net/<iface>/address
    // [PROVISOIRE V0] : essai sur eth0 puis wlan0 si ifaceRetenue n'est pas lisible
    auto lireMac = [](const std::string& iface) -> std::string {
        std::ifstream f("/sys/class/net/" + iface + "/address");
        std::string mac;
        if (f.is_open()) {
            std::getline(f, mac);
        }
        return mac;
    };

    if (!ifaceRetenue.empty()) {
        m_mac = lireMac(ifaceRetenue);
    }
    if (m_mac.empty()) {
        m_mac = lireMac("eth0");
    }
    if (m_mac.empty()) {
        m_mac = lireMac("wlan0");
    }
    if (m_mac.empty()) {
        m_mac = "00:00:00:00:00:00";
    }
    if (m_ip.empty()) {
        m_ip = "0.0.0.0";
    }
}

void LecteurPhysiqueLocal::collecterOs() {
    std::ifstream f("/etc/os-release");
    if (!f.is_open()) {
        m_os = "Linux";
        return;
    }

    std::string ligne;
    while (std::getline(f, ligne)) {
        if (ligne.rfind("PRETTY_NAME=", 0) == 0) {
            m_os = ligne.substr(12);
            // Retirer les guillemets éventuels
            m_os.erase(std::remove(m_os.begin(), m_os.end(), '"'), m_os.end());
            return;
        }
    }
    m_os = "Linux";
}

void LecteurPhysiqueLocal::collecterCpu() {
    std::ifstream f("/proc/cpuinfo");
    if (!f.is_open()) {
        m_processeur = "Inconnu";
        return;
    }

    std::string ligne;
    while (std::getline(f, ligne)) {
        // Architecture x86
        if (ligne.rfind("model name", 0) == 0) {
            size_t pos = ligne.find(':');
            if (pos != std::string::npos) {
                m_processeur = ligne.substr(pos + 2);
            }
            return;
        }
        // Raspberry Pi (ARM) : utilise le champ "Hardware"
        if (ligne.rfind("Hardware", 0) == 0 && m_processeur.empty()) {
            size_t pos = ligne.find(':');
            if (pos != std::string::npos) {
                m_processeur = ligne.substr(pos + 2);
            }
        }
    }

    if (m_processeur.empty()) {
        m_processeur = "Inconnu";
    }
}

void LecteurPhysiqueLocal::collecterMemoire() {
    std::ifstream f("/proc/meminfo");
    if (!f.is_open()) {
        m_memoireMo = 0;
        return;
    }

    std::string ligne;
    while (std::getline(f, ligne)) {
        if (ligne.rfind("MemTotal:", 0) == 0) {
            std::istringstream iss(ligne);
            std::string label, unite;
            long kB = 0;
            iss >> label >> kB >> unite;
            m_memoireMo = static_cast<int>(kB / 1024);
            return;
        }
    }
    m_memoireMo = 0;
}

std::string LecteurPhysiqueLocal::versJson() const {
    // Sérialisation via JsonUtil V1
    std::map<std::string, std::string> champs = {
        {"nom",             m_nom},
        {"ip",              m_ip},
        {"mac",             m_mac},
        {"os",              m_os},
        {"typeMachine",     m_typeMachine},
        {"resolution",      m_resolution},
        {"tailleEcran",     std::to_string(m_tailleEcranPouces)},
        {"processeur",      m_processeur},
        {"memoire",         std::to_string(m_memoireMo)},
        {"lecteurVideo",    m_lecteurVideo},
        {"layoutAffichage", m_layoutAffichage},
        {"nbMaxVideos",     std::to_string(m_nbMaxVideos)}
    };
    return JsonUtil::construire(champs);
}

void LecteurPhysiqueLocal::demarrerEcoute() {
    // Créer le socket UDP d'écoute
    m_socketEcoute = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_socketEcoute < 0) {
        throw std::runtime_error("[LecteurPhysiqueLocal] Impossible de créer le socket d'écoute");
    }

    // Autoriser la réutilisation du port
    int reuse = 1;
    setsockopt(m_socketEcoute, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    // Lier sur le port multicast (INADDR_ANY pour recevoir le trafic multicast)
    sockaddr_in addrBind{};
    addrBind.sin_family      = AF_INET;
    addrBind.sin_port        = htons(PORT_MULTICAST);
    addrBind.sin_addr.s_addr = INADDR_ANY;

    if (bind(m_socketEcoute,
             reinterpret_cast<sockaddr*>(&addrBind),
             sizeof(addrBind)) < 0) {
        close(m_socketEcoute);
        m_socketEcoute = -1;
        throw std::runtime_error(
            "[LecteurPhysiqueLocal] Impossible de lier le socket sur le port " +
            std::to_string(PORT_MULTICAST));
    }

    // Rejoindre le groupe multicast 239.0.0.1
    ip_mreq mreq{};
    inet_pton(AF_INET, ADRESSE_MULTICAST, &mreq.imr_multiaddr);
    mreq.imr_interface.s_addr = INADDR_ANY;

    if (setsockopt(m_socketEcoute, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                   &mreq, sizeof(mreq)) < 0) {
        std::cerr << "[LecteurPhysiqueLocal] Avertissement : impossible de rejoindre "
                  << ADRESSE_MULTICAST << std::endl;
    }

    std::cout << "[LecteurPhysiqueLocal] En écoute sur "
              << ADRESSE_MULTICAST << ":" << PORT_MULTICAST
              << " (Ctrl+C pour arrêter proprement)" << std::endl;

    // Boucle d'écoute principale — sort quand m_arreter == 1
    char buffer[512];
    sockaddr_in addrEmetteur{};
    socklen_t tailleAddr = sizeof(addrEmetteur);

    while (!m_arreter) {
        // select() avec timeout 500 ms pour rester réactif au flag d'arrêt
        fd_set ensemble;
        FD_ZERO(&ensemble);
        FD_SET(m_socketEcoute, &ensemble);
        timeval tv{ 0, 500000 };  // 500 ms

        int pret = select(m_socketEcoute + 1, &ensemble, nullptr, nullptr, &tv);
        if (pret < 0) {
            if (m_arreter) break;
            std::cerr << "[LecteurPhysiqueLocal] Erreur select()." << std::endl;
            break;
        }
        if (pret == 0) {
            continue; // Timeout : revérifier m_arreter
        }

        int nbOctets = recvfrom(m_socketEcoute,
                                buffer, sizeof(buffer) - 1, 0,
                                reinterpret_cast<sockaddr*>(&addrEmetteur),
                                &tailleAddr);
        if (nbOctets <= 0) {
            continue;
        }

        buffer[nbOctets] = '\0';
        std::string message(buffer);

        if (message == MSG_DECOUVERTE) {
            char ipMaster[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &addrEmetteur.sin_addr, ipMaster, sizeof(ipMaster));
            std::cout << "[LecteurPhysiqueLocal] Découverte reçue depuis " << ipMaster << std::endl;

            // Répondre en unicast au Master sur le port de réponse
            std::string json = versJson();

            sockaddr_in addrReponse{};
            addrReponse.sin_family = AF_INET;
            addrReponse.sin_port   = htons(PORT_REPONSE);
            addrReponse.sin_addr   = addrEmetteur.sin_addr;

            int socketReponse = socket(AF_INET, SOCK_DGRAM, 0);
            if (socketReponse >= 0) {
                sendto(socketReponse, json.c_str(), json.size(), 0,
                       reinterpret_cast<sockaddr*>(&addrReponse),
                       sizeof(addrReponse));
                close(socketReponse);
                std::cout << "[LecteurPhysiqueLocal] Réponse JSON envoyée à "
                          << ipMaster << ":" << PORT_REPONSE << std::endl;
            } else {
                std::cerr << "[LecteurPhysiqueLocal] Impossible de créer le socket de réponse." << std::endl;
            }
        }
    }

    // Quitter proprement le groupe multicast avant de fermer le socket
    setsockopt(m_socketEcoute, IPPROTO_IP, IP_DROP_MEMBERSHIP, &mreq, sizeof(mreq));
    close(m_socketEcoute);
    m_socketEcoute = -1;
    std::cout << "[LecteurPhysiqueLocal] Arrêt propre — groupe multicast quitté." << std::endl;
}
