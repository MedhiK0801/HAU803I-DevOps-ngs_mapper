/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Ajout projet : interface abstraite pour les index de k-mers.              *
*                                                                            *
* Cette classe définit l'API commune à toutes les structures d'indexation   *
* de texte utilisées dans le projet : SuffixArray, HashIndex, et plus tard  *
* FmIndex. L'idée est que notre ReadMapper ne dépend pas d'une structure    *
* particulière mais manipule un « KmerIndex » via cette interface : on peut  *
* alors substituer n'importe laquelle des trois structures au moment de     *
* l'exécution, ce qui permet de les comparer rigoureusement (complexité,   *
* temps, mémoire) sur exactement les mêmes données.                         *
*                                                                            *
* Contrat :                                                                  *
*   - l'index est construit à partir d'un texte référence qui doit rester   *
*     vivant pendant toute la durée de vie de l'index ;                      *
*   - les méthodes contains(), nbOccurrences(), occurrences() sont          *
*     const (l'index est immuable après construction) ;                      *
*   - print() fournit un affichage textuel de la structure pour le debug.   *
*                                                                            *
* Noter que l'interface ne fait aucune hypothèse sur k : les classes        *
* dérivées peuvent l'exiger fixe à la construction (HashIndex) ou pas       *
* (SuffixArray peut répondre à des requêtes de longueur arbitraire).        *
*                                                                            *
*****************************************************************************/

#ifndef __KMER_INDEX_H__
#define __KMER_INDEX_H__

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

/**
 * \brief Interface abstraite pour les index de k-mers.
 */
class KmerIndex {

 public:

  /**
   * \brief Destructeur virtuel (indispensable puisqu'on manipule des
   * pointeurs vers la classe de base).
   */
  virtual ~KmerIndex() {}

  /**
   * \brief Affiche la structure de l'index sur le flux donné.
   */
  virtual void print(std::ostream &os = std::cout) const = 0;

  /**
   * \brief Affiche le facteur commençant en position \a pos dans le texte
   * indexé. La longueur affichée dépend de l'index (souvent k pour les
   * index à k fixe, tout le suffixe pour un SA).
   */
  virtual void printSuffix(size_t pos, std::ostream &os = std::cout) const = 0;

  /**
   * \brief Indique si le motif \a query apparaît dans le texte indexé.
   */
  virtual bool contains(const std::string &query) const = 0;

  /**
   * \brief Nombre d'occurrences du motif \a query dans le texte.
   */
  virtual size_t nbOccurrences(const std::string &query) const = 0;

  /**
   * \brief Positions des occurrences du motif \a query dans le texte.
   */
  virtual std::vector<size_t> occurrences(const std::string &query) const = 0;

  /**
   * \brief Nom court de l'algorithme sous-jacent (pour les logs et les
   * tables de benchmark). Par exemple « suffix_array », « hash_index »,
   * « fm_index ».
   */
  virtual const char *name() const = 0;

};

inline std::ostream &operator<<(std::ostream &os, const KmerIndex &idx) {
  idx.print(os);
  return os;
}

#endif
/// Local Variables:
/// mode: c++
/// End:
