#!/usr/bin/env bash
set -euo pipefail

# Run ngs_mapper for multiple k values and both index methods (suffix array and hash index),
# store mapping output, benchmark output, raw logs, and a compact summary table.
#
# Usage:
#   ./run_k_sweep.sh <ngs_mapper_path> <reference.fasta> <reads.fastq> <output_dir> [k1 k2 ...]
#
# Example:
#   ./run_k_sweep.sh ./ngs_mapper ../data/Ref.fasta ../data/run4.fastq results_k 21 17 15 13 11

if [[ $# -lt 4 ]]; then
  echo "Usage: $0 <ngs_mapper_path> <reference.fasta> <reads.fastq> <output_dir> [k1 k2 ...]" >&2
  exit 1
fi

NGS_MAPPER="$1"
REFERENCE="$2"
READS="$3"
OUTDIR="$4"
shift 4

if [[ $# -eq 0 ]]; then
  K_VALUES=(21 17 15 13 11 10)
else
  K_VALUES=("$@")
fi

if [[ ! -x "$NGS_MAPPER" ]]; then
  echo "ERROR: '$NGS_MAPPER' is not executable" >&2
  exit 1
fi

if [[ ! -f "$REFERENCE" ]]; then
  echo "ERROR: reference file '$REFERENCE' not found" >&2
  exit 1
fi

if [[ ! -f "$READS" ]]; then
  echo "ERROR: reads file '$READS' not found" >&2
  exit 1
fi

mkdir -p "$OUTDIR"/{mapping,bench,logs}
SUMMARY_TSV="$OUTDIR/summary.tsv"

printf "method\tk\treads_read\trejected_N\tmapped\tunique_exact\tvariation\tpartial\tunmapped\tbench_total_s\tbench_total_rss_kb\n" > "$SUMMARY_TSV"

extract_stat() {
  local pattern="$1"
  local file="$2"
  awk -F': *' -v pat="$pattern" '$0 ~ pat {gsub(/^[[:space:]]+|[[:space:]]+$/, "", $2); print $2; exit}' "$file"
}

extract_bench_total() {
  local file="$1"
  awk -F'\t' '$1 == "TOTAL" {print $2 "\t" $3}' "$file"
}

run_one() {
  local method="$1"
  local k="$2"

  local method_flag=""
  if [[ "$method" == "hash" ]]; then
    method_flag="--hash-index"
  fi

  local prefix="${method}_k${k}"
  local mapping_file="$OUTDIR/mapping/${prefix}.tsv"
  local bench_file="$OUTDIR/bench/${prefix}.tsv"
  local log_file="$OUTDIR/logs/${prefix}.log"

  echo "[run_k_sweep] method=$method k=$k"

  "$NGS_MAPPER" \
    $method_flag \
    --benchmark \
    --benchmark-file "$bench_file" \
    -k "$k" \
    -O "$mapping_file" \
    -f "$REFERENCE" \
    "$READS" \
    > /dev/null 2> "$log_file"

  local reads_read rejected mapped unique_exact variation partial unmapped
  reads_read=$(extract_stat "^[[:space:]]*reads read" "$log_file")
  rejected=$(extract_stat "^[[:space:]]*rejected \(N\)" "$log_file")
  mapped=$(extract_stat "^[[:space:]]*mapped[[:space:]]*:" "$log_file")
  unique_exact=$(extract_stat "^[[:space:]]*unique exact" "$log_file")
  variation=$(extract_stat "^[[:space:]]*variation" "$log_file")
  partial=$(extract_stat "^[[:space:]]*partial" "$log_file")
  unmapped=$(extract_stat "^[[:space:]]*unmapped" "$log_file")

  local bench_total_s bench_total_rss_kb
  read -r bench_total_s bench_total_rss_kb < <(extract_bench_total "$bench_file")

  printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n" \
    "$method" "$k" "$reads_read" "$rejected" "$mapped" "$unique_exact" \
    "$variation" "$partial" "$unmapped" "$bench_total_s" "$bench_total_rss_kb" \
    >> "$SUMMARY_TSV"
}

for method in sa hash; do
  for k in "${K_VALUES[@]}"; do
    run_one "$method" "$k"
  done
done

echo
printf "[run_k_sweep] done. Summary: %s\n" "$SUMMARY_TSV"
printf "[run_k_sweep] mapping files: %s/mapping\n" "$OUTDIR"
printf "[run_k_sweep] benchmark files: %s/bench\n" "$OUTDIR"
printf "[run_k_sweep] logs: %s/logs\n" "$OUTDIR"
