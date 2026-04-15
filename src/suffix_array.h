/*****************************************************************************
* Copyright 2025-2026 -- Alban Mancheron                                     *
*                                                                            *
* Author: Alban Mancheron <alban.mancheron@umontpellier.fr>                  *
*                                                                            *
******************************************************************************
*                                                                            *
* Ce logiciel est un programme informatique servant à illustrer les concepts *
* de DevOps vus dans le cadre de l'UE HAU803I.                               *
*                                                                            *
* Ce logiciel est régi par la licence CeCILL soumise au droit français et    *
* respectant les principes de diffusion des logiciels libres. Vous pouvez    *
* utiliser, modifier et/ou redistribuer ce programme sous les conditions     *
* de la licence CeCILL telle que diffusée par le CEA, le CNRS et l'INRIA     *
* sur le site "http://www.cecill.info".                                      *
*                                                                            *
* En contrepartie de l'accessibilité au code source et des droits de copie,  *
* de modification et de redistribution accordés par cette licence, il n'est  *
* offert aux utilisateurs qu'une garantie limitée.  Pour les mêmes raisons,  *
* seule une responsabilité restreinte pèse sur l'auteur du programme,  le    *
* titulaire des droits patrimoniaux et les concédants successifs.            *
*                                                                            *
* A cet égard  l'attention de l'utilisateur est attirée sur les risques      *
* associés au chargement,  à l'utilisation,  à la modification et/ou au      *
* développement et à la reproduction du logiciel par l'utilisateur étant     *
* donné sa spécificité de logiciel libre, qui peut le rendre complexe à      *
* manipuler et qui le réserve donc à des développeurs et des professionnels  *
* avertis possédant  des  connaissances  informatiques approfondies.  Les    *
* utilisateurs sont donc invités à charger  et  tester  l'adéquation  du     *
* logiciel à leurs besoins dans des conditions permettant d'assurer la       *
* sécurité de leurs systèmes et ou de leurs données et, plus généralement,   *
* à l'utiliser et l'exploiter dans les mêmes conditions de sécurité.         *
*                                                                            *
* Le fait que vous puissiez accéder à cet en-tête signifie que vous avez     *
* pris connaissance de la licence CeCILL, et que vous en avez accepté les    *
* termes.                                                                    *
*                                                                            *
*****************************************************************************/

#ifndef __SUFFIX_ARRAY_H__
#define __SUFFIX_ARRAY_H__

#include <iostream>
#include <string>
#include <vector>

#include "kmer_index.h"

/**
 * \brief The suffix array of some string \f$s\f$$ is an index
 * allowing to perform queries such that:
 * - Does some given word \f$w\f$ occurs in \f$s\f$ ?
 * - How many times does a given word \f$w\f$ occur in \f$s\f$ ?
 * - At which locations a given word \f$w\f$ occur in \f$s\f$ ?
 *
 * The suffix array requires linear construction space (in the length
 * of the indexed string, say \f$n\f$) and, in its optimal
 * implementation, a linear construction time. The current
 * implementation requires a \f$O(n^2\,\log n)\f$ time construction in
 * the worst case.
 */
class SuffixArray : public KmerIndex {

 private:

  /**
   * \brief The indexed string.
   */
  const std::string &_ref;

  /**
   * \brief The suffix positions array.
   */
  std::vector<size_t> _sa;

  /**
   * \brief The longest common prefix (between adjacent suffixes)
   * array.
   */
  std::vector<size_t> _lcp;

  /**
   * \brief Get the position of some suffix in the index having the
   * given query as prefix (if it exists) .
   *
   * This method requires \f$O(m\,\log n)\f$ operations, where \f$m\f$
   * is the length of the query and \f$n\f$ the length of the indexed
   * string.
   *
   * \param query The query string.
   *
   * \return Returns the position in the suffix array of some suffix
   * having the given query as prefix if such suffix exists or -1 if
   * no suffix starts with the given query.
   */
  size_t _findOccurrence(const std::string &query) const;

