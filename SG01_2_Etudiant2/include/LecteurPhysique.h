#pragma once

#include <string>

/**
 * Classe de base représentant un lecteur physique du système SG01.2.
 * Contient toutes les caractéristiques communes à un lecteur,
 * qu'il soit local (LecteurPhysiqueLocal) ou distant (LecteurPhysiqueDistant).
 * Alignée sur les diagrammes UML du projet.
 */
class LecteurPhysique {
public:
    LecteurPhysique();
    virtual ~LecteurPhysique() = default;

    // --- Getters ---

    /** @return Nom d'hôte du lecteur. */
    const std::string& getNom() const;

    /** @return Adresse IP du lecteur. */
    const std::string& getIp() const;

    /** @return Adresse MAC du lecteur. */
    const std::string& getMac() const;

    /** @return Système d'exploitation (ex: "Debian 12"). */
    const std::string& getOs() const;

    /** @return Type de machine (ex: "RaspberryPi4", "PC"). */
    const std::string& getTypeMachine() const;

    /** @return Résolution d'écran (ex: "1920x1080"). */
    const std::string& getResolution() const;

    /** @return Taille de l'écran en pouces (0 si inconnue). */
    int getTailleEcranPouces() const;

    /** @return Modèle du processeur. */
    const std::string& getProcesseur() const;

    /** @return Mémoire vive totale en Mo. */
    int getMemoireMo() const;

    /** @return Lecteur vidéo installé (ex: "VLC"). */
    const std::string& getLecteurVideo() const;

    /** @return Layout d'affichage (ex: "plein_ecran"). */
    const std::string& getLayoutAffichage() const;

    /** @return Nombre maximum de vidéos simultanées. */
    int getNbMaxVideos() const;

    // --- Setters ---

    void setNom(const std::string& nom);
    void setIp(const std::string& ip);
    void setMac(const std::string& mac);
    void setOs(const std::string& os);
    void setTypeMachine(const std::string& typeMachine);
    void setResolution(const std::string& resolution);
    void setTailleEcranPouces(int tailleEcranPouces);
    void setProcesseur(const std::string& processeur);
    void setMemoireMo(int memoireMo);
    void setLecteurVideo(const std::string& lecteurVideo);
    void setLayoutAffichage(const std::string& layoutAffichage);
    void setNbMaxVideos(int nbMaxVideos);

protected:
    std::string m_nom;
    std::string m_ip;
    std::string m_mac;
    std::string m_os;
    std::string m_typeMachine;
    std::string m_resolution;
    int         m_tailleEcranPouces;
    std::string m_processeur;
    int         m_memoireMo;
    std::string m_lecteurVideo;
    std::string m_layoutAffichage;
    int         m_nbMaxVideos;
};
