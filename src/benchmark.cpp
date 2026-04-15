/*****************************************************************************
* Copyright 2025-2026 -- Projet HAU803I                                      *
*                                                                            *
******************************************************************************
*                                                                            *
* Implémentation du BenchmarkRecorder.                                       *
*                                                                            *
* Méthodologie de mesure mémoire (important pour le rapport) :              *
*                                                                            *
*   La première version de ce code utilisait getrusage(RUSAGE_SELF).ru_maxrss*
*   pour mesurer la consommation mémoire. Le problème est que ru_maxrss est  *
*   le PIC HISTORIQUE du processus depuis son lancement : sa valeur est      *
*   monotone croissante et ne permet donc pas de mesurer la consommation    *
*   incrémentale d'une phase. Concrètement, si la phase A alloue 100 Mo et  *
*   les libère, et que la phase B alloue 50 Mo, ru_maxrss à la fin de B     *
*   vaut toujours 100 Mo (le pic historique), ce qui ne reflète pas le      *
*   coût réel de B.                                                          *
*                                                                            *
*   On utilise désormais /proc/self/status qui expose deux champs utiles :  *
*     - VmRSS : mémoire résidente INSTANTANÉE (peut diminuer)              *
*     - VmHWM : pic historique (équivalent de ru_maxrss)                    *
*   On enregistre les deux à la fin de chaque phase, plus le delta          *
*   VmRSS(fin) - VmRSS(début) qui donne la variation nette pendant la       *
*   phase.                                                                   *
*                                                                            *
*   Cette méthode permet d'obtenir par phase une valeur INTERPRÉTABLE :     *
*     - rss_end   : mémoire en usage juste après la phase                  *
*     - hwm_end   : pic jamais dépassé depuis le début                     *
*     - rss_delta : coût net de la phase (positif = alloue, négatif =      *
*                   libère plus qu'elle n'alloue)                           *
*                                                                            *
*****************************************************************************/

#include "benchmark.h"

#include <sys/resource.h>
#include <sys/time.h>

#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

BenchmarkRecorder::BenchmarkRecorder()
  : _phases(), _total_start(0.0), _phase_start(0.0),
    _phase_start_rss(0), _running(false)
{}

double BenchmarkRecorder::_now() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec + (tv.tv_usec / 1000000.0);
}

// Parse /proc/self/status et retourne la valeur en kB pour le champ
// demandé ("VmRSS" ou "VmHWM"). Format typique :
//   VmRSS:     164432 kB
// Retourne 0 si le fichier n'existe pas (non-Linux) ou si le champ
// est introuvable.
long BenchmarkRecorder::_readProcStatus(const char *field) {
  std::ifstream f("/proc/self/status");
  if (!f.is_open()) {
    return 0;
  }
  const size_t flen = std::strlen(field);
  std::string line;
  while (std::getline(f, line)) {
    if (line.size() > flen + 1
        && line.compare(0, flen, field) == 0
        && line[flen] == ':') {
      long value = 0;
      std::istringstream iss(line.substr(flen + 1));
      iss >> value;
      return value;
    }
  }
  return 0;
}

long BenchmarkRecorder::_currentRssKb() {
  return _readProcStatus("VmRSS");
}

long BenchmarkRecorder::_currentHwmKb() {
  // Tentative principale : /proc/self/status champ VmHWM (Linux standard).
  long hwm = _readProcStatus("VmHWM");
  if (hwm > 0) {
    return hwm;
  }
  // Fallback : getrusage().ru_maxrss. Ce champ donne lui aussi le pic
  // historique, utile quand /proc/self/status n'expose pas VmHWM (kernels
  // très minimaux, environnements conteneurisés, systèmes non-Linux).
  // Unité de ru_maxrss : kB sur Linux, B sur macOS/BSD. On vise Linux.
  struct rusage usage;
  if (getrusage(RUSAGE_SELF, &usage) == 0) {
    return usage.ru_maxrss;
  }
  return 0;
}

void BenchmarkRecorder::start() {
  _phases.clear();
  _total_start = _now();
  _phase_start = _total_start;
  _phase_start_rss = _currentRssKb();
  _running = true;
}

void BenchmarkRecorder::startPhase() {
  if (!_running) {
    start();
    return;
  }
  _phase_start = _now();
  _phase_start_rss = _currentRssKb();
}

void BenchmarkRecorder::stopPhase(const std::string &name) {
  if (!_running) {
    return;
  }
  const double now = _now();
  const long rss_end = _currentRssKb();
  const long hwm_end = _currentHwmKb();
  const long delta = rss_end - _phase_start_rss;
  _phases.push_back(BenchmarkPhase(name,
                                   now - _phase_start,
                                   rss_end,
                                   hwm_end,
                                   delta));
  _phase_start = now;
  _phase_start_rss = rss_end;
}

const std::vector<BenchmarkPhase> &BenchmarkRecorder::phases() const {
  return _phases;
}

double BenchmarkRecorder::totalWallSeconds() const {
  if (!_running) {
    return 0.0;
  }
  double total = 0.0;
  for (size_t i = 0; i < _phases.size(); ++i) {
    total += _phases[i].wall_seconds;
  }
  return total;
}

long BenchmarkRecorder::peakHwmKb() const {
  long peak = 0;
  for (size_t i = 0; i < _phases.size(); ++i) {
    if (_phases[i].hwm_end_kb > peak) {
      peak = _phases[i].hwm_end_kb;
    }
  }
  return peak;
}

void BenchmarkRecorder::writeTSV(std::ostream &os) const {
  // 5 colonnes :
  //   - wall_seconds : durée wall-clock de la phase
  //   - rss_end_kb   : mémoire résidente instantanée à la fin de la phase
  //   - hwm_end_kb   : pic historique (VmHWM) à la fin de la phase
  //   - rss_delta_kb : variation de RSS pendant la phase (peut être < 0)
  os << "phase\twall_seconds\trss_end_kb\thwm_end_kb\trss_delta_kb\n";
  for (size_t i = 0; i < _phases.size(); ++i) {
    os << _phases[i].name << '\t'
       << std::fixed << std::setprecision(6) << _phases[i].wall_seconds << '\t'
       << _phases[i].rss_end_kb << '\t'
       << _phases[i].hwm_end_kb << '\t'
       << _phases[i].rss_delta_kb << '\n';
  }
  long last_rss = _phases.empty() ? 0 : _phases.back().rss_end_kb;
  os << "TOTAL\t"
     << std::fixed << std::setprecision(6) << totalWallSeconds() << '\t'
     << last_rss << '\t'
     << peakHwmKb() << '\t'
     << 0 << '\n';
}

void BenchmarkRecorder::printSummary(std::ostream &os) const {
  os << "[ngs_mapper] === BENCHMARK ===" << std::endl;
  os << "  (rss_end = VmRSS instantane fin de phase ; "
     << "hwm_end = pic historique VmHWM ; "
     << "delta = rss_end - rss_start)" << std::endl;
  for (size_t i = 0; i < _phases.size(); ++i) {
    os << "  " << _phases[i].name
       << " : " << std::fixed << std::setprecision(3)
       << _phases[i].wall_seconds << " s"
       << " ; rss_end=" << _phases[i].rss_end_kb << " kB"
       << " ; hwm_end=" << _phases[i].hwm_end_kb << " kB"
       << " ; delta=" << _phases[i].rss_delta_kb << " kB"
       << std::endl;
  }
  os << "  TOTAL"
     << " : " << std::fixed << std::setprecision(3)
     << totalWallSeconds() << " s"
     << " ; peak_hwm=" << peakHwmKb() << " kB"
     << std::endl;
}
