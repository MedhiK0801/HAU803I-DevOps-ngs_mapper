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

#include "settings.h"

#include <optionparser.h>

#include <map>
#include <string>
#include <string.h> // Pour strdup()
#include <vector>

using namespace std;

// Les identifiants des options que le programme doit gérer.
enum _OptionIndex {
  _UNKNOWN_OPT,             // Toujours avoir l'option qui n'existe pas
                            // mais qui n'existe
  _HELP_OPT,                // Bien évidemment, on veut une option pour
                            // l'affichage de l'aide
  _VERSION_OPT,             // Il est fondamental que les programmes
                            // soient versionnés
  _VERBOSITY_OPT,           // Le programme peut gérer plusieurs niveaux
                            // de verbosité.
  _REFERENCE_FILENAME_OPT,  // On utilise un fichier pour définir la ou
                            // les séquences de référence
  _KMER_LENGTH_OPT,         // On va utiliser des k-mers, il faut donc
                            // pouvoir définir leur longueur
  _SEQUENCE_TYPE_OPT,       // On pourra forcer le type de séquence (ADN
                            // strict, ADN étendu, ARN strict, ...)
  _OUTPUT_FILENAME_OPT,     // On utilise un fichier pour enregistrer
                            // les résultats des calculs
  _FORCE_OVERWRITE_OPT      // Force l'écrasement d'un fichier existant
};

string tolower(const string &s) {
  string r = s;
  for (size_t i = 0; i < r.size(); ++i) {
    r[i] = tolower(r[i]);
  }
  return r;
}

string _verbosityLevel2string(Settings::VerbosityLevel level) {
  string l;
  switch (level) {
  case Settings::VERBOSITY_LEVEL_QUIET:
    l = "quiet";
    break;
  case Settings::VERBOSITY_LEVEL_ERROR:
    l = "error";
    break;
  case Settings::VERBOSITY_LEVEL_WARN:
    l = "warn";
    break;
  case Settings::VERBOSITY_LEVEL_INFO:
    l = "info";
    break;
  case Settings::VERBOSITY_LEVEL_DEBUG:
    l = "debug";
    break;
  }
  return l;
}


Settings::VerbosityLevel _string2verbosityLevel(const string &level) {
  string _l = tolower(level);
  Settings::VerbosityLevel l;
  if (_l == "quiet") {
    l = Settings::VERBOSITY_LEVEL_QUIET;
  } else if (_l == "error") {
    l = Settings::VERBOSITY_LEVEL_ERROR;
  } else if (_l == "warning") {
    l = Settings::VERBOSITY_LEVEL_WARN;
  } else if (_l == "info") {
    l = Settings::VERBOSITY_LEVEL_INFO;
  } else if (_l == "debug") {
    l = Settings::VERBOSITY_LEVEL_DEBUG;
  } else {
    string msg = "The given verbosity level (";
    msg += _l;
    msg += ") is unknown.\n";
    msg += "Available levels are: 'quiet', 'error', 'warning', 'info' and 'debug'.";
    throw msg;
  }
  return l;
}

string _biologicalSequenceType2string(BiologicalSequence::BiologicalType type) {
  string t;
  switch (type) {
  case BiologicalSequence::STRICT_DNA:
    t = "strict-dna";
    break;
  case BiologicalSequence::EXTENDED_DNA:
    t = "extended-dna";
    break;
  case BiologicalSequence::STRICT_RNA:
    t = "strict-rna";
    break;
  case BiologicalSequence::EXTENDED_RNA:
    t = "extended-rna";
    break;
  case BiologicalSequence::AMINO_ACID:
    t = "amino-acid";
    break;
  default:
    t = "unknown";
  }
  return t;
}

BiologicalSequence::BiologicalType _string2biologicalSequenceType(const string &type) {
  string _t = tolower(type);
  BiologicalSequence::BiologicalType t;
  if (_t == "dna") {
    t = BiologicalSequence::STRICT_DNA;
  } else if (_t == "strict-dna") {
    t = BiologicalSequence::STRICT_DNA;
  } else if (_t == "extended-dna") {
    t = BiologicalSequence::EXTENDED_DNA;
  } else if (_t == "strict-rna") {
    t = BiologicalSequence::STRICT_RNA;
  } else if (_t == "extended-rna") {
    t = BiologicalSequence::EXTENDED_RNA;
  } else if (_t == "amino-acid") {
    t = BiologicalSequence::AMINO_ACID;
  } else {
    string msg = "The given biological sequence type (";
    msg += type;
    msg += ") is unknown.\n";
    msg += "Available types are: 'strict-dna', 'extended-dna', 'strict-rna', 'extended-rna' and 'amino-acid'.";
    throw msg;
  }
  return t;
}


// Un type "maison" pour permettre de substituer des marqueurs dans
// l'aide affichée par optionparser.
//
// L'idée est de définir des motifs de la forme @MOTIF@ et de le
// remplacer par son équivalent
typedef map<string, string> PatternReplacements;

// Copier-coller de la documentation de optionparser.h
struct Arg: public option::Arg
{
  static void printError(const char* msg1, const option::Option& opt, const char* msg2)
  {
    fprintf(stderr, "ERROR: %s", msg1);
    fwrite(opt.name, opt.namelen, 1, stderr);
    fprintf(stderr, "%s", msg2);
  }
  static option::ArgStatus Unknown(const option::Option& option, bool msg)
  {
    if (msg) printError("Unknown option '", option, "'\n");
    return option::ARG_ILLEGAL;
  }
  static option::ArgStatus Required(const option::Option& option, bool msg)
  {
    if (option.arg != 0)
      return option::ARG_OK;
    if (msg) printError("Option '", option, "' requires an argument\n");
    return option::ARG_ILLEGAL;
  }
  static option::ArgStatus NonEmpty(const option::Option& option, bool msg)
  {
    if (option.arg != 0 && option.arg[0] != 0)
      return option::ARG_OK;
    if (msg) printError("Option '", option, "' requires a non-empty argument\n");
    return option::ARG_ILLEGAL;
  }
  static option::ArgStatus Numeric(const option::Option& option, bool msg)
  {
    char* endptr = 0;
    if (option.arg != 0 && strtol(option.arg, &endptr, 10)){};
    if (endptr != option.arg && *endptr == 0)
      return option::ARG_OK;
    if (msg) printError("Option '", option, "' requires a numeric argument\n");
    return option::ARG_ILLEGAL;
  }
};

