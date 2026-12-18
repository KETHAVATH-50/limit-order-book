"""Exercise the text interface, including market-order expiry and rejects."""
import subprocess
import sys

book = sys.argv[1] if len(sys.argv) > 1 else "./build/baseline/book"

def check(commands, expected):
    actual = subprocess.check_output([book], input=commands, text=True)
    if actual != expected:
        raise AssertionError((actual, expected))

check("BUY bad 0 2\nBUY bad 10 0\nBUY bad 10 2\nMSELL S 5\nCANCEL bad\nBUY bad 10 1\nBOOK\n",
      "REJECT invalid-values\nREJECT invalid-values\nTRADE bad S 10 2\nEXPIRED S 3\n"
      "REJECT unknown-id\nREJECT duplicate-id\nEND\n")
check("SELL A 9 1\nSELL B 10 2\nMBUY C 4\nBOOK\n",
      "TRADE A C 9 1\nTRADE B C 10 2\nEXPIRED C 1\nEND\n")
check("BUY A 99 1\nBUY B 99 1\nMSELL E 1\nCANCEL B\nCANCEL B\nBOOK\n",
      "TRADE A E 99 1\nCANCELLED B\nREJECT unknown-id\nEND\n")
r = subprocess.run([book], input="BOOK\nBUY X typo 1\n", text=True, capture_output=True)
assert r.returncode and "line 2" in r.stderr
print("Replay edge cases passed.")
