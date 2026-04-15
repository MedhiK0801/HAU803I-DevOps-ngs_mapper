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

#ifndef __ENCODED_SEQUENCE_H__
#define __ENCODED_SEQUENCE_H__

#include <iostream>

/**
 * \brief Encode DNA/RNA sequence using 2 bits per nucleotides.
 *
 * The encoded sequence allows to reduce space usage by representing
 * four nucleotides per byte instead of using ASCII raw character
 * encoding.
 */
class EncodedSequence {

 public:

  /**
   * \brief The type of memory words used to store nucleotides.
   */
  typedef unsigned char word_t;

 private:

  /**
   * \brief The sequence size
   */
  size_t _length;

  /**
   * \brief The number of memory words currently used to store the
   * encoded sequence.
   *
   * The capacity (in terms of nucleotides that can be stored without
   * needing memory reallocation) is thus 4 times this _raw_size.
   */
  size_t _raw_size;

  /**
   * \brief The encoded sequence raw data structure.
   */
  word_t *_data;

 public:

  /**
   * \brief Behavior when unknown symbols occurs in raw ASCII strings.
   */
  enum UnknownSymbolsBehavior{
    SILENTLY_CONTINUE,        /**< Don't display anything when unknown symbol occurs. */
    WARN_AND_CONTINUE,        /**< Emit a warning when unknown symbol occurs. */
    THROW_EXCEPTION,          /**< Throw an exception when unknown symbol occurs. */
    WARN_AND_THROW_EXCEPTION  /**< Emit a warning and throw an exception when unknown symbol occurs. */
  };

  /**
   * \brief Strategies for handling unknown symbols in raw ASCII
   * strings.
   *
   * The handling strategies will be used only in conjunction with
   * SILENTLY_CONTINUE or WARN_AND_CONTINUE.
   */
  enum UnknownSymbolsHandling{
    SKIP_UNKNOWN_SYMBOLS,         /**< Skip unknown DNA/RNA symbols as if they were absent from the raw string. */
    REPLACE_UNKNOWN_SYMBOLS_BY_A, /**< Replace unknown DNA/RNA symbols by the 'A' nucleotide. */
    REPLACE_UNKNOWN_SYMBOLS_BY_C, /**< Replace unknown DNA/RNA symbols by the 'C' nucleotide. */
    REPLACE_UNKNOWN_SYMBOLS_BY_G, /**< Replace unknown DNA/RNA symbols by the 'G' nucleotide. */
    REPLACE_UNKNOWN_SYMBOLS_BY_T, /**< Replace unknown DNA symbols by the 'T' nucleotide. */
    REPLACE_UNKNOWN_SYMBOLS_BY_U = REPLACE_UNKNOWN_SYMBOLS_BY_T, /**< Replace unknown RNA symbols by the 'U' nucleotide. */
    REPLACE_UNKNOWN_SYMBOLS_BY_RANDOM /**< Replace unknown DNA/RNA symbols by an random nucleotide. */
  };

  /**
   * \brief A special value (size_t(-1)) for the position that doesn't
   * exist.
   */
  const static size_t npos;

  /**
   * \brief The (global) behavior of the methods when an unknown
   * symbol occurs.
   */
  static UnknownSymbolsBehavior unknown_symbols_behavior;

  /**
   * \brief The handling of unknown symbols by the methods when
   * unknown_symbols_behavior is set to SILENTLY_CONTINUE or
   * WARN_AND_CONTINUE.
   */
  static UnknownSymbolsHandling unknown_symbols_handling;

  /**
   * \brief Constructs an encoded sequence using the given raw
   * sequence.
   *
   * \param raw_sequence The ASCII formatted nucleotidic sequence to
   * encode.
   */
  EncodedSequence(const char *raw_sequence = NULL);

  /**
   * \copydoc EncodedSequence(const char *)
   */
  EncodedSequence(const std::string &raw_sequence);

  /**
   * \brief Constructs an encoded sequence using the given encoded
   * sequence.
   *
   * \param es The encoded sequence to clone.
   */
  EncodedSequence(const EncodedSequence &es);

  /**
   * \brief Destroy the allocated memory
   */
  ~EncodedSequence();

  /**
   * \brief Assign the given encoded sequence to this.
   *
   * \param es The encoded sequence to copy.
   *
   * \return Returns this updated encoded sequence.
   */
  EncodedSequence &operator=(const EncodedSequence &es);

  /**
   * \copybrief operator[]
   *
   * \note If the specified position is out of bounds, then an
   * exception is thrown with an explicit message.
   *
   * \copydetails operator[]
   */
  char at(size_t pos) const;

  /**
   * \brief Read-only accesses the specified nucleotide.
   *
   * \param pos The position of the nucleotide to retrieve (starting
   * from 0).
   *
   * \return Returns the nucleotide (uppercased) at the given position
   * The character 'T' is returned instead of 'U' (since no
   * distinction is done between DNA and RNA).
   */
  char operator[](size_t pos) const;

  /**
   * \brief Set the nucleotide at the given position with bounds
   * checking.
   *
   * The behavior and handling of unknown nucleotides depends on the
   * value of the unknown_symbols_behavior and
   * unknown_symbols_handling values.
   *
   * \param nucl The nucleotide to set (case insensitive).
   *
   * \param pos The position of the nucleotide to retrieve (starting
   * from 0).
   *
   * \return Returns true if the nucleotide was correctly assign to
   * the given position.
   */
  bool setNoCheck(char nucl, size_t pos);

  /**
   * \copybrief setNoCheck()
   *
   * \note If the specified position is out of bounds, then an
   * exception is thrown with an explicit message.
   *
   * \copydetails setNoCheck()
   */
  bool set(char nucl, size_t pos);

  /**
   * \brief Test whether the current sequence is empty.
   *
   * \return Returns true if and only if the current sequence is
   * empty.
   */
  inline bool empty() const {
    return !_length;
  }

  /**
   * \brief Get the current sequence length.
   *
   * \return Returns the number of nucleotides that composes the
   * current sequence.
   */
  inline size_t length() const {
    return _length;
  }

  /**
   * \copydoc length()
   */
  inline size_t size() const {
    return length();
  }

  /**
   * \brief Reserves enough room for storing the given number of
   * nucleotides.
   *
   * If the current sequence has size greater than the given number,
   * then nothing happens.
   *
   * \param n The number of nucleotides the current encoded sequence
   * can store without needing further memory reallocation.
   *
   * \see push_back(), append(), capacity(), shrink_to_fit()
   */
  void reserve(size_t n);

  /**
   * \brief The number of nucleotides that can be stored without
   * needing memory reallocation.
   *
   * \see push_back(), append(), reserve(), shrink_to_fit()
   *
   * \return Returns the internal buffer capacity (in number of
   * nucleotides).
   */
  inline size_t capacity() const {
    return _raw_size << 2;
  }

  /**
   * \brief Resizes the current encoded sequence.
   *
   * If the new sequence length is greater than the current length,
   * then the newly created nucleotides are initialized with the given
   * value. In such case, if the current capacity is not enough, the
   * new capacity will be adjusted to fit exactly the required
   * space. If the new sequence length is less than the current
   * length, then the current sequence is truncated, but the capacity
   * remains unchanged.
   *
   * \param n The new size (in number of nucleotides) of the encoded
   * sequence.
   *
   * \param nucl The nucleotide used to initialize the new nucleotides
   * if the sequence is extended.
   *
   * \note If the given nucleotide is not valid, the result depends on
   * the unknown_symbols_handling and unknown_symbols_behavior. If no
   * exception is thrown and if there is no replacement, the resize
   * will not grows the sequence up.
   */
  void resize(size_t n, char nucl = 'A');

  /**
   * \brief Resizes the internal data structure to the minimal size to
   * fit the encoded sequence.
   *
   * \see capacity(), reserve()
   */
  void shrink_to_fit();

  /**
   * \brief Clears the current encoded sequence.
   *
   * \see resize()
   *
   * \note This method doesn't change the current capacity.
   */
  void clear();

  /**
   * \brief Append the given char to the current encoded sequence.
   *
   * \see operator+=(char)
   *
   * \param nucl The nucleotide to append to the current sequence
   * (case insensitive). If the given character doesn't correspond to
   * any valid nucleotide, the result depends on the
   * unknown_symbols_behavior and unknown_symbols_handling values.
   */
  void push_back(char nucl);

  /**
   * \brief Removes the last nucleotide of the current sequence.
   *
   * \return Returns the removed character from the current sequence
   * if not empty or the null character otherwise.
   */
  char pop_back();

  /**
   * \brief Appends the given ASCII formatted nucleotide sequence to
   * this current encoded sequence.
   *
   * \see operator+=(), append()
   *
   * \param s The sequence to append at the end of this current
   * encoded sequence. If some character of the given sequence to
   * append doesn't correspond to any valid nucleotide, the result
   * depends on the unknown_symbols_behavior and
   * unknown_symbols_handling values.
   *
   * \return Returns this updated encoded sequence.
   */
  EncodedSequence &append(const char *s);

  /**
   * \copydoc append(const char *)
   */
  inline EncodedSequence &append(const std::string &s) {
    return append(s.c_str());
  }

  /**
   * \brief Appends the given encoded sequence to this current encoded
   * sequence.
   *
   * \see operator+=(), append()
   *
   * \param es The sequence to append at the end of this current
   * encoded sequence.
   *
   * \return Returns this updated encoded sequence.
   */
  EncodedSequence &append(const EncodedSequence &es);


