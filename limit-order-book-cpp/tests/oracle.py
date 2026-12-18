"""Compare complete event output and every snapshot against a slow FIFO model."""
import random
import subprocess
import sys
from pathlib import Path

def generate(seed):
    rng = random.Random(seed)
    seen, live, expected, tape = set(), [], [], []
    for i in range(1,501):
        op = rng.choices(['LIMIT','MARKET','CANCEL','AMEND','IOC','FOK'], [52,9,15,14,5,5])[0]
        oid = str(i)
        if op in ('CANCEL','AMEND'):
            if live and rng.random() < .87:
                oid = rng.choice(live)[1]
        elif rng.random() < .1:
            oid = str(rng.randint(1,i))
        buy = bool(rng.randrange(2))
        price = rng.choice([1,63,64,4095,4096,65535]) if i%11 == 0 else rng.randint(97,103)
        qty = rng.randint(1,12)
        old = next((o for o in live if o[1] == oid),None)
        if old and op == 'AMEND' and rng.random() < .6:
            price = old[2]
        if op == 'CANCEL':
            tape.append('CANCEL '+oid)
        elif op == 'AMEND':
            tape.append(f'AMEND {oid} {price} {qty}')
        else:
            cmd = 'BUY' if buy else 'SELL'
            if op in ('IOC','FOK'):
                cmd=op+'_'+cmd
            tape.append(f'M{cmd} {oid} {qty}' if op == 'MARKET' else f'{cmd} {oid} {price} {qty}')
        if op in ('CANCEL','AMEND') and not old:
            expected.append('REJECT unknown-id')
        elif op == 'CANCEL':
            live.remove(old)
            expected.append('CANCELLED '+oid)
        elif op == 'AMEND' and old[2] == price and qty <= old[3]:
            old[3] = qty
        elif op != 'AMEND' and oid in seen:
            expected.append('REJECT duplicate-id')
        else:
            if op == 'AMEND':
                buy = old[0]
                live.remove(old)
            seen.add(oid)
            if op=='FOK':
                available=sum(o[3] for o in live if o[0]!=buy and (o[2]<=price if buy else o[2]>=price))
                if available<qty:
                    expected.append(f'EXPIRED {oid} {qty}')
                    qty=0
            while qty:
                eligible = [o for o in live if o[0] != buy and
                            (op == 'MARKET' or (o[2]<=price if buy else o[2]>=price))]
                if not eligible:
                    if op in ('MARKET','IOC'):
                        expected.append(f'EXPIRED {oid} {qty}')
                    else:
                        live.append([buy,oid,price,qty])
                    break
                maker = (min if buy else max)(eligible,key=lambda o:o[2])
                q = min(qty,maker[3])
                expected.append(f'TRADE {maker[1]} {oid} {maker[2]} {q}')
                maker[3] -= q
                qty -= q
                if not maker[3]:
                    live.remove(maker)
        tape.append('BOOK')
        for buy, label in [(True,'BID'),(False,'ASK')]:
            orders = sorted((o for o in live if o[0]==buy), key=lambda o:o[2], reverse=buy)
            expected.extend(f'{label} {oid} {price} {q}' for _,oid,price,q in orders)
        expected.append('END')
    return '\n'.join(tape)+'\n', '\n'.join(expected)+'\n'

if __name__ == '__main__':
    n = int(sys.argv[1]) if len(sys.argv)>1 else 100
    exe = sys.argv[2] if len(sys.argv)>2 else './build/book'
    for seed in range(n):
        tape, expected = generate(seed)
        for args in ([],['--map']):
            result = subprocess.run([exe]+args, input=tape, text=True, capture_output=True)
            if result.returncode or result.stdout != expected:
                Path('build/failure.txt').write_text(tape)
                Path('build/expected.txt').write_text(expected)
                Path('build/got.txt').write_text(result.stdout)
                raise SystemExit(f'Inspect build/failure.txt for seed {seed}, args {args}. {result.stderr}')
    print(f'Both engines matched the scan model on {n*500:,} events and snapshots ({n} seeds).')
