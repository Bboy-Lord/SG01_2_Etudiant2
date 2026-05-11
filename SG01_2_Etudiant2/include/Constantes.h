#pragma once

// ==============================================================
// [PROVISOIRE V0] Constantes réseau partagées entre Master et LecteurPhysique.
// À terme, ces valeurs pourront être lues depuis un fichier de config ou la BDD.
// ==============================================================

// Adresse du groupe multicast utilisé pour la découverte
#define ADRESSE_MULTICAST       "239.0.0.1"

// Port sur lequel le Master envoie la requête de découverte
#define PORT_MULTICAST          5000

// Port sur lequel le Master écoute les réponses des lecteurs
#define PORT_REPONSE            5001

// Délai d'attente des réponses de découverte (en millisecondes)
#define TIMEOUT_DECOUVERTE_MS   2000

// Message envoyé par le Master pour déclencher la découverte
#define MSG_DECOUVERTE          "DISCOVER_SG01"