  /**
   * \brief Get the position of the first indexed suffix in the index
   * that shares the same prefix of given length with the suffix at
   * the given position in the index.
   *
   * This method requires \f$O(\#occ)\f$ operations, where \f$\#occ\f$
   * is the number of occurrences of the shared prefix.
   *
   * \param pos The position of some suffix in the index that has the
   * wanted prefix.
   *
   * \param len The length of the prefix of the given suffix to look
   * for the first occurrence in the index.
   *
   * \return Returns the position in the suffix array of the first
   * suffix having the same prefix of length len as the suffix at
   * position pos in the index.
   */
  size_t _findFirstOccurrence(size_t pos, size_t len) const;

  /**
   * \brief Get the position of the last indexed suffix in the index
   * that shares the same prefix of given length with the suffix at
   * the given position in the index.
   *
   * This method requires \f$O(\#occ)\f$ operations, where \f$\#occ\f$
   * is the number of occurrences of the shared prefix.
   *
   * \param pos The position of some suffix in the index that has the
   * wanted prefix.
   *
   * \param len The length of the prefix of the given suffix to look
   * for the last occurrence in the index.
   *
   * \return Returns the position in the suffix array of the last
   * suffix having the same prefix of length len as the suffix at
   * position pos in the index.
   */
  size_t _findLastOccurrence(size_t pos, size_t len) const;

 public:

  /**
   * \brief Builds the (suffix array) index of the given string.
   *
   * \warning The given ref attribute **must** exist during the whole
   * cycle life of this SuffixArray instance. That means you should
   * not provide a C string (const char *) as constructor argument.
   *
   * \param ref The string for which to build the index.
   */
  SuffixArray(const std::string &ref);

  /**
   * \brief Display the index structure on the given output stream.
   *
   * \param os The output stream whre to display the current suffix
   * array.
   */
  void print(std::ostream &os = std::cout) const;

  /**
   * \brief Print the suffix starting form the given position on the
   * standard output stream.
   *
   * This helper method allows to display the given suffix directly
   * from the _ref string without needing to explicitly creates the
   * suffix (thus without extra memory consumption)
   *
   * \param pos The suffix starting position (not the indexed
   * position).
   *
   * \param os The output stream whre to display the wanted suffix.
   */
  void printSuffix(size_t pos, std::ostream &os = std::cout) const;

  /**
   * \brief Test if the given query occurs in the text.
   *
   * This method requires \f$O(m\,\log n)\f$ operations, where \f$m\f$
   * is the length of the query and \f$n\f$ is the length of the
   * indexed string.
   *
   * \param query The query string.
   *
   * \return Returns true if and only if the query occurs at least
   * once in the (indexed) string.
   */
  inline bool contains(const std::string &query) const {
    return (_findOccurrence(query) != (size_t) -1);
  }

  /**
   * \brief Get the number of occurrences of the given query in the
   * text.
   *
   * This method requires \f$O(m\,\log n + \#occ)\f$ operations, where
   * \f$m\f$ is the length of the query, \f$n\f$ is the length of the
   * indexed string and \f$\#occ\f$ is the number of occurrences of
   * the given query.
   *
   * \param query The query string.
   *
   * \return Returns the number of occurrences of the query string in
   * the (indexed) string.
   */
  size_t nbOccurrences(const std::string &query) const;

  /**
   * \brief Get the starting positions of the occurrences of the given
   * query in the text.
   *
   * This method requires \f$O(m\,\log n + \#occ)\f$ operations, where
   * \f$m\f$ is the length of the query, \f$n\f$ is the length of the
   * indexed string and \f$\#occ\f$ is the number of occurrences of
   * the given query.
   *
   * \note The positions are not sorted in appearing order in the
   * text, but in the lexicographic order of the suffixes they denote.
   *
   * \param query The query string.
   *
   * \return Returns the positions of the occurrences of the query
   * string in the (indexed) string (starting from 0).
   */
  std::vector<size_t> occurrences(const std::string &query) const;

  /**
   * \brief Nom court de l'algorithme (requis par KmerIndex).
   */
  inline const char *name() const { return "suffix_array"; }

};

/**
 * Display the given suffix array on the given output stream.
 *
 * \see SuffixArray::print()
 *
 * \param os The output stream where to display the given setting.
 *
 * \param sa The suffix array to display.
 *
 * \return Returns the updated output stream.
 */
inline std::ostream &operator<<(std::ostream &os, const SuffixArray &sa) {
  sa.print(os);
  return os;
}

#endif
/// Local Variables:
/// mode: c++
/// End:
