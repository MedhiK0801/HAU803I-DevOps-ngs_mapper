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

#ifndef __BIOLOGICAL_SEQUENCE_H__
#define __BIOLOGICAL_SEQUENCE_H__

#include <cstdlib>
#include <string>

/*
 * This function removes leading/trailing spaces from the given input
 * string.
 *
 * Is also considered as spaces any non printable characters.
 */
std::string trim(const std::string &s);

/**
 * \brief A biological sequence is mostly a string following the IUPAC
 * standards, with some description and optionally a quality for each
 * symbol.
 *
 * The IUPAC (International Union of Pure and Applied Chemistry) has
 * defined (among others) a one-letter alphabet for giving codes to
 * identify amino acids and nucleotide bases.
 *
 * For nucleic acids, the one-letter alphabet for representing the
 * single molecules is:
 *
 * | Symbol | Meaning  | Context          |
 * | :----: | -------- | ---------------- |
 * |    A   | Adenine  | both DNA and RNA |
 * |    C   | Cytosine | both DNA and RNA |
 * |    G   | Guanine  | both DNA and RNA |
 * |    T   | Thymine  | DNA only         |
 * |    U   | Uracil   | RNA only         |
 *
 * IUPAC has also defined an extended alphabet code to represent
 * combinations of nucleic acids:
 *
 * | Symbol | Meaning                           | Explanation        |
 * | :----: | --------------------------------- | ------------------ |
 * |    R   | A or G                            | for puRine         |
 * |    Y   | C, T or U                         | for pYrimidines    |
 * |    K   | G, T or U                         | for Ketones        |
 * |    M   | A or C                            | for aMino groups   |
 * |    S   | C or G                            | Strong interaction |
 * |    W   | A, T or U                         | Weak interaction   |
 * |    B   | Not A (i.e. C, G, T, or U)        | B comes after A    |
 * |    D   | Not C (i.e. A, G, T, or U)        | D comes after C    |
 * |    H   | Not G (i.e., A, C, T, or U)       | H comes after G    |
 * |    V   | Neither T nor U (i.e. A, C, or G) | V comes after U    |    
 * |    N   | A, C, G, T, U                     | for aNy            |
 * | . or - | Gap of indeterminate length       |                    |
 *
 * Finally, the codes for amino acids (22 amino acids and six special
 * codes) are:
 *
 * | Symbol | Meaning                     |
 * | :----: | --------------------------- |
 * |    A   | Alanine                     |
 * |    C   | Cysteine                    |
 * |    D   | Aspartic acid               |
 * |    E   | Glutamic acid               |
 * |    F   | Phenylalanine               |
 * |    G   | Glycine                     |
 * |    H   | Histidine                   |
 * |    I   | Isoleucine                  |
 * |    K   | Lysine                      |
 * |    L   | Leucine                     |
 * |    M   | Methionine                  |
 * |    N   | Asparagine                  |
 * |    O   | Pyrrolysine                 |
 * |    P   | Proline                     |
 * |    Q   | Glutamine                   |
 * |    R   | Arginine                    |
 * |    S   | Serine                      |
 * |    T   | Threonine                   |
 * |    U   | Selenocysteine              |
 * |    V   | Valine                      |
 * |    W   | Tryptophan                  |
 * |    Y   | Tyrosine                    |
 * |        |                             |
 * |    B   | Aspartic acid or Asparagine |
 * |    Z   | Glutamic acid or Glutamine  |
 * |    J   | Leucine or isoleucine       |
 * |    X   | Any                         |
 * |        |                             |
 * |    *   | Translation stop            |
 * | . or - | Gap of indeterminate length |
 */
class BiologicalSequence {

public:

  /**
   * \brief The type of biological sequences.
   */
  enum BiologicalType {
    UNKNOWN,      /**< Unknown type */
    STRICT_DNA,   /**< Sequence that contains only A, C, G or T */
    EXTENDED_DNA, /**< Sequence that contains A, C, G, T and all the
                     extended IUPAC symbols */
    STRICT_RNA,   /**< Sequence that contains only A, C, G or U */
    EXTENDED_RNA, /**< Sequence that contains A, C, G, U and all the
                     extended IUPAC symbols */
    AMINO_ACID    /**< Sequence that contains amino acids IUPAC
                     symbols */
  };

 private:

  /**
   * \brief The sequence header description.
   */
  std::string _description;

  /**
   * \brief The biological sequence *stricto sensu*.
   */
  std::string _data;

  /**
   * \brief The sequence quality (in the Phred ASCII encoded format).
   */
  std::string _quality;

  /**
   * \brief The type of biological sequence.
   */
  BiologicalType _type;

  /**
   * \brief Check if the current character belongs to one of the
   * symbol of the given alphabet (case is ignored).
   *
   * \param c The character symbol to test (case insensitive).
   *
   * \param alphabet The alphabet string [**this string must be
   * uppercased**].
   *
   * \return Returns true if the given character belongs to the given
   * alphabet string.
   */
  bool _isFromAlphabet(char c, const std::string &alphabet) const;

  /**
   * \brief Check if the current biological sequence is composed only
   * of symbols from the given alphabet (case is ignored).
   *
   * \see _isFromAlphabet(char, const std::string &) const.
   *
   * \param alphabet The alphabet string [this string **must be
   * uppercased**].
   *
   * \return Returns true if all the symbols of the current sequence
   * belong to the given alphabet string.
   */
  bool _isFromAlphabet(const std::string &alphabet) const;

