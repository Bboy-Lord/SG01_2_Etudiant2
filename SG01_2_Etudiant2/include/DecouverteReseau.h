#pragma once

#include "ConfigReseau.h"
#include "LecteurPhysiqueDistant.h"
#include <vector>


class DecouverteReseau {
public:
    /**
     * Initialise les sockets d'envoi et de réception.
     * @param config Configuration réseau contenant adresse et ports.
     * @throws std::runtime_error si un socket ne peut pas être créé ou lié.
     */
    explicit DecouverteReseau(const ConfigReseau& config);

    /**
     * Ferme les sockets réseau.
     */
    ~DecouverteReseau();

    /**
     * Lance une découverte complète : envoi multicast + attente réponses.
     * Remplace la liste interne des lecteurs trouvés.
     */
    void lancerDecouverte();

    /**
     * Retourne la liste des lecteurs détectés lors de la dernière découverte.
     * @return Vecteur de LecteurPhysiqueDistant.
     */
    const std::vector<LecteurPhysiqueDistant>& getLecteursTrouves() const;

    /**
     * Affiche la liste des lecteurs détectés sur la sortie standard.
     * Réalise UC3 : visualisation des lecteurs physiques.
     */
    void afficherLecteurs() const;

private:
    /**
     * Envoie le message DISCOVER_SG01 sur le groupe multicast.
     */
    void envoyerRequeteDecouverte();

    /**
     * Attend les réponses UDP unicast des lecteurs pendant le timeout.
     * @param timeoutMs Durée d'attente maximale en millisecondes.
     */
    void attendreReponses(int timeoutMs);

    ConfigReseau                        m_config;
    std::vector<LecteurPhysiqueDistant> m_lecteurs;
    int                                 m_socketEnvoi;
    int                                 m_socketReception;
};