// La description des différentes options
static option::Descriptor _usage[] = {
  // Prologue
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "This is @PROGNAME@ version @VERSION@" },
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "Usage: @PROGNAME@ [options] <file1> [<file2> ... <file_n>]" },
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "\n"
    "The @PROGNAME@ program try to map biological sequences from the input"
    " files on some reference sequences by using a k-mer approach (factors"
    " having length k).\n" },
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "\nThis program was compiled on @DATE@ @TIME@" },
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "\nStandard Options:" },
  // Gestion du niveau de verbosité
  { _VERBOSITY_OPT,                     -1,  "", "verbosity", Arg::NonEmpty,
    "  \t   --verbosity <level>"
    "  \tSet the verbosity level to the given one (valid levels are:"
    " 'quiet', 'error', 'warning', 'info', 'debug'). Default level is"
    " 'info'." },
  { _VERBOSITY_OPT,  Settings::VERBOSITY_LEVEL_QUIET, "Q",     "quiet", Arg::None,
    "  \t-Q|--quiet"
    "  \tRun silently (shortcut for --verbosity=quiet)." },
  { _VERBOSITY_OPT,  Settings::VERBOSITY_LEVEL_ERROR,  "",   "no-warn", Arg::None,
    "  \t   --no-warn"
    "  \tSuppress warnings (shortcut for --verbosity=error)." },
  { _VERBOSITY_OPT,   Settings::VERBOSITY_LEVEL_WARN,  "",      "warn", Arg::None,
    "  \t   --warn"
    "  \tShow only warnings and errors (shortcut for --verbosity=warn)." },
  { _VERBOSITY_OPT,   Settings::VERBOSITY_LEVEL_INFO,  "",      "info", Arg::None,
    "  \t   --info"
    "  \tShow only warnings and errors (shortcut for --verbosity=info)." },
  { _VERBOSITY_OPT,  Settings::VERBOSITY_LEVEL_DEBUG,  "",     "debug", Arg::None,
    "  \t   --debug"
    "  \tShow only warnings and errors (shortcut for --verbosity=debug)." },
  // Options spécifiques
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "\nSpecific Options:" },
  { _REFERENCE_FILENAME_OPT, 0, "f", "reference-file", Arg::NonEmpty,
    "  \t-f|--reference-file"
    "  \tFile containing the reference sequences (this option can be"
    " provided several times)." },
  { _KMER_LENGTH_OPT,        0, "k",       "kmer-len", Arg::Numeric,
    "  \t-k|--kmer-len <value>"
    "  \tLength of the k-mers (i.e., the value k). Default is 21." },
  { _OUTPUT_FILENAME_OPT,    0, "o",         "output", Arg::NonEmpty,
    "  \t-o|--output <filename>"
    "  \tThe name of the output file to produce. If the file already"
    " exists, the program will abort without overwriting the existing"
    " file unless the --force-overwrite option is provided." },
  { _OUTPUT_FILENAME_OPT,    1, "O",      "overwrite", Arg::NonEmpty,
    "  \t-O|--overwrite <filename>"
    "  \tThe name of the output file to produce. If the file already"
    " exists, it will be overwritten (shortcut for '--force-overwrite"
    " --output <filename>')" },
  { _FORCE_OVERWRITE_OPT,    0, "f", "force-overwrite", Arg::None,
    "  \t-f|--force-overwrite"
    "  \tIf provided, the output filename will be overwritten if it"
    " exists. This option is implied with the --overwrite option is given." },
  // Options ultra spécifiques
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "\nVery Specific Options:" },
  { _SEQUENCE_TYPE_OPT, BiologicalSequence::UNKNOWN,     "t", "sequence-type", Arg::NonEmpty,
    "  \t-t|--sequence-type <type>"
    "  \tThe type of sequences to deal with (available values are:"
    " 'strict-dna', 'extended-dna', 'strict-rna', 'extended-rna',"
    " 'amino-acid'). If this option is not specified, the type is"
    " determined by the content of first sequence of the file." },
  { _SEQUENCE_TYPE_OPT, BiologicalSequence::STRICT_DNA,   "", "strict-dna", Arg::None,
    "  \t   --strict-dna"
    "  \tUse strict DNA IUPAC nomenlature for file content (shortcut for"
    " --sequence_type=strict-dna)." },
  { _SEQUENCE_TYPE_OPT, BiologicalSequence::EXTENDED_DNA, "",        "dna", Arg::None,
    "  \t   --dna"
    "  \tUse extended DNA IUPAC nomenlature for file content (shortcut for"
    " --sequence_type=extended-dna)." },
  { _SEQUENCE_TYPE_OPT, BiologicalSequence::STRICT_RNA,   "", "strict-rna", Arg::None,
    "  \t   --strict-rna"
    "  \tUse strict RNA IUPAC nomenlature for file content (shortcut for"
    " --sequence_type=strict-rna)." },
  { _SEQUENCE_TYPE_OPT, BiologicalSequence::EXTENDED_RNA, "",        "rna", Arg::None,
    "  \t   --rna"
    "  \tUse extended RNA IUPAC nomenlature for file content (shortcut for"
    " --sequence_type=extended-rna)." },
  { _SEQUENCE_TYPE_OPT, BiologicalSequence::AMINO_ACID,   "", "amino-acid", Arg::None,
    "  \t   --amino-acid"
    "  \tUse amino acid IUPAC nomenlature for file content (shortcut for"
    " --sequence_type=amino-acid)." },
  // Informations générales
  { _UNKNOWN_OPT, 0, "", "", Arg::Unknown,
    "\nGetting General Informations:" },
  { _HELP_OPT,    0, "h",    "help", Arg::None,
    "  \t-h|--help"
    "  \tPrint informations and program help (whatever the verbosity"
    " level), then exit." },
  { _VERSION_OPT, 0, "V", "version", Arg::None,
    "  \t-V|--version"
    "  \tPrint version (whatever the verbosity level), then exit." },
  // Épilogue
  { _UNKNOWN_OPT, 0, "",  "", Arg::None,
    "\nExamples:\n"
    "  @PROGNAME@ --verbosity=warn --output=my_output_file.txt --reference=my_reference.fasta --sequence-type=dna --kmer-len 21 my_reads1.fastq my_reads2.fastq\n"
    "  @PROGNAME@ --warn --o my_output_file.txt -f my_reference.fasta --dna -k 21 my_reads1.fastq my_reads2.fastq\n"
    "  @PROGNAME@ --help\n"
    "  @PROGNAME@ --version\n" },
  { _UNKNOWN_OPT, 0, "",  "", Arg::None,
    "\nThank you for using @PROGNAME@." },
  {0,0,0,0,0,0}
};

void _updateHelpMessage(const PatternReplacements &pattern_replacements) {
  size_t i = 0;
  while (_usage[i].index ||
         _usage[i].type ||
         _usage[i].shortopt ||
         _usage[i].longopt ||
         _usage[i].check_arg ||
         _usage[i].help) {
    if (_usage[i].help) {
      string tmp(_usage[i].help);
      for (PatternReplacements::const_iterator it = pattern_replacements.begin();
           it != pattern_replacements.end();
           ++it) {
        size_t start_pos = 0;
        while ((start_pos = tmp.find(it->first, start_pos)) != std::string::npos) {
          tmp.replace(start_pos, it->first.length(), it->second);
        }
      }
      _usage[i].help = strdup(tmp.c_str());
    }
    ++i;
  }
}

Settings::Settings():
  _initialized(false),
  verbosity(VERBOSITY_LEVEL_INFO),
  reference_filenames(),
  query_filenames(),
  kmer_length(21),
  sequence_type(BiologicalSequence::UNKNOWN),
  force_overwrite(false) {
}

Settings *_settings = NULL;

const Settings &Settings::getInstance() {
  if (!_settings || !_settings->_initialized) {
    throw "The settings are not initialized. Please signal this bug to the authors of this program.";
  }
  return *_settings;
}

void Settings::init(int argc, char** argv) {
  // This instance is initialized once and will be automatically
  // destroyed at exit)
  static Settings _real_settings;
  _settings = &_real_settings;
  if (_settings->_initialized) return;

  PatternReplacements pattern_replacements;
  pattern_replacements["@DATE@"] = __DATE__;
  pattern_replacements["@TIME@"] = __TIME__;
  pattern_replacements["@VERSION@"] = "0.0.0";
  pattern_replacements["@PROGNAME@"] = basename(argv[0]);

  // On décale le pointeur vers les arguments d'un cran pour passer le
  // nom du programme et on décrémente donc le compteur d'arguments en
  // conséquence. C'est ce qui est attendu par la librairie
  // `optionparser`.
  ++argv;
  --argc;

  option::Stats  stats(true, _usage, argc, argv);
  option::Option *options = new option::Option[stats.options_max];
  option::Option *buffer = new option::Option[stats.buffer_max];
  option::Parser parse(_usage, argc, argv, options, buffer);

  _updateHelpMessage(pattern_replacements);

  if (parse.error()) {
    option::printUsage(cerr, _usage);
    cerr << "*** ERROR ***" << endl;
    cerr << "Unable to process command line options" << endl;
    terminate();
  }

  // Traitement de l'option d'aide
  if (options[_HELP_OPT] || argc == 0) {
    option::printUsage(cerr, _usage);
    exit(EXIT_FAILURE);
  }

  // Traitement de l'option de version
  if (options[_VERSION_OPT]) {
    cerr << pattern_replacements["@PROGNAME@"] << " v. " << pattern_replacements["@VERSION@"] << endl
         << "[compiled on " << pattern_replacements["@DATE@"]
         << " " << pattern_replacements["@TIME@"] << "]" << endl
         << endl;
    exit(EXIT_SUCCESS);
  }

  // Traitement des options de verbosité
  if (options[_VERBOSITY_OPT]) {
    string level;
    switch (options[_VERBOSITY_OPT].last()->type()) {
    case -1: {
      level = options[_VERBOSITY_OPT].last()->arg;
      break;
    }
    case VERBOSITY_LEVEL_QUIET:
      level = "quiet";
      break;
    case VERBOSITY_LEVEL_WARN:
      level = "warn";
      break;
    case VERBOSITY_LEVEL_INFO:
      level = "info";
      break;
    case VERBOSITY_LEVEL_DEBUG:
      level = "debug";
      break;
    default:
      cerr << "BUG: This case should never happen!\n"
           << "(verbosity level option type is " << options[_VERBOSITY_OPT].last()->type() << ")"
           << endl;
      terminate();
    }
    try {
      _settings->verbosity = _string2verbosityLevel(level);
    } catch (string msg) {
      option::printUsage(cerr, _usage);
      cerr << "*** ERROR ***" << endl;
      cerr << msg << endl;
      exit(EXIT_FAILURE);
    }
  }

  // Traitement des fichier de séquences de référence
  if (!options[_REFERENCE_FILENAME_OPT]) {
    option::printUsage(cerr, _usage);
    cerr << "*** ERROR ***" << endl;
    cerr << "Error: At least one reference filename must be provided" << endl;
    exit(EXIT_FAILURE);
  }
  for (option::Option *opt = options[_REFERENCE_FILENAME_OPT];
       opt;
       opt = opt->next()) {
    _settings->reference_filenames.push_back(opt->arg);
  }

  // Traitement de la taille des k-mers
  if (options[_KMER_LENGTH_OPT]) {
    _settings->kmer_length = strtoul(options[_KMER_LENGTH_OPT].arg, NULL, 10);
  }

  // Traitement du type de séquence attendu
  if (options[_SEQUENCE_TYPE_OPT]) {
    string type;
    switch (options[_SEQUENCE_TYPE_OPT].last()->type()) {
    case BiologicalSequence::UNKNOWN:
      type = options[_SEQUENCE_TYPE_OPT].last()->arg;
      break;
    case BiologicalSequence::STRICT_DNA:
      type = "strict-dna";
      break;
    case BiologicalSequence::EXTENDED_DNA:
      type = "extended-dna";
      break;
    case BiologicalSequence::STRICT_RNA:
      type = "strict-rna";
      break;
    case BiologicalSequence::EXTENDED_RNA:
      type = "extended-rna";
      break;
    case BiologicalSequence::AMINO_ACID:
      type = "amino-acid";
      break;
    default:
      cerr << "BUG: This case should never happen!\n"
           << "(sequence type option is " << options[_SEQUENCE_TYPE_OPT].last()->type() << ")"
           << endl;
      terminate();
    }
    try {
      _settings->sequence_type = _string2biologicalSequenceType(type);
    } catch (string msg) {
      option::printUsage(cerr, _usage);
      cerr << "*** ERROR ***" << endl;
      cerr << msg << endl;
      exit(EXIT_FAILURE);
    }
  }

  if (options[_FORCE_OVERWRITE_OPT]) {
    _settings->force_overwrite = true;
  }

  // Traitement du type de séquence attendu
  if (options[_OUTPUT_FILENAME_OPT]) {
    if (options[_OUTPUT_FILENAME_OPT].last()->type() == 1) {
      _settings->force_overwrite = true;
    }
    _settings->output_filename = options[_OUTPUT_FILENAME_OPT].last()->arg;
  }

  const char **extra_args = parse.nonOptions();
  size_t nb_extra_args = parse.nonOptionsCount();

  for (size_t i = 0; i < nb_extra_args; ++i) {
    _settings->query_filenames.push_back(extra_args[i]);
  }

  delete [] options;
  delete [] buffer;

  _settings->_initialized = true;

}

void Settings::print(ostream &os) const {
  if (_initialized) {
    os << "Settings are:\n"
       << " - verbosity level: " << _verbosityLevel2string(verbosity)  << "\n"
       << " - kmer-length: " << kmer_length << "\n"
       << " - sequence type: " << _biologicalSequenceType2string(sequence_type) << "\n"
       << " - output filename: '" << output_filename << "'"
       << " [" << (force_overwrite ? "existing file will be overwritten" : "abort if file exists") << "]\n"
       << " - reference filename(s):\n";
    for (vector<string>::const_iterator it = reference_filenames.begin();
         it != reference_filenames.end();
         ++it) {
      os << "   - '" << *it << "'\n";
    }
    os << " - query file(s):\n";
    for (vector<string>::const_iterator it = query_filenames.begin();
         it != query_filenames.end();
         ++it) {
      os << "   - '" << *it << "'\n";
    }
    os << endl;
  } else {
    os << "Settings are not yet initialized." << endl;
  }
}
