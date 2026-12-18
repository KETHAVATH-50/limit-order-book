"""Independent scan-based oracle. Usage: python3 baseline/differential.py [first_seed] [count]"""
import random
import subprocess
import sys
from pathlib import Path

def run(seed):
    rng = random.Random(seed)
    live = []  # arrival order: [side, id, price, remaining]
    used = set()
    events, expected = [], []
    for step in range(1, 501):
        if rng.random() < 0.3:
            oid = rng.choice(live)[1] if live and rng.random() < 0.8 else step + 10000
            events.append(f"CANCEL {oid}")
            order = next((o for o in live if o[1] == oid), None)
            if order:
                live.remove(order)
                expected.append(f"CANCELLED {oid}")
            else:
                expected.append("REJECT unknown-id")
        else:
            side = rng.choice(["BUY", "SELL"])
            price, qty = rng.randint(97, 103), rng.randint(1, 12)
            oid = rng.randint(1, step) if rng.random() < 0.12 else step
            events.append(f"{side} {oid} {price} {qty}")
            if oid in used:
                expected.append("REJECT duplicate-id")
            else:
                used.add(oid)
                while qty:
                    eligible = [o for o in live if o[0] != side and
                                (o[2] <= price if side == "BUY" else o[2] >= price)]
                    if not eligible:
                        live.append([side, oid, price, qty])
                        break
                    # min/max returns the first order when prices tie.
                    select = min if side == "BUY" else max
                    maker = select(eligible, key=lambda o: o[2])
                    fill = min(qty, maker[3])
                    expected.append(f"TRADE {maker[1]} {oid} {maker[2]} {fill}")
                    maker[3] -= fill
                    qty -= fill
                    if not maker[3]:
                        live.remove(maker)
        events.append("BOOK")
        for side, label in [("BUY", "BID"), ("SELL", "ASK")]:
            orders = sorted((o for o in live if o[0] == side),
                            key=lambda o: o[2], reverse=(side == "BUY"))
            expected.extend(f"{label} {i} {p} {q}" for _, i, p, q in orders)
        expected.append("END")
    data = "\n".join(events) + "\n"
    result = subprocess.run(["./build/baseline/book"], input=data, text=True, capture_output=True)
    if result.returncode or result.stdout.splitlines() != expected:
        path = Path(f"failure-{seed}.txt")
        path.write_text(data)
        raise SystemExit(f"Mismatch on seed {seed}. Replay ./build/baseline/book {path}\n{result.stderr}")

if __name__ == "__main__":
    start = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 100
    for seed in range(start, start + count):
        run(seed)
    print(f"Passed {count} seeds, {500 * count} events.")
