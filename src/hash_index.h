/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Ajout projet : index par table de hachage de k-mers.                       *
*                                                                            *
* Cette classe propose une API *identique* à celle de SuffixArray (contains, *
* nbOccurrences, occurrences, print) mais avec une structure de donnée       *
* différente : une std::unordered_map qui, pour chaque k-mer (de longueur    *
* fixée à la construction), stocke la liste de ses positions dans le texte. *
*                                                                            *
* Avantages :                                                                *
*  - construction en O(n) ;                                                  *
*  - requêtes en O(1) en moyenne (au lieu de O(m log n) pour le SA) ;        *
*  - complémentaire pédagogiquement du SA pour la partie benchmark du        *
*    rapport.                                                                *
*                                                                            *
* Inconvénient majeur :                                                      *
*  - mémoire ~ 8n octets par position + overhead hashmap ~ 32 octets/entrée, *
*    soit beaucoup plus qu'un SA (16n octets typiques).                      *
*                                                                            *
* Contrairement au SuffixArray, la valeur de k est fixée à la construction,  *
* et les requêtes doivent respecter cette longueur : un contains("ACG")      *
* sur un index construit avec k=5 renverra systématiquement false, par       *
* définition.                                                                *
*                                                                            *
*****************************************************************************/

#ifndef __HASH_INDEX_H__
#define __HASH_INDEX_H__

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <map>

#include "kmer_index.h"

/**
 * \brief Un index par table de hachage des k-mers d'un texte.
 *
 * La classe conserve une référence sur le texte indexé : le texte passé
 * au constructeur **doit** rester vivant pendant toute la durée de vie
 * de l'instance (même convention que SuffixArray).
 */
class HashIndex : public KmerIndex {

 private:

  /**
   * \brief Texte indexé.
   */
  const std::string &_ref;

  /**
   * \brief Longueur des k-mers indexés.
   */
  size_t _k;

  /**
   * \brief Table d'indexation : pour chaque k-mer, la liste de ses
   * positions dans le texte.
   *
   * On utilise std::map plutôt que std::unordered_map pour rester
   * compatible avec -ansi -pedantic (std::unordered_map fait partie de
   * C++11+). La complexité passe de O(1) moyen à O(log n) garanti par
   * requête, ce qui reste meilleur que les O(m log n) du SuffixArray
   * pour m > 1.
   */
  std::map<std::string, std::vector<size_t> > _table;

 public:

  /**
   * \brief Construit l'index de tous les k-mers de taille \a k du texte
   * \a ref.
   *
   * La complexité de construction est O((n - k + 1) * k * log(nb_kmers))
   * (pour chaque k-mer on fait une insertion dans la map). Ça suffit
   * largement pour les tailles de génomes utilisées dans le projet.
   *
   * \param ref Le texte à indexer.
   *
   * \param k La longueur (fixe) des k-mers à indexer.
   */
  HashIndex(const std::string &ref, size_t k);

  /**
   * \brief Longueur des k-mers indexés.
   */
  inline size_t k() const { return _k; }

  /**
   * \brief Affiche la structure de l'index sur le flux donné.
   */
  void print(std::ostream &os = std::cout) const;

  /**
   * \brief Affiche le k-mer commençant en position \a pos dans le texte.
   */
  void printSuffix(size_t pos, std::ostream &os = std::cout) const;

  /**
   * \brief Indique si le motif \a query apparaît dans le texte indexé.
   *
   * \warning Si la longueur de \a query n'est pas exactement \c _k, la
   * méthode renvoie systématiquement false.
   */
  bool contains(const std::string &query) const;

  /**
   * \brief Nombre d'occurrences du motif \a query dans le texte.
   *
   * \warning Même remarque que pour contains() sur la longueur.
   */
  size_t nbOccurrences(const std::string &query) const;

  /**
   * \brief Positions des occurrences du motif \a query dans le texte.
   *
   * L'ordre des positions dans le vecteur retourné est celui de leur
   * insertion, c'est-à-dire croissant (parcours du texte de gauche à
   * droite lors de la construction).
   */
  std::vector<size_t> occurrences(const std::string &query) const;

  /**
   * \brief Nom court de l'algorithme (requis par KmerIndex).
   */
  inline const char *name() const { return "hash_index"; }

};

inline std::ostream &operator<<(std::ostream &os, const HashIndex &hi) {
  hi.print(os);
  return os;
}

#endif
/// Local Variables:
/// mode: c++
/// End:
