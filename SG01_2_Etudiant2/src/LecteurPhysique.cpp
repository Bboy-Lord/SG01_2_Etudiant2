#include "LecteurPhysique.h"

LecteurPhysique::LecteurPhysique()
    : m_tailleEcranPouces(0),
      m_memoireMo(0),
      m_nbMaxVideos(1) {
}

// --- Getters ---

const std::string& LecteurPhysique::getNom() const {
    return m_nom;
}

const std::string& LecteurPhysique::getIp() const {
    return m_ip;
}

const std::string& LecteurPhysique::getMac() const {
    return m_mac;
}

const std::string& LecteurPhysique::getOs() const {
    return m_os;
}

const std::string& LecteurPhysique::getTypeMachine() const {
    return m_typeMachine;
}

const std::string& LecteurPhysique::getResolution() const {
    return m_resolution;
}

int LecteurPhysique::getTailleEcranPouces() const {
    return m_tailleEcranPouces;
}

const std::string& LecteurPhysique::getProcesseur() const {
    return m_processeur;
}

int LecteurPhysique::getMemoireMo() const {
    return m_memoireMo;
}

const std::string& LecteurPhysique::getLecteurVideo() const {
    return m_lecteurVideo;
}

const std::string& LecteurPhysique::getLayoutAffichage() const {
    return m_layoutAffichage;
}

int LecteurPhysique::getNbMaxVideos() const {
    return m_nbMaxVideos;
}

// --- Setters ---

void LecteurPhysique::setNom(const std::string& nom) {
    m_nom = nom;
}

void LecteurPhysique::setIp(const std::string& ip) {
    m_ip = ip;
}

void LecteurPhysique::setMac(const std::string& mac) {
    m_mac = mac;
}

void LecteurPhysique::setOs(const std::string& os) {
    m_os = os;
}

void LecteurPhysique::setTypeMachine(const std::string& typeMachine) {
    m_typeMachine = typeMachine;
}

void LecteurPhysique::setResolution(const std::string& resolution) {
    m_resolution = resolution;
}

void LecteurPhysique::setTailleEcranPouces(int tailleEcranPouces) {
    m_tailleEcranPouces = tailleEcranPouces;
}

void LecteurPhysique::setProcesseur(const std::string& processeur) {
    m_processeur = processeur;
}

void LecteurPhysique::setMemoireMo(int memoireMo) {
    m_memoireMo = memoireMo;
}

void LecteurPhysique::setLecteurVideo(const std::string& lecteurVideo) {
    m_lecteurVideo = lecteurVideo;
}

void LecteurPhysique::setLayoutAffichage(const std::string& layoutAffichage) {
    m_layoutAffichage = layoutAffichage;
}

void LecteurPhysique::setNbMaxVideos(int nbMaxVideos) {
    m_nbMaxVideos = nbMaxVideos;
}
