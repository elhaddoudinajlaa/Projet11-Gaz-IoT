# Projet 11 · Détecteur de gaz et alerte cloud

Partie de Najlaa : simulation ESP32/MQ-2, code embarqué et pont MQTT.
Le dossier `wokwi/` contient l export du [projet Wokwi](https://wokwi.com/projects/481947123814903809).
Les lectures simulées vont de Wokwi au broker public HiveMQ, puis au Mosquitto local par un pont MQTT sur TLS. Ne publier aucune donnée sensible sur le broker public.

## Lancer Mosquitto dans Docker Desktop sous Windows

1. Démarrer Docker Desktop en mode conteneurs Linux.
2. Depuis la racine du dépôt, exécuter `./scripts/Initialize-WindowsRuntime.ps1`. Elle reprend les fichiers de la configuration Windows déjà fonctionnelle (par défaut `C:\mosquitto\config`). Les certificats, clés, mots de passe et ACL réellement utilisés restent dans le profil local, hors du dépôt.
3. Exécuter `docker compose config --quiet`, puis `docker compose up -d` et `docker compose logs mosquitto`.
4. Vérifier la réception d un changement de niveau Wokwi avec un abonné MQTT vers `127.0.0.1:9884`, TLS activé, CA locale `ca.crt` et compte autorisé. Le Mosquitto Windows existant garde le port `8884`.
5. Pour arrêter seulement la version Docker : `docker compose down`. Le volume de données est conservé.

Le conteneur a son propre identifiant de pont MQTT. Il n'entre pas en concurrence avec le broker Windows.
Le projet utilise la [distribution officielle Eclipse Mosquitto](https://hub.docker.com/_/eclipse-mosquitto).
Le flux Node-RED et Telegram de Bouchra est hors de cette livraison.
