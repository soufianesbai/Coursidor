# Sujet de programmation impérative

La page du sujet :

<https://www.labri.fr/perso/renault/working/teaching/projets/2024-25-S6-C-Coursidor.php>

La page sur thor :

<https://thor.enseirb-matmeca.fr/ruby/projects/pr105-coursidor>

Pour compiler l'ensemble des fichiers du projet, executez la commande make
Pour lancer le jeu, executez la commande ./server <lib_player1> <lib_player2> :
 -> l'option -s permet de changer le "seed" pour changer quel joueur va commencer
 -> l'option -M permet de définir le nombre maximum des coups
 -> l'option -m permet de définir la taille du graphe
Pour lancer les tests, executez la commande make test qui produit un seul executable contenant tous les tests, puis executez ./alltests