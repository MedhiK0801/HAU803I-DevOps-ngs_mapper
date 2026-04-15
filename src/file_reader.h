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

#ifndef __FILE_READER_H__
#define __FILE_READER_H__

#include <cstdlib>
#include <string>
#include <fstream>

#include "biological_sequence.h"

/**
 * \brief A FileReader is an abstract class (a model) to parse
 * biological sequence files.
 *
 * A biological sequence file is supposed to be a succession of
 * blocks, each block defining a sequence.
 */
class FileReader {


public:

  /**
   * \brief Description of some input file state.
   *
   * A file state is merely a filename, a logical location (line and
   * column) and a physical location (stream position).
   *
   * \note Except for instances of FileReader, instances of
   * FileReader::State are read-only.
   */
  class State {

    // FileReader class is a friend... Instances of FileReader have
    // full access to State private members.
    friend class FileReader;

  private:

    /**
     * \brief The name of the currently opened file (empty if not
     * opened).
     */
    std::string _filename;

    /**
     * \brief Line number of the currently processed file.
     */
    size_t _line;

    /**
     * \brief Column number of the currently processed file.
     */
    size_t _column;

    /**
     * \brief Reading cursor position in the file stream.
     */
    std::ifstream::pos_type _pos;

    /**
     * \brief The number of already processed sequences.
     */
    size_t _nb_sequences;

    /**
     * \brief The current biological sequence type.
     */
    BiologicalSequence::BiologicalType _type;

  public:

    /**
     * \brief Build a new no file state.
     */
    State();

    /**
     * \brief Get the name of the currently opened file.
     *
     * \return Returns the name of the currently opened file or the
     * empty string if no file is open.
     */
    inline std::string filename() const {
      return _filename;
    }

    /**
     * \brief Get the line number corresponding to the current reading
     * cursor position.
     *
     * \return Returns the line number corresponding to the current
     * reading cursor position (starting from 1). If no file is open,
     * then returns 0.
     */
    inline size_t line() const {
      return _line + 1;
    }

    /**
     * \brief Get the column number corresponding to the current
     * reading cursor position.
     *
     * \return Returns the column number corresponding to the current
     * reading cursor position (starting from 1). If no file is open,
     * then returns 0.
     */
    inline size_t column() const {
      return _column + 1;
    }

    /**
     * \brief Get the number of already processed sequences.
     *
     * \return Returns the number of already processed sequences.
     */
    inline size_t nbSequences() const {
      return _nb_sequences;
    }

    /**
     * \brief Get the current biological sequence type.
     *
     * \return Returns the current biological sequence type.
     */
    inline BiologicalSequence::BiologicalType type() const {
      return _type;
    }

  };


protected:

  /**
   * \brief The input file stream associated to the given filename.
   */
  std::ifstream _ifs;

  /**
   * \brief The input file state informations.
   */
  State _state;

  /**
   * \brief Print an error message for the currently opened filename.
   *
   * \param msg The message to display on the error channel.
   *
   * \param warn_only If set to \c false, an exception is thrown with
   * the given msg.
   */
  void _errorMessage(const std::string &msg, bool warn_only = false) const;

  /**
   * \brief Get the next character to be read.
   *
   * \return Returns the next character to be read. If no file is open
   * or if the next char is the end of file, then * returns 0. In the
   * later case, the file stream eofbit is cleared.
   */
  char _nextChar();

  /**
   * \brief Skip spaces and comments from the input file stream and
   * returns the next visible character.
   *
   * \return Returns the next visible character or the null character
   * if the end of file is encountered.
   */
  virtual char _nextVisibleChar();

  /**
   * \brief Check if the next character of the file stream starts a
   * comment.
   *
   * \return Returns true if the next character of the file stream is
   * considered as a comment starting character.
   */
  inline virtual bool _isStartOfComment() {
    return false;
  }

  /**
   * \brief Check if the next visible character starts some new
   * biological sequence.
   *
   * If input file stream is not good this method returns
   * false.
   *
   * \warning Be aware that a file stream might not be `good()`
   * without being `bad()` !!!
   *
   * If the reading cursor next position is the end of file, then the
   * input file stream eofbit is set to 1.
   *
   * \note Any child class must overload this method.
   *
   * \return Returns true if the reading cursor is positioned at the
   * beginning of a sequence block.
   */
  virtual bool _isStartOfSequence() = 0;

  /**
   * \brief Check if the end of the sequence body currently processed
   * is reached.
   *
   * \details This method should never be invoked if the input file
   * stream is not good (in such case, it will return false).
   *
   * \warning Be aware that a file stream might not be `good()`
   * without being `bad()` !!!
   *
   * \return Returns true if the reading cursor is positioned at the
   * end of a sequence body.
   */
  virtual bool _isEndOfSequenceBody();

  /**
   * \brief If there is no opened file, does nothing.
   *
   * If some file is open, then skip all characters until the start of
   * the next sequence or the end of file.
   *
   * \see _gotoEndOfCurrentSequence()
   *
   * \return Returns the number of skipped biological symbols (0 if no
   * file is open). If the end of file is reached, then the input file
   * stream eofbit is set to 1.
   */
  virtual size_t _gotoStartOfNextSequence();

  /**
   * \brief If there is no opened file, does nothing.
   *
   * If some file is open, then skip all characters until the end of
   * the current biological sequence
   *
   * \return Returns the number of skipped biological symbols (0 if no
   * file is open).
   */
  virtual size_t _gotoEndOfCurrentSequence();