  /**
   * \copydoc push_back()
   *
   * \return Returns this updated encoded sequence.
   */
  inline EncodedSequence &operator+=(char nucl) {
    push_back(nucl);
    return *this;
  }

  /**
   * \copydoc append(const char *)
   */
  inline EncodedSequence &operator+=(const char *s) {
    return append(s);
  }

  /**
   * \copydoc append(const std::string &)
   */
  inline EncodedSequence &operator+=(const std::string &s) {
    return append(s);
  }

  /**
   * \copydoc append(const EncodedSequence &)
   */
  inline EncodedSequence &operator+=(const EncodedSequence &es) {
    return append(es);
  }

  /**
   * \brief Concatenate this encoded sequence with the given
   * nucleotide.
   *
   * \param nucl The right hand side of the operand. If it doesn't
   * correspond to any valid nucleotide, the result depends on the
   * unknown_symbols_behavior and unknown_symbols_handling values.
   *
   * \return Returns a new encoded sequence that is the result of the
   * concatenation of this encoded sequence and the given nucleotide.
   */
  EncodedSequence operator+(const char nucl) const;

  /**
   * \brief Concatenate this encoded sequence with the given C string.
   *
   * \param s The right hand side of the operand. If some character of
   * s doesn't correspond to any valid nucleotide, the result depends
   * on the unknown_symbols_behavior and unknown_symbols_handling
   * values.
   *
   * \return Returns a new encoded sequence that is the result of the
   * concatenation of this encoded sequence and the given C string.
   */
  EncodedSequence operator+(const char *s) const;

  /**
   * \brief Concatenate this encoded sequence with the given string.
   *
   * \param s The right hand side of the operand. If some character of
   * s to append doesn't correspond to any valid nucleotide, the
   * result depends on the unknown_symbols_behavior and
   * unknown_symbols_handling values.
   *
   * \return Returns a new encoded sequence that is the result of the
   * concatenation of this encoded sequence and the given string.
   */
  EncodedSequence operator+(const std::string &s) const;

  /**
   * \brief Concatenate this encoded sequence with the given encode
   * sequence.
   *
   * \param es The right hand side of the operand.
   *
   * \return Returns a new encoded sequence that is the result of the
   * concatenation of this encoded sequence and the given encoded
   * sequence.
   */
  EncodedSequence operator+(const EncodedSequence &es) const;

  /**
   * \brief Lexicographically compare this encoded sequence with the
   * given C string using A < C < G < T (= U).
   *
   * \param s The sequence to compare with. If some character of s
   * doesn't correspond to any valid nucleotide, the result depends on
   * the unknown_symbols_behavior and unknown_symbols_handling values.
   *
   * \param count The number of symbols to compare (if set to npos --
   * or a greater value than the length of one sequence --, consider
   * comparing the whole sequences).
   *
   * \return Returns a negative value if this encoded sequence is
   * strictly less than s, a positive value if this encoded sequence
   * is strictly greater than s and 0 if they are equivalent. The
   * absolute value of the returned value is the first position that
   * differs (starting from 1). The comparison stops when the given
   * count of symbols is reached.
   */
  int compare(const char *s, size_t count = npos) const;

  /**
   * \brief Lexicographically compare this encoded sequence with the
   * given string using A < C < G < T (= U).
   *
   * \copydetails compare(const char *, size_t) const
   */
  inline int compare(const std::string &s, size_t count = npos) const {
    return compare(s.c_str(), count);
  }

  /**
   * \brief Lexicographically compare this encoded sequence with the
   * given one using A < C < G < T (= U).
   *
   * \param es The sequence to compare with.
   *
   * \param count The number of symbols to compare (if set to npos --
   * or a greater value than the length of one sequence --, consider
   * comparing the whole sequences).
   *
   * \return Returns a negative value if this encoded sequence is
   * strictly less than s, a positive value if this encoded sequence
   * is strictly greater than s and 0 if they are equivalent. The
   * absolute value of the returned value is the first position that
   * differs (starting from 1). The comparison stops when the given
   * count of symbols is reached.
   */
  int compare(const EncodedSequence &es, size_t count = npos) const;

  /**
   * \brief Comparison operator between this encoded sequence and some
   * given C string.
   *
   * \see compare(const char *) const,
   *
   * \param s The sequence to compare with. If some character of s
   * doesn't correspond to any valid nucleotide, the result depends on
   * the unknown_symbols_behavior and unknown_symbols_handling values.
   *
   * \return Returns the result of the lexicographic comparison using
   * A < C < G > T (= U).
   */
  inline bool operator==(const char *s) const {
    return !compare(s);
  }

