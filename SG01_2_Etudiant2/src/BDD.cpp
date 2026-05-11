#include "BDD.h"

#include <iostream>
#include <stdexcept>

BDD::BDD(const std::string& cheminFichier)
    : m_cheminFichier(cheminFichier),
      m_db(nullptr) {
}

BDD::~BDD() {
    if (m_db != nullptr) {
        sqlite3_close(m_db);
        m_db = nullptr;
    }
}

bool BDD::initialiser() {
    int rc = sqlite3_open(m_cheminFichier.c_str(), &m_db);
    if (rc != SQLITE_OK) {
        logErreur("Impossible d'ouvrir la base : " + std::string(sqlite3_errmsg(m_db)));
        sqlite3_close(m_db);
        m_db = nullptr;
        return false;
    }

    // Activer les clés étrangères (désactivées par défaut dans SQLite)
    sqlite3_exec(m_db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);

    return creerTables();
}

bool BDD::creerTables() {
    // Schéma UC5 : configuration réseau + lecteurs physiques associés
    const char* sql = R"SQL(
        CREATE TABLE IF NOT EXISTS config_reseau (
            id                INTEGER PRIMARY KEY AUTOINCREMENT,
            nom               TEXT    NOT NULL UNIQUE,
            adresse_multicast TEXT    NOT NULL,
            port_multicast    INTEGER NOT NULL,
            port_reponse      INTEGER NOT NULL,
            date_creation     DATETIME DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS lecteur_physique (
            id               INTEGER PRIMARY KEY AUTOINCREMENT,
            config_id        INTEGER NOT NULL,
            nom              TEXT,
            ip               TEXT,
            mac              TEXT,
            os               TEXT,
            type_machine     TEXT,
            resolution       TEXT,
            taille_ecran     INTEGER DEFAULT 0,
            processeur       TEXT,
            memoire          INTEGER DEFAULT 0,
            lecteur_video    TEXT,
            layout_affichage TEXT,
            nb_max_videos    INTEGER DEFAULT 1,
            FOREIGN KEY (config_id) REFERENCES config_reseau(id)
        );
    )SQL";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(m_db, sql, nullptr, nullptr, &errMsg);

    if (rc != SQLITE_OK) {
        logErreur("Erreur création des tables : " + std::string(errMsg));
        sqlite3_free(errMsg);
        return false;
    }

    return true;
}

int BDD::enregistrerConfigReseau(const ConfigReseau& config) {
    // Insérer si le nom n'existe pas déjà (ON CONFLICT IGNORE)
    const char* sqlInsert =
        "INSERT OR IGNORE INTO config_reseau "
        "(nom, adresse_multicast, port_multicast, port_reponse) "
        "VALUES (?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, sqlInsert, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, config.getNom().c_str(),              -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, config.getAdresseMulticast().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt,  3, config.getPortMulticast());
    sqlite3_bind_int(stmt,  4, config.getPortReponse());
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    // Récupérer l'ID (qu'il ait été inséré ou existait déjà)
    const char* sqlSelect = "SELECT id FROM config_reseau WHERE nom = ?;";
    sqlite3_prepare_v2(m_db, sqlSelect, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, config.getNom().c_str(), -1, SQLITE_STATIC);

    int id = -1;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        id = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);

    if (id < 0) {
        logErreur("Impossible de retrouver l'ID de la configuration '" + config.getNom() + "'");
    }

    return id;
}

bool BDD::enregistrerLecteur(int configId, const LecteurPhysiqueDistant& lecteur) {
    // [PROVISOIRE V0] On utilise INSERT OR REPLACE pour la simplicité.
    // En V1 : gérer proprement les doublons par (config_id, ip).
    const char* sql = R"SQL(
        INSERT INTO lecteur_physique
            (config_id, nom, ip, mac, os, type_machine, resolution,
             taille_ecran, processeur, memoire, lecteur_video,
             layout_affichage, nb_max_videos)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        ON CONFLICT(ip) DO UPDATE SET
            config_id        = excluded.config_id,
            nom              = excluded.nom,
            mac              = excluded.mac,
            os               = excluded.os,
            type_machine     = excluded.type_machine,
            resolution       = excluded.resolution,
            taille_ecran     = excluded.taille_ecran,
            processeur       = excluded.processeur,
            memoire          = excluded.memoire,
            lecteur_video    = excluded.lecteur_video,
            layout_affichage = excluded.layout_affichage,
            nb_max_videos    = excluded.nb_max_videos;
    )SQL";

    // Créer d'abord un index UNIQUE sur ip si absent (migration douce)
    sqlite3_exec(m_db,
        "CREATE UNIQUE INDEX IF NOT EXISTS idx_lecteur_ip ON lecteur_physique(ip);",
        nullptr, nullptr, nullptr);

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        logErreur("Erreur préparation INSERT lecteur : " + std::string(sqlite3_errmsg(m_db)));
        return false;
    }

    sqlite3_bind_int(stmt,  1, configId);
    sqlite3_bind_text(stmt, 2, lecteur.getNom().c_str(),             -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, lecteur.getIp().c_str(),              -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, lecteur.getMac().c_str(),             -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, lecteur.getOs().c_str(),              -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, lecteur.getTypeMachine().c_str(),     -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, lecteur.getResolution().c_str(),      -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt,  8, lecteur.getTailleEcranPouces());
    sqlite3_bind_text(stmt, 9, lecteur.getProcesseur().c_str(),      -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 10, lecteur.getMemoireMo());
    sqlite3_bind_text(stmt,11, lecteur.getLecteurVideo().c_str(),    -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt,12, lecteur.getLayoutAffichage().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 13, lecteur.getNbMaxVideos());

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        logErreur("Erreur INSERT lecteur '" + lecteur.getNom() + "' : " +
                  std::string(sqlite3_errmsg(m_db)));
        return false;
    }

    return true;
}

std::vector<LecteurPhysiqueDistant> BDD::chargerLecteurs(int configId) const {
    std::vector<LecteurPhysiqueDistant> lecteurs;

    const char* sql = R"SQL(
        SELECT nom, ip, mac, os, type_machine, resolution, taille_ecran,
               processeur, memoire, lecteur_video, layout_affichage, nb_max_videos
        FROM lecteur_physique
        WHERE config_id = ?;
    )SQL";

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);
    sqlite3_bind_int(stmt, 1, configId);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        LecteurPhysiqueDistant l;

        auto texte = [&](int col) -> std::string {
            const char* t = reinterpret_cast<const char*>(sqlite3_column_text(stmt, col));
            return t ? std::string(t) : "";
        };

        l.setNom(texte(0));
        l.setIp(texte(1));
        l.setMac(texte(2));
        l.setOs(texte(3));
        l.setTypeMachine(texte(4));
        l.setResolution(texte(5));
        l.setTailleEcranPouces(sqlite3_column_int(stmt, 6));
        l.setProcesseur(texte(7));
        l.setMemoireMo(sqlite3_column_int(stmt, 8));
        l.setLecteurVideo(texte(9));
        l.setLayoutAffichage(texte(10));
        l.setNbMaxVideos(sqlite3_column_int(stmt, 11));

        lecteurs.push_back(l);
    }

    sqlite3_finalize(stmt);
    return lecteurs;
}

ConfigReseau BDD::chargerConfigReseau(const std::string& nom) const {
    ConfigReseau config;

    const char* sql =
        "SELECT nom, adresse_multicast, port_multicast, port_reponse "
        "FROM config_reseau WHERE nom = ? LIMIT 1;";

    sqlite3_stmt* stmt = nullptr;
    sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, nom.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        auto texte = [&](int col) -> std::string {
            const char* t = reinterpret_cast<const char*>(sqlite3_column_text(stmt, col));
            return t ? std::string(t) : "";
        };
        config.setNom(texte(0));
        config.setAdresseMulticast(texte(1));
        config.setPortMulticast(sqlite3_column_int(stmt, 2));
        config.setPortReponse(sqlite3_column_int(stmt, 3));
    }

    sqlite3_finalize(stmt);
    return config;
}

void BDD::logErreur(const std::string& msg) const {
    std::cerr << "[BDD] " << msg << std::endl;
}