  /**
   * \brief Parse the current sequence description.
   *
   * \param store When set to false, the sequence is simply discarded
   * and an empty string is returned. Otherwise, the sequence
   * description is returned.
   *
   * The default behavior is to discard the next character then to
   * collect the remaining characters until the end of the line.
   *
   * \return When the store parameter is set to true, this method
   * returns the sequence description. Otherwise, the empty string is
   * returned.
   */
  virtual std::string _analyzeSequenceDescription(bool store = true);

  /**
   * \brief Parse the file to build the sequence description for the
   * given biological sequence.
   *
   * The default is to use the result of _analyzeSequenceDescription()
   * as the biological sequence description.
   *
   * \param bs The biological sequence for which to set the
   * description.
   */
  inline virtual void _parseSequenceDescription(BiologicalSequence &bs) {
    bs.description(_analyzeSequenceDescription());
  }

  /**
   * \brief Replace the given BiologicalSequence data with the
   * sequence built from the current position in the current input
   * file stream.
   *
   * The default behavior is to compute the number of available
   * symbols until the end of the current sequence block, then to
   * build a sequence having the correct size and to fill this
   * sequence with this number of symbols.
   *
   * \param bs The biological sequence for which to set the sequence
   * body.
   */
  virtual void _parseSequenceBody(BiologicalSequence &bs);

  /**
   * \brief Parse the file to build a quality sequence for the given
   * biological sequence.
   *
   * The default is to do nothing (it supposes that there is no
   * quality in the sequence block.
   *
   * \param bs The biological sequence for which to set the quality
   * string.
   */
  inline virtual void _parseSequenceQuality(BiologicalSequence &bs) {
    // Hack for naming the parameter (required for doxygen) without
    // having any compiler warning about the unused parameter.
    return;
    bs.quality("");
  }

  /**
   * \brief Parse a sequence block and returns a new
   * BiologicalSequence.
   *
   * The default behavior is to first parse the sequence description
   * header, then the sequence body and finally the quality.
   *
   * \return Returns the biological sequence corresponding to the
   * current sequence bloc in the file.
   */
  virtual BiologicalSequence _parseSequence();

  /**
   * \brief Update file state according to the given character.
   *
   * \param c The current processed character (if its the end of line,
   * then increment the line counter of the file state and reset the
   * column counter to 0, otherwise simply increments the column
   * counter).
   */
  void _updateState(char c);

public:

  /**
   * \brief Builds a FileReader with warning enabled (default) or
   * disabled.
   *
   * \param warn When true, warnings will be printed on standard error
   * channel when some problem occurs while parsing the file.
   */
  FileReader(bool warn = true);

  /**
   * \brief The FileReader destructor.
   */
  inline virtual ~FileReader() {}

  /**
   * \brief When true, warnings are emitted to stderr, otherwise, run
   * parse silently.
   */
  bool warn;

  /**
   * \brief Open the given filename (this reset the file state).
   *
   * \param filename The path of the file to open.
   *
   * \param type The type of biological sequence to read from the
   * given file. If not specified, then the type is set to
   * BiologicalSequence::UNKNOWN and will be automatically determined
   * after the first sequence have been fully processed.
   */
  void open(const std::string &filename,
            BiologicalSequence::BiologicalType type = BiologicalSequence::UNKNOWN);

  /**
   * \brief Close the current filename (if it is open, for sure!)
   */
  void close();

  /**
   * \brief Get the current file state.
   *
   * \return Returns the current state of this file reader.
   */
  inline State state() const {
    return _state;
  }

  /**
   * \brief Restore the file reader into the given state.
   *
   * \param s The state to sue to restore this FileReader.
   */
  void restore(const State &s);

  /**
   * \copydoc FileReader::State::filename()
   *
   * \note This is a wrapper for invoking state().filename().
   */
  inline std::string filename() const {
    return state().filename();
  }

  /**
   * \copydoc FileReader::State::line()
   *
   * \note This is a wrapper for invoking state().filename().
   */
  inline size_t line() const {
    return state().line();
  }

  /**
   * \copydoc FileReader::State::column()
   *
   * \note This is a wrapper for invoking state().filename().
   */
  inline size_t column() const {
    return state().column();
  }

  /**
   * \copydoc FileReader::State::nbSequences()
   *
   * \note This is a wrapper for invoking state().filename().
   */
  inline size_t nbSequences() const {
    return state().nbSequences();
  }

  /**
   * \copydoc FileReader::State::type()
   *
   * \note This is a wrapper for invoking state().filename().
   */
  inline BiologicalSequence::BiologicalType type() const {
    return state().type();
  }

  /**
   * \brief Computes the total number of sequences in the current
   * file.
   *
   * This may take a while since it requires to process all the file.
   *
   * \return Return the total number of sequences in the current file.
   */
  size_t computeTotalNumberOfSequences();

  /**
   * \brief Get the next biological sequence of the current opened
   * file.
   *
   * \return Returns the next biological sequence of the current
   * opened file. It returns the empty sequence with no description if
   * there is no more sequence in the opened file or if no file is
   * open.
   */
  BiologicalSequence nextSequence();

  /**
   * \brief Check if the file seems to be correct.
   *
   * The default is to check if the first meaningful character of the
   * file corresponds to the start of a sequence block.
   *
   * \return Returns true if the file format is handled by this
   * FileReader.
   */
  virtual bool isValidFormat();

};

#endif
/// Local Variables:
/// mode: c++
/// End:
