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

#ifndef __FASTQ_FILE_READER_H__
#define __FASTQ_FILE_READER_H__

#include <string>

#include "file_reader.h"

/**
 * \brief A FastqFileReader is a FileReader that can read Fastq
 * formatted files.
 *
 * In Fastq format, each sequence block has a header line then a
 * sequence body. The header is identified by the '@' character on the
 * first column of the first line of the block, until then end of this
 * line. The sequence body is followed by the IUPAC biological
 * sequence then by the quality sequence in Phred format.
 *
 * The biological and quality sequences are separated by a single line
 * starting with a '+' on the first column, optionally followed by the
 * sequence header description.
 *
 * The quality sequence has exactly one ASCII symbol (with code in
 * [33; 127[) by sequence symbol.
 *
 * There is no possibility of comment.
 *
 * Any invisible character (included space) is discarded. Any ASCII
 * character which is not in the IUPAC coding standard is simply
 * ignored for the biological sequence. Any ASCII character which is
 * not in the range [33;127[ for the quality sequence is ignored.
 */
class FastqFileReader: public FileReader {

private:

  /**
   * \copydoc FileReader::_isStartOfSequence()
   * In Fastq files, a start of sequence is denoted by a '@' character
   * located at the * beginning of a new line (when all quality
   * symbols of the * preceding sequence -- if any -- have been
   * processed).
   */
  virtual bool _isStartOfSequence();

  /**
   * \copybrief FileReader::_isEndOfSequenceBody()
   *
   * In Fastq files, the sequence body ends when a new line starting
   * with the `+` character is encountered. If the line contains
   * something else thant this `+` symbol, then it should the current
   * sequence description.
   *
   * \copydetails FileReader::_isEndOfSequenceBody()
   */
  virtual bool _isEndOfSequenceBody();

  /**
   * \copydoc FileReader::_gotoEndOfCurrentSequence()
   */
  virtual size_t _gotoEndOfCurrentSequence();

  /**
   * \copybrief FileReader::_parseSequenceQuality()
   *
   * This assume that the input file stream contains at least one
   * ASCII symbol (in range [33; 127[) by symbol in the sequence body.
   *
   * \param bs The biological sequence for which to set the quality
   * string.
   */
  virtual void _parseSequenceQuality(BiologicalSequence &bs);

public:

  /**
   * Builds a FastqFileReader with warning enabled (default) or
   * disabled if warn parameter is false.
   *
   * \param warn When true, warnings will be printed on standard error
   * channel when some problem occurs while parsing the file.
   */
  FastqFileReader(bool warn = true);

};

#endif
/// Local Variables:
/// mode: c++
/// End:
