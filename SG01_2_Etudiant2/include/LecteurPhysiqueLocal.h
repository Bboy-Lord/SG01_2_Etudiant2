#pragma once

#include "LecteurPhysique.h"
#include <string>
#include <csignal>   // std::sig_atomic_t

/**
 * Représente un lecteur physique réel, exécuté sur la machine locale.
 * Hérite de LecteurPhysique.
 * Responsabilités :
 *   - Collecter automatiquement les infos système locales (CPU, RAM, OS, IP...)
 *   - Écouter les requêtes de découverte multicast UDP
 *   - Répondre en unicast au Master avec ses caractéristiques en JSON
 */
class LecteurPhysiqueLocal : public LecteurPhysique {
public:
    LecteurPhysiqueLocal();
    ~LecteurPhysiqueLocal();

    /**
     * Collecte automatiquement les informations système de la machine locale.
     * Remplit les attributs hérités de LecteurPhysique.
     * [PROVISOIRE V0] : résolution et taille écran non détectées automatiquement.
     */
    void collecterInfosLocales();

    /**
     * Démarre la boucle d'écoute multicast UDP (bloquante jusqu'à arreter()).
     * Rejoint le groupe 239.0.0.1 sur le port 5000.
     * Répond à chaque requête DISCOVER_SG01 en JSON unicast.
     * Quitte proprement (IP_DROP_MEMBERSHIP) quand m_arreter est vrai.
     * @throws std::runtime_error si le socket ne peut pas être créé/lié.
     */
    void demarrerEcoute();

    /**
     * Demande l'arrêt propre de la boucle d'écoute.
     * Thread-safe (flag atomique). Appelé depuis un handler SIGINT/SIGTERM.
     */
    void arreter();

    /**
     * Sérialise les caractéristiques du lecteur en JSON.
     * @return Chaîne JSON représentant ce lecteur.
     */
    std::string versJson() const;

private:
    /**
     * Collecte le nom d'hôte via gethostname().
     */
    void collecterNom();

    /**
     * Collecte l'adresse IP et MAC de la première interface non-loopback.
     * [PROVISOIRE V0] : lit eth0 puis wlan0 pour la MAC.
     */
    void collecterIpEtMac();

    /**
     * Lit /etc/os-release pour obtenir le nom du système.
     */
    void collecterOs();

    /**
     * Lit /proc/cpuinfo pour obtenir le modèle du processeur.
     */
    void collecterCpu();

    /**
     * Lit /proc/meminfo pour obtenir la mémoire totale en Mo.
     */
    void collecterMemoire();

    int                        m_socketEcoute;
    volatile std::sig_atomic_t m_arreter;   // flag d'arrêt (SIGINT/SIGTERM)
};
