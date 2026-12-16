"""Coleta amostras de jitter (TIM2 Input Capture) da NUCLEO-H723ZG #2 via serial."""

import argparse
import csv
import pathlib
import sys
import time

import numpy as np
import serial


def collect(port: str, baud: int, count: int, warmup: int, out_path: pathlib.Path, reset: bool) -> None:
    out_path.parent.mkdir(parents=True, exist_ok=True)
    total_needed = count + warmup
    rows: list[tuple[int, float, float]] = []

    with serial.Serial(port, baudrate=baud, timeout=1.0) as ser:
        ser.reset_input_buffer()
        if reset:
            ser.write(b"r")
            time.sleep(0.1)
            ser.reset_input_buffer()

        print(f"Conectado a {port} ({baud} baud). Aguardando {total_needed} bordas...")
        while len(rows) < total_needed:
            raw = ser.readline().decode("ascii", errors="ignore").strip()
            if not raw or raw.startswith("#") or raw.startswith("idx"):
                if raw.startswith("# OVERFLOW"):
                    print(f"[AVISO] {raw}", file=sys.stderr)
                continue
            parts = raw.split(",")
            if len(parts) != 3:
                continue
            try:
                idx = int(parts[0])
                dt_us = float(parts[1])
                jitter_us = float(parts[2])
            except ValueError:
                continue
            rows.append((idx, dt_us, jitter_us))
            if len(rows) % 1000 == 0:
                print(f"  coletadas {len(rows)}/{total_needed} amostras...")

    kept = rows[warmup:]
    with out_path.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["idx", "dt_us", "jitter_us"])
        for new_idx, (_, dt_us, jitter_us) in enumerate(kept):
            writer.writerow([new_idx, f"{dt_us:.3f}", f"{jitter_us:+.3f}"])

    j = np.array([r[2] for r in kept], dtype=np.float64)
    abs_j = np.abs(j)
    print(f"\nArquivo salvo: {out_path} ({len(j)} ciclos validos, descartados {warmup} iniciais)")
    print(f"  min(J_k)   = {j.min():+.3f} us")
    print(f"  max(J_k)   = {j.max():+.3f} us")
    print(f"  max|J_k|   = {abs_j.max():.3f} us")
    print(f"  media      = {j.mean():+.3f} us")
    print(f"  desvio pad = {j.std(ddof=1):.3f} us")
    print(f"  p99 |J_k|  = {np.percentile(abs_j, 99.0):.3f} us")
    print(f"  p99.9|J_k| = {np.percentile(abs_j, 99.9):.3f} us")


def main() -> None:
    parser = argparse.ArgumentParser(description="Coletor serial de jitter M1 (NUCLEO-H723ZG #2)")
    parser.add_argument("--port", required=True, help="Porta COM da Nucleo #2 (ex.: COM6)")
    parser.add_argument("--baud", type=int, default=115200, help="Baudrate (padrao: 115200)")
    parser.add_argument("--count", type=int, default=10000, help="Numero de ciclos validos (padrao: 10000)")
    parser.add_argument("--warmup", type=int, default=10, help="Bordas iniciais descartadas (padrao: 10)")
    parser.add_argument("--out", required=True, help="Caminho do CSV de saida (ex.: firmware/data/jitter_idle.csv)")
    parser.add_argument("--no-reset", action="store_true", help="Nao enviar 'r' antes da coleta")
    args = parser.parse_args()

    collect(args.port, args.baud, args.count, args.warmup, pathlib.Path(args.out), not args.no_reset)


if __name__ == "__main__":
    main()
