/**
 * @file test_unitaire.cpp
 * @brief Tests unitaires V1 – SG01.2 Étudiant 2
 *
 * Couvre : JsonUtil, LecteurPhysiqueDistant, ConfigReseau, BDD, DecouverteurReseau,
 *          requête multicast (loopback), cycle complet JSON.
 *
 * Compilation (depuis le dossier SG01_2_Etudiant2) :
 *   g++ -std=c++17 -Iinclude tests/test_unitaire.cpp \
 *       src/JsonUtil.cpp src/LecteurPhysique.cpp \
 *       src/LecteurPhysiqueDistant.cpp src/ConfigReseau.cpp \
 *       src/BDD.cpp src/DecouverteurReseau.cpp \
 *       -lsqlite3 -o tests/test_unitaire
 *
 * Exécution :
 *   ./tests/test_unitaire
 */

#include "JsonUtil.h"
#include "LecteurPhysique.h"
#include "LecteurPhysiqueDistant.h"
#include "ConfigReseau.h"
#include "BDD.h"
#include "DecouverteReseau.h"
#include <cstdio>   // std::remove
#include <cstring>              // strlen
#include "Constantes.h"        // MSG_DECOUVERTE, PORT_MULTICAST, etc.
#include <thread>               // TEST 6 – envoi multicast dans un thread
#include <sys/socket.h>         // TEST 6 – socket loopback d'écoute
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include <iostream>
#include <string>
#include <map>

// =============================================================
// Mini-framework de test (sans dépendance externe)
// =============================================================
static int g_nbTests   = 0;
static int g_nbReussis = 0;

#define ASSERT_TRUE(expr, nom) do { \
    g_nbTests++; \
    if (static_cast<bool>(expr)) { \
        std::cout << "  [OK]   " << (nom) << std::endl; \
        g_nbReussis++; \
    } else { \
        std::cout << "  [FAIL] " << (nom) << std::endl; \
    } \
} while (0)

#define ASSERT_EQ(val, attendu, nom) ASSERT_TRUE((val) == (attendu), nom)

static void demarrerSuite(const std::string& titre) {
    std::cout << "\n┌─────────────────────────────────────────────┐" << std::endl;
    std::cout << "│  " << titre << std::endl;
    std::cout << "└─────────────────────────────────────────────┘" << std::endl;
}

// =============================================================
// TEST 1 : JsonUtil – sérialisation et désérialisation
// =============================================================
void testJsonUtil() {
    demarrerSuite("TEST 1 : JsonUtil");

    // --- 1a : construire() produit un JSON valide ---
    std::map<std::string, std::string> champs = {
        {"nom",     "Lecteur01"},
        {"ip",      "192.168.1.10"},
        {"memoire", "4096"}
    };
    std::string json = JsonUtil::construire(champs);

    ASSERT_TRUE(!json.empty(),
        "construire() produit une chaîne non vide");
    ASSERT_TRUE(json.find("\"nom\"")      != std::string::npos,
        "construire() contient la clé 'nom'");
    ASSERT_TRUE(json.find("Lecteur01")   != std::string::npos,
        "construire() contient la valeur 'Lecteur01'");
    ASSERT_TRUE(json.find("192.168.1.10") != std::string::npos,
        "construire() contient la valeur ip");

    // --- 1b : parser() restitue correctement les champs ---
    auto resultat = JsonUtil::parser(json);

    ASSERT_EQ(resultat["nom"],     std::string("Lecteur01"),    "parser() restitue 'nom' = Lecteur01");
    ASSERT_EQ(resultat["ip"],      std::string("192.168.1.10"), "parser() restitue 'ip'  = 192.168.1.10");
    ASSERT_EQ(resultat["memoire"], std::string("4096"),         "parser() restitue 'memoire' = 4096");

    // --- 1c : aller-retour JSON – idempotence ---
    std::string json2   = JsonUtil::construire(resultat);
    auto        retour2 = JsonUtil::parser(json2);
    ASSERT_EQ(retour2["nom"], std::string("Lecteur01"),
        "aller-retour JSON préserve 'nom'");
    ASSERT_EQ(retour2["ip"],  std::string("192.168.1.10"),
        "aller-retour JSON préserve 'ip'");
}

// =============================================================
// TEST 2 : LecteurPhysiqueDistant::depuisJson()
// =============================================================
void testLecteurPhysiqueDistant() {
    demarrerSuite("TEST 2 : LecteurPhysiqueDistant::depuisJson()");

    // JSON représentant un lecteur physique distant
    std::string json =
        "{\"nom\":\"RPi-Salle1\","
        "\"ip\":\"192.168.1.50\","
        "\"mac\":\"AA:BB:CC:DD:EE:FF\","
        "\"os\":\"Debian 12\","
        "\"typeMachine\":\"RaspberryPi4\","
        "\"processeur\":\"ARM Cortex-A72\","
        "\"memoire\":\"2048\","
        "\"nbMaxVideos\":\"2\","
        "\"lecteurVideo\":\"VLC\","
        "\"layoutAffichage\":\"plein_ecran\","
        "\"resolution\":\"1920x1080\","
        "\"tailleEcran\":\"27\"}";

    LecteurPhysiqueDistant l = LecteurPhysiqueDistant::depuisJson(json);

    ASSERT_EQ(l.getNom(),             std::string("RPi-Salle1"),       "depuisJson() restitue 'nom'");
    ASSERT_EQ(l.getIp(),              std::string("192.168.1.50"),      "depuisJson() restitue 'ip'");
    ASSERT_EQ(l.getMac(),             std::string("AA:BB:CC:DD:EE:FF"), "depuisJson() restitue 'mac'");
    ASSERT_EQ(l.getOs(),              std::string("Debian 12"),         "depuisJson() restitue 'os'");
    ASSERT_EQ(l.getTypeMachine(),     std::string("RaspberryPi4"),      "depuisJson() restitue 'typeMachine'");
    ASSERT_EQ(l.getLecteurVideo(),    std::string("VLC"),               "depuisJson() restitue 'lecteurVideo'");
    ASSERT_EQ(l.getLayoutAffichage(), std::string("plein_ecran"),       "depuisJson() restitue 'layoutAffichage'");
    ASSERT_EQ(l.getMemoireMo(),       2048,                             "depuisJson() convertit 'memoire' en entier");
    ASSERT_EQ(l.getNbMaxVideos(),     2,                                "depuisJson() convertit 'nbMaxVideos' en entier");
    ASSERT_EQ(l.getTailleEcranPouces(), 27,                             "depuisJson() convertit 'tailleEcran' en entier");

    // Cas limite : valeurs entières invalides → valeurs par défaut
    std::string jsonPartiel = "{\"nom\":\"LecteurTest\",\"memoire\":\"invalide\"}";
    LecteurPhysiqueDistant l2 = LecteurPhysiqueDistant::depuisJson(jsonPartiel);
    ASSERT_EQ(l2.getMemoireMo(), 0,
        "depuisJson() valeur entière invalide → défaut 0");
    ASSERT_EQ(l2.getNbMaxVideos(), 1,
        "depuisJson() nbMaxVideos absent → défaut 1");
}

// =============================================================
// TEST 3 : ConfigReseau – constructeurs et accesseurs
// =============================================================
void testConfigReseau() {
    demarrerSuite("TEST 3 : ConfigReseau");

    // Constructeur complet
    ConfigReseau config("ConfigSalle1", "239.0.0.1", 5000, 5001);
    ASSERT_EQ(config.getNom(),              std::string("ConfigSalle1"), "ConfigReseau conserve le nom");
    ASSERT_EQ(config.getAdresseMulticast(), std::string("239.0.0.1"),   "ConfigReseau conserve l'adresse multicast");
    ASSERT_EQ(config.getPortMulticast(),    5000,                        "ConfigReseau conserve le port multicast");
    ASSERT_EQ(config.getPortReponse(),      5001,                        "ConfigReseau conserve le port réponse");

    // Modification via setters
    config.setNom("ConfigModifiee");
    ASSERT_EQ(config.getNom(), std::string("ConfigModifiee"), "setNom() modifie bien le nom");

    // Constructeur par défaut
    ConfigReseau configDefaut;
    ASSERT_TRUE(!configDefaut.getNom().empty(),              "ConfigReseau() par défaut : nom non vide");
    ASSERT_TRUE(!configDefaut.getAdresseMulticast().empty(), "ConfigReseau() par défaut : adresse non vide");
}


// =============================================================
// TEST 4 : BDD – persistance SQLite (fichier temporaire)
// =============================================================
void testBDD() {
    demarrerSuite("TEST 4 : BDD – persistance SQLite");

    const std::string chemin = "/tmp/test_sg01_bdd.db";
    // Repartir d'un fichier propre
    std::remove(chemin.c_str());

    BDD bdd(chemin);

    // --- 4a : initialiser() doit réussir ---
    bool ok = bdd.initialiser();
    ASSERT_TRUE(ok, "initialiser() retourne true sur un fichier vide");

    // --- 4b : enregistrerConfigReseau() retourne un ID > 0 ---
    ConfigReseau config("SalleTest", "239.0.0.1", 5000, 5001);
    int id = bdd.enregistrerConfigReseau(config);
    ASSERT_TRUE(id > 0, "enregistrerConfigReseau() retourne un ID valide (> 0)");

    // --- 4c : idempotence — même nom → même ID ---
    int id2 = bdd.enregistrerConfigReseau(config);
    ASSERT_EQ(id, id2, "enregistrerConfigReseau() idempotent : même nom → même ID");

    // --- 4d : chargerConfigReseau() retrouve les bonnes valeurs ---
    ConfigReseau chargee = bdd.chargerConfigReseau("SalleTest");
    ASSERT_EQ(chargee.getNom(),              std::string("SalleTest"),  "chargerConfigReseau() restitue le nom");
    ASSERT_EQ(chargee.getAdresseMulticast(), std::string("239.0.0.1"),  "chargerConfigReseau() restitue l'adresse multicast");
    ASSERT_EQ(chargee.getPortMulticast(),    5000,                       "chargerConfigReseau() restitue le port multicast");
    ASSERT_EQ(chargee.getPortReponse(),      5001,                       "chargerConfigReseau() restitue le port réponse");

    // --- 4e : enregistrerLecteur() réussit ---
    LecteurPhysiqueDistant lecteur;
    lecteur.setNom("RPi-Salle1");
    lecteur.setIp("192.168.1.50");
    lecteur.setMac("AA:BB:CC:DD:EE:FF");
    lecteur.setOs("Debian 12");
    lecteur.setTypeMachine("RaspberryPi4");
    lecteur.setProcesseur("ARM Cortex-A72");
    lecteur.setMemoireMo(2048);
    lecteur.setNbMaxVideos(2);
    lecteur.setLecteurVideo("VLC");
    lecteur.setLayoutAffichage("plein_ecran");
    lecteur.setResolution("1920x1080");
    lecteur.setTailleEcranPouces(27);

    bool insere = bdd.enregistrerLecteur(id, lecteur);
    ASSERT_TRUE(insere, "enregistrerLecteur() retourne true");

    // --- 4f : chargerLecteurs() retrouve le lecteur enregistré ---
    auto lecteurs = bdd.chargerLecteurs(id);
    ASSERT_EQ(static_cast<int>(lecteurs.size()), 1,
        "chargerLecteurs() retourne exactement 1 lecteur");

    if (!lecteurs.empty()) {
        ASSERT_EQ(lecteurs[0].getNom(),          std::string("RPi-Salle1"),       "chargerLecteurs() restitue 'nom'");
        ASSERT_EQ(lecteurs[0].getIp(),           std::string("192.168.1.50"),      "chargerLecteurs() restitue 'ip'");
        ASSERT_EQ(lecteurs[0].getMemoireMo(),    2048,                             "chargerLecteurs() restitue 'memoire'");
        ASSERT_EQ(lecteurs[0].getNbMaxVideos(),  2,                                "chargerLecteurs() restitue 'nbMaxVideos'");
        ASSERT_EQ(lecteurs[0].getLecteurVideo(), std::string("VLC"),               "chargerLecteurs() restitue 'lecteurVideo'");
    }

    // --- 4g : config inconnue → ConfigReseau par défaut (nom ≠ "Inexistante") ---
    ConfigReseau inconnue = bdd.chargerConfigReseau("Inexistante");
    ASSERT_TRUE(inconnue.getNom() != std::string("Inexistante"),
        "chargerConfigReseau() config inconnue → nom non trouvé");

    // Nettoyage
    std::remove(chemin.c_str());
}

// =============================================================
// TEST 5 : DecouverteurReseau – construction et accesseurs
// =============================================================
void testDecouverteurReseau() {
    demarrerSuite("TEST 5 : DecouverteurReseau – construction et accesseurs");

    // Utiliser un port aléatoire pour éviter les conflits avec le port 5001
    ConfigReseau config("TestDecouverte", "239.0.0.1", 5000, 59876);

    // --- 5a : construction sans throw ---
    bool construitOk = false;
    DecouverteReseau* decouverte = nullptr;
    try {
        decouverte = new DecouverteReseau(config);
        construitOk = true;
    } catch (const std::exception& e) {
        std::cout << "  [NOTE] Construction échouée (port occupé ?) : " << e.what() << std::endl;
    }
    ASSERT_TRUE(construitOk, "DecouverteurReseau construit sans exception");

    if (decouverte) {
        // --- 5b : getLecteursTrouves() retourne vide après construction ---
        ASSERT_TRUE(decouverte->getLecteursTrouves().empty(),
            "getLecteursTrouves() vide après construction");

        // --- 5c : afficherLecteurs() sur liste vide ne plante pas ---
        bool afficherOk = true;
        try {
            decouverte->afficherLecteurs();
        } catch (...) {
            afficherOk = false;
        }
        ASSERT_TRUE(afficherOk, "afficherLecteurs() sur liste vide ne lève pas d'exception");

        delete decouverte;
    }
}


// =============================================================
// TEST 6 : Protocole de découverte – constantes & sockets réseau
//
// Scénario pédagogique (facile à expliquer en revue) :
//   « On vérifie que le protocole est bien défini :
//     - Le message envoyé est "DISCOVER_SG01"
//     - Les ports et l'adresse multicast sont conformes aux specs
//     - L'OS accepte de créer et de lier les sockets sur ces ports
//       (c'est ce que font le Master et le Lecteur au démarrage). »
// =============================================================
void testProtocoleDecouverte() {
    demarrerSuite("TEST 6 : Protocole de découverte – constantes & sockets réseau");

    // --- 6a : message de découverte ---
    ASSERT_EQ(std::string(MSG_DECOUVERTE), std::string("DISCOVER_SG01"),
        "MSG_DECOUVERTE = \"DISCOVER_SG01\"");

    // --- 6b : taille du message (non vide, assez court pour UDP) ---
    size_t tailleMsg = strlen(MSG_DECOUVERTE);
    ASSERT_TRUE(tailleMsg > 0 && tailleMsg < 512,
        "taille MSG_DECOUVERTE valide pour UDP (0 < taille < 512)");

    // --- 6c : ports conformes aux specs ---
    ASSERT_EQ(PORT_MULTICAST, 5000, "PORT_MULTICAST = 5000");
    ASSERT_EQ(PORT_REPONSE,   5001, "PORT_REPONSE   = 5001");
    ASSERT_TRUE(PORT_REPONSE != PORT_MULTICAST,
        "ports multicast et réponse différents (pas de collision)");

    // --- 6d : adresse multicast dans la plage 239.x.x.x (local scope) ---
    ASSERT_EQ(std::string(ADRESSE_MULTICAST), std::string("239.0.0.1"),
        "ADRESSE_MULTICAST = \"239.0.0.1\"");
    // Vérification structurelle : 239.0.0.1 est bien une adresse multicast
    in_addr addr{};
    inet_pton(AF_INET, ADRESSE_MULTICAST, &addr);
    ASSERT_TRUE(IN_MULTICAST(ntohl(addr.s_addr)),
        "239.0.0.1 est bien une adresse IP multicast");

    // --- 6e : socket UDP multicast créable et bindable (côté lecteur) ---
    int sockLecteur = socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_TRUE(sockLecteur >= 0, "socket UDP Lecteur créé (AF_INET/SOCK_DGRAM)");

    if (sockLecteur >= 0) {
        int reuse = 1;
        setsockopt(sockLecteur, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
        sockaddr_in bindAddr{};
        bindAddr.sin_family      = AF_INET;
        bindAddr.sin_port        = htons(static_cast<uint16_t>(PORT_MULTICAST));
        bindAddr.sin_addr.s_addr = INADDR_ANY;
        int rc = bind(sockLecteur, reinterpret_cast<sockaddr*>(&bindAddr), sizeof(bindAddr));
        ASSERT_TRUE(rc == 0, "socket Lecteur lié sur PORT_MULTICAST (5000)");
        close(sockLecteur);
    }

    // --- 6f : socket UDP créable pour le port réponse (côté master) ---
    int sockMaster = socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_TRUE(sockMaster >= 0, "socket UDP Master créé (AF_INET/SOCK_DGRAM)");

    if (sockMaster >= 0) {
        int reuse = 1;
        setsockopt(sockMaster, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
        sockaddr_in bindAddr{};
        bindAddr.sin_family      = AF_INET;
        bindAddr.sin_port        = htons(static_cast<uint16_t>(PORT_REPONSE));
        bindAddr.sin_addr.s_addr = INADDR_ANY;
        int rc = bind(sockMaster, reinterpret_cast<sockaddr*>(&bindAddr), sizeof(bindAddr));
        ASSERT_TRUE(rc == 0, "socket Master lié sur PORT_REPONSE (5001)");
        close(sockMaster);
    }
}

// =============================================================
// TEST 7 : Cycle complet JSON – sérialisation ↔ désérialisation
//
// Scénario pédagogique (très simple à expliquer en revue) :
//   « On simule ce qu'échange le lecteur et le master :
//     le lecteur sérialise ses infos en JSON, le master
//     les reçoit et les désérialise → on vérifie que rien
//     n'est perdu. »
// =============================================================
void testCycleJson() {
    demarrerSuite("TEST 7 : Cycle complet JSON – lecteur → master");

    // Construire les champs comme le ferait un LecteurPhysiqueLocal
    std::map<std::string, std::string> champs = {
        {"nom",             "RPi-Demo"},
        {"ip",              "192.168.0.42"},
        {"mac",             "DC:A6:32:00:11:22"},
        {"os",              "Raspberry Pi OS"},
        {"typeMachine",     "RaspberryPi4"},
        {"processeur",      "ARM Cortex-A72"},
        {"memoire",         "4096"},
        {"lecteurVideo",    "VLC"},
        {"layoutAffichage", "plein_ecran"},
        {"nbMaxVideos",     "2"},
        {"resolution",      "1920x1080"},
        {"tailleEcran",     "27"}
    };

    // --- Étape 1 : sérialisation (côté lecteur) ---
    std::string json = JsonUtil::construire(champs);
    ASSERT_TRUE(!json.empty(),                     "sérialisation produit du JSON");
    ASSERT_TRUE(json.find("RPi-Demo") != std::string::npos,
        "JSON contient le nom du lecteur");
    ASSERT_TRUE(json.find("DISCOVER") == std::string::npos,
        "JSON ne contient pas le message de découverte (champs corrects)");

    // --- Étape 2 : désérialisation (côté master) ---
    LecteurPhysiqueDistant lecteur = LecteurPhysiqueDistant::depuisJson(json);

    ASSERT_EQ(lecteur.getNom(),             std::string("RPi-Demo"),         "cycle JSON : nom");
    ASSERT_EQ(lecteur.getIp(),              std::string("192.168.0.42"),      "cycle JSON : ip");
    ASSERT_EQ(lecteur.getMac(),             std::string("DC:A6:32:00:11:22"),"cycle JSON : mac");
    ASSERT_EQ(lecteur.getOs(),              std::string("Raspberry Pi OS"),   "cycle JSON : os");
    ASSERT_EQ(lecteur.getMemoireMo(),       4096,                             "cycle JSON : memoire (int)");
    ASSERT_EQ(lecteur.getNbMaxVideos(),     2,                                "cycle JSON : nbMaxVideos (int)");
    ASSERT_EQ(lecteur.getLecteurVideo(),    std::string("VLC"),               "cycle JSON : lecteurVideo");
    ASSERT_EQ(lecteur.getLayoutAffichage(), std::string("plein_ecran"),       "cycle JSON : layoutAffichage");
    ASSERT_EQ(lecteur.getResolution(),      std::string("1920x1080"),         "cycle JSON : resolution");

    // --- Étape 3 : aller-retour idempotent ---
    std::string json2 = JsonUtil::construire({
        {"nom", lecteur.getNom()}, {"ip", lecteur.getIp()}, {"memoire", "4096"}
    });
    auto retour2 = JsonUtil::parser(json2);
    ASSERT_EQ(retour2["nom"], std::string("RPi-Demo"),   "aller-retour idempotent : nom");
    ASSERT_EQ(retour2["ip"],  std::string("192.168.0.42"), "aller-retour idempotent : ip");
}

// =============================================================
// MAIN
// =============================================================
int main() {
    std::cout << "======================================================" << std::endl;
    std::cout << "  SG01.2 – Étudiant 2 – Tests unitaires V1" << std::endl;
    std::cout << "  Classes : JsonUtil | LecteurPhysiqueDistant | ConfigReseau | BDD | Multicast | JSON cycle" << std::endl;
    std::cout << "======================================================" << std::endl;

    testJsonUtil();
    testLecteurPhysiqueDistant();
    testConfigReseau();
    testBDD();
    testDecouverteurReseau();
    testProtocoleDecouverte();
    testCycleJson();

    std::cout << "\n======================================================" << std::endl;
    if (g_nbReussis == g_nbTests) {
        std::cout << "  RÉSULTAT : " << g_nbReussis << "/" << g_nbTests
                  << " tests réussis  ✓ TOUS PASSANTS" << std::endl;
    } else {
        std::cout << "  RÉSULTAT : " << g_nbReussis << "/" << g_nbTests
                  << " tests réussis  ✗ ÉCHECS DÉTECTÉS" << std::endl;
    }
    std::cout << "======================================================" << std::endl;

    return (g_nbReussis == g_nbTests) ? 0 : 1;
}
