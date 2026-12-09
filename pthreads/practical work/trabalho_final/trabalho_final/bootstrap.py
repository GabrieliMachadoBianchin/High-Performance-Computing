import argparse
import csv
import random
import statistics


def bootstrap_ci(values, B, rng):
    n = len(values)
    medians = []
    for _ in range(B):
        sample = rng.choices(values, k=n)
        medians.append(statistics.median(sample))
    medians.sort()
    lb = medians[int(0.025 * B) - 1]
    ub = medians[int(0.975 * B) - 1]
    return lb, ub


def main():
    parser = argparse.ArgumentParser(description="Mediana e IC 95% por bootstrap")
    parser.add_argument("csv_file")
    parser.add_argument("--B", type=int, default=10000)
    parser.add_argument("--seed", type=int, default=42)
    args = parser.parse_args()

    with open(args.csv_file, newline="") as f:
        rows = list(csv.DictReader(f))

    metrics = [col for col in rows[0].keys() if col != "run"]

    print("ficheiro: {}  |  n = {}  |  B = {}  |  seed = {}".format(
        args.csv_file, len(rows), args.B, args.seed))
    print("{:<8}{:>14}{:>14}{:>14}".format("métrica", "mediana", "lb", "ub"))

    for metric in metrics:
        values = [float(row[metric]) for row in rows]
        rng = random.Random(args.seed)
        median = statistics.median(values)
        lb, ub = bootstrap_ci(values, args.B, rng)
        print("{:<8}{:>14.8f}{:>14.8f}{:>14.8f}".format(metric, median, lb, ub))


if __name__ == "__main__":
    main()