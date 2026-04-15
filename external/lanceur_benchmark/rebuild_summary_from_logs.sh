#!/usr/bin/env bash
# Reconstitue summary.tsv à partir des fichiers logs/*.log et bench/*.tsv
# déjà présents dans un dossier de résultats. Utile après avoir corrigé
# les regex d'extraction sans vouloir relancer tous les benchmarks.
#
# Usage: ./rebuild_summary_from_logs.sh <results_dir>
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <results_dir>" >&2
  exit 1
fi

OUTDIR="$1"
LOGS="$OUTDIR/logs"
BENCH="$OUTDIR/bench"
SUMMARY="$OUTDIR/summary.tsv"

if [ ! -d "$LOGS" ] || [ ! -d "$BENCH" ]; then
  echo "Missing logs/ or bench/ under $OUTDIR" >&2
  exit 2
fi

extract_stat_from_log() {
  local logfile="$1"
  local label="$2"
  local value
  value=$(grep -iE "$label" "$logfile" | tail -n 1 | sed -E 's/.*: *([0-9]+).*/\1/' || true)
  if [ -z "$value" ]; then value="NA"; fi
  printf '%s' "$value"
}

extract_bench_value() {
  local benchfile="$1"
  local phase="$2"
  local column="$3"
  if [ ! -f "$benchfile" ]; then printf 'NA'; return; fi
  local line
  line=$(grep -E "^${phase}[[:space:]]" "$benchfile" | tail -n 1 || true)
  if [ -z "$line" ]; then printf 'NA'; return; fi
  if [ "$column" = "time" ]; then
    printf '%s\n' "$line" | tr '\t' ' ' | cut -d' ' -f2
  else
    printf '%s\n' "$line" | tr '\t' ' ' | cut -d' ' -f3
  fi
}

printf 'method\trun\tk\treads_read\trejected_N\tmapped\tunique_exact\tvariation\tpartial\tunmapped\tbench_total_s\tbench_total_rss_kb\n' > "$SUMMARY"

for f in "$LOGS"/*.log; do
  base=$(basename "$f" .log)
  # Ignore les logs bowtie2/bwa qui ont leur propre format
  case "$base" in
    bowtie2*|bwa*) continue ;;
  esac
  method=$(echo "$base" | cut -d'_' -f1)
  run=$(echo "$base" | cut -d'_' -f2)
  k=$(echo "$base" | cut -d'_' -f3 | sed 's/k//')
  bench="$BENCH/${method}_${run}_k${k}.tsv"

  reads_read=$(extract_stat_from_log "$f" '^[[:space:]]*reads read')
  rejected_N=$(extract_stat_from_log "$f" '^[[:space:]]*rejected \(N\)')
  mapped=$(extract_stat_from_log "$f" '^[[:space:]]*mapped[[:space:]]*:')
  unique_exact=$(extract_stat_from_log "$f" '^[[:space:]]*unique exact')
  variation=$(extract_stat_from_log "$f" '^[[:space:]]*variation')
  partial=$(extract_stat_from_log "$f" '^[[:space:]]*partial')
  unmapped=$(extract_stat_from_log "$f" '^[[:space:]]*unmapped')
  bench_total_s=$(extract_bench_value "$bench" 'TOTAL' 'time')
  bench_total_rss_kb=$(extract_bench_value "$bench" 'TOTAL' 'rss')

  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' \
    "$method" "$run" "$k" "$reads_read" "$rejected_N" "$mapped" \
    "$unique_exact" "$variation" "$partial" "$unmapped" \
    "$bench_total_s" "$bench_total_rss_kb" >> "$SUMMARY"
done
echo "Rebuilt: $SUMMARY"