  /**
   * \brief Check if the current biological sequence is composed only
   * of A, C, G or T (case is ignored).
   *
   * \see _isFromAlphabet(const std::string &) const.
   *
   * \return Returns true if all the symbols of the current sequence
   * belong to the strict DNA alphabet.
   */
  bool _isStrictDNA() const;

  /**
   * \brief Check if the current biological sequence is composed only
   * of A, C, G, T pr any degenerated symbol defined in the IUPAC
   * standard (case is ignored).
   *
   * \see _isFromAlphabet(const std::string &) const.
   *
   * \return Returns true if all the symbols of the current sequence
   * belong to the extended DNA alphabet.
   */
  bool _isExtendedDNA() const;

  /**
   * \brief Check if the current biological sequence is composed only
   * of A, C, G or U (case is ignored).
   *
   * \see _isFromAlphabet(const std::string &) const.
   *
   * \return Returns true if all the symbols of the current sequence
   * belong to the strict RNA alphabet.
   */
  bool _isStrictRNA() const;

  /**
   * \brief Check if the current biological sequence is composed only
   * of A, C, G, U pr any degenerated symbol defined in the IUPAC
   * standard (case is ignored).
   *
   * \see _isFromAlphabet(const std::string &) const.
   *
   * \return Returns true if all the symbols of the current sequence
   * belong to the extended RNA alphabet.
   */
  bool _isExtendedRNA() const;

  /**
   * \brief Check if the current biological sequence is composed only
   * of one letter coded amino acids as defined in the IUPAC standard
   * (case is ignored).
   *
   * \see _isFromAlphabet(const std::string &) const.
   *
   * \return Returns true if all the symbols of the current sequence
   * belong to the amino acids alphabet.

   */
  bool _isAminoAcid() const;

 public:

  /**
   * \brief Get the sequence header description.
   *
   * \return Returns the description of this biological sequence.
   */
  std::string description() const;

  /**
   * \brief Set the sequence header description.
   *
   * \param desc The description to set for this biological sequence.
   */
  void description(const std::string &desc);

  /**
   * \brief Get the biological sequence.
   *
   * \return Returns the complete sequence body of this biological
   * sequence.
   */
  std::string sequence() const;

  /**
   * \brief Get the sequence length.
   *
   * \return Returns the number of nucleotides/amino acids of this
   * biological sequence.
   */
  size_t length() const;

  /**
   * \brief Set the biological sequence. The previous sequence quality
   * is cleared. If type is known and doesn't corresponds to the given
   * sequence, an exception is thrown.
   *
   * \param seq Set the sequence body of this biological sequence.
   */
  void sequence(const std::string &seq);

  /**
   * \brief Return the symbol at the given position (starting from
   * 0). If the position is higher than the sequence lenght, an
   * exception is thrown.
   *
   * \param p The position of the symbol to retrieve (starting from
   * 0).
   *
   * \return Returns the symbol at the given position in this
   * biological sequence.
   */
  char getSymbolAt(size_t p) const;

  /**
   * \copydoc getSymbolAt()
   */
  inline char operator[](size_t p) const {
    return getSymbolAt(p);
  }

  /**
   * Get the substring starting at position first and ending in
   * position last.
   *
   * \param first The starting position in the sequence.
   *
   * \param last The ending position in the sequence.
   *
   * \return Returns the substring starting at position first and
   * ending in position (*i.e.*, the \f$k\f$-mer of length \f$last -
   * first + 1\f$).
   */
  std::string operator()(size_t first, size_t last) const;

  /**
   * \brief Set the sequence quality (in the Phred ASCII encoded
   * format).
   *
   * Each quality symbol must has an ASCII code in [33; 126] otherwise
   * an exception is thrown. If the length of the sequence quality is
   * greated than the length of the biological sequence, then it is
   * truncated. If the length is less than the biological sequence
   * length, this is assume that missing symbols have no quality
   * associated to.
   *
   * \param qual The quality ASCII sequence following the Phred score
   * translation format.
   */
  void quality(const std::string &qual);

  /**
   * \brief Return the probability of being incorrect for the symbol
   * at the given position (starting from 0).
   *
   * If the position is higher than the sequence lenght, an exception
   * is thrown. If no quality is associated to the symbol at the given
   * position, then -1 is returned.
   *
   * \param p The position of the symbol for which to get the
   * probability of not being correct.
   *
   * \return Returns the probability that the symbol at the given
   * position is not correct.
   */
  double getProbabilityOfIncorrectSymbolAt(size_t p) const;

  /**
   * \brief Get the type of the biological sequence.
   *
   * \return Returns the biological type of this sequence.
   */
  BiologicalType type() const;

  /**
   * \brief Set the type of the biological sequence.
   *
   * If the type mismatch with the biological sequence content, an
   * exception is thrown.
   *
   * \param type Set the type of this biological sequence.
   */
  void type(BiologicalType type);

  /**
   * \brief Try to set the type of biological sequence according to
   * its content.
   */
  void autoDetectBiologicalType();

  /**
   * \brief Test the validity of some given character.
   *
   * \param c The character to test.
   *
   * \return Returns true if and only if the given character is valid
   * according to the type of this biological sequence.
   */
  bool isValidSymbol(char c) const;

  /**
   * \brief Compute the reverse complement of the sequence.
   *
   * Only valid for DNA/RNA sequences. The description is preserved
   * (suffixed by " [revcomp]"). The quality (if any) is reversed as
   * well, since the i-th position of the reverse-complemented
   * sequence corresponds to the (n-1-i)-th position of the original.
   *
   * \return Returns a new BiologicalSequence that is the reverse
   * complement of this one.
   *
   * \note An exception is thrown if this sequence is of amino-acid
   * type.
   */
  BiologicalSequence reverseComplement() const;

};

#endif