  /**
   * \copydoc operator==(const char *) const
   */
  inline bool operator!=(const char *s) const {
    return compare(s);
  }

  /**
   * \copydoc operator==(const char *) const
   */
  inline bool operator<(const char *s) const {
    return compare(s) < 0;
  }

  /**
   * \copydoc operator==(const char *) const
   */
  inline bool operator<=(const char *s) const {
    return compare(s) <= 0;
  }

  /**
   * \copydoc operator==(const char *) const
   */
  inline bool operator>(const char *s) const {
    return compare(s) > 0;
  }

  /**
   * \copydoc operator==(const char *) const
   */
  inline bool operator>=(const char *s) const {
    return compare(s) >= 0;
  }

  /**
   * \brief Comparison operator between this encoded sequence and some
   * given string.
   *
   * \see compare(const std::string &) const
   *
   * \param s The sequence to compare with. If some character of s
   * doesn't correspond to any valid nucleotide, the result depends on
   * the unknown_symbols_behavior and unknown_symbols_handling values.
   *
   * \return Returns the result of the lexicographic comparison using
   * A < C < G > T (= U).
   */
  inline bool operator==(const std::string &s) const {
    return !compare(s);
  }

  /**
   * \copydoc operator==(const std::string &) const
   */
  inline bool operator!=(const std::string &s) const {
    return compare(s);
  }

  /**
   * \copydoc operator==(const std::string &) const
   */
  inline bool operator<(const std::string &s) const {
    return compare(s) < 0;
  }

  /**
   * \copydoc operator==(const std::string &) const
   */
  inline bool operator<=(const std::string &s) const {
    return compare(s) <= 0;
  }

  /**
   * \copydoc operator==(const std::string &) const
   */
  inline bool operator>(const std::string &s) const {
    return compare(s) > 0;
  }

  /**
   * \copydoc operator==(const std::string &) const
   */
  inline bool operator>=(const std::string &s) const {
    return compare(s) >= 0;
  }

  /**
   * \brief Comparison operator between this encoded sequence and some
   * given encoded sequence.
   *
   * \see compare(const EncodedSequence &) const
   *
   * \param es The sequence to compare with. If some character of s
   * doesn't correspond to any valid nucleotide, the result depends on
   * the unknown_symbols_behavior and unknown_symbols_handling values.
   *
   * \return Returns the result of the lexicographic comparison using
   * A < C < G > T (= U).
   */
  inline bool operator==(const EncodedSequence &es) const {
    return !compare(es);
  }

  /**
   * \copydoc operator==(const EncodedSequence &) const
   */
  inline bool operator!=(const EncodedSequence &es) const {
    return compare(es);
  }

  /**
   * \copydoc operator==(const EncodedSequence &) const
   */
  inline bool operator<(const EncodedSequence &es) const {
    return compare(es) < 0;
  }

  /**
   * \copydoc operator==(const EncodedSequence &) const
   */
  inline bool operator<=(const EncodedSequence &es) const {
    return compare(es) <= 0;
  }

  /**
   * \copydoc operator==(const EncodedSequence &) const
   */
  inline bool operator>(const EncodedSequence &es) const {
    return compare(es) > 0;
  }

  /**
   * \copydoc operator==(const EncodedSequence &) const
   */
  inline bool operator>=(const EncodedSequence &es) const {
    return compare(es) >= 0;
  }

  /**
   * \brief Get the factor of some given length starting at the given
   * position.
   *
   * \param pos The Starting position (starting from 0).
   *
   * \param count The length of the factor.
   *
   * \return Returns the factor starting at the given position and
   * having the given length. If the ending position of the factor
   * (start + count - 1) is greater than the last available position
   * of this encoded sequence, then returns the suffix starting at the
   * given position.
   */
  EncodedSequence substr(size_t pos = 0, size_t count = npos) const;

  /**
   * \brief Convert this encoded sequence as string.
   *
   * \return Returns the string equivalent to this encoded sequence.
   */
  std::string toString() const;

  /**
   * \copydoc toString()
   */
  inline operator std::string() const {
    return toString();
  }

  /**
   * \brief display the current encoded sequence.
   *
   * \param os The output stream where to display the current encoded
   * sequence instance.
   */
  void print(std::ostream &os = std::cout) const;

};

/**
 * Display the given encoded sequence on the given output stream.
 *
 * \see EncodedSequence::print()
 *
 * \param os The output stream where to display the given encoded
 * sequence.
 *
 * \param s The encoded sequence to display.
 *
 * \return Returns the updated output stream.
 */
inline std::ostream &operator<<(std::ostream &os, const EncodedSequence &es) {
  es.print(os);
  return os;
}

#endif
/// Local Variables:
/// mode: c++
/// End:
