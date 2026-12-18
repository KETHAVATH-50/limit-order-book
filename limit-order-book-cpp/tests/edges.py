"""Exercise the text interface, including market-order expiry and rejects."""
import subprocess

def check(commands, expected):
    actual = subprocess.check_output(["./build/book"], input=commands, text=True)
    if actual != expected:
        raise AssertionError((actual, expected))

check("BUY bad 0 2\nBUY bad 10 0\nBUY bad 10 2\nMSELL S 5\nCANCEL bad\nBUY bad 10 1\nBOOK\n",
      "REJECT invalid-values\nREJECT invalid-values\nTRADE bad S 10 2\nEXPIRED S 3\n"
      "REJECT unknown-id\nREJECT duplicate-id\nEND\n")
check("SELL A 9 1\nSELL B 10 2\nMBUY C 4\nBOOK\n",
      "TRADE A C 9 1\nTRADE B C 10 2\nEXPIRED C 1\nEND\n")
check("BUY A 99 1\nBUY B 99 1\nMSELL E 1\nCANCEL B\nCANCEL B\nBOOK\n",
      "TRADE A E 99 1\nCANCELLED B\nREJECT unknown-id\nEND\n")
r = subprocess.run(["./build/book"], input="BOOK\nBUY X typo 1\n", text=True, capture_output=True)
assert r.returncode and "line 2" in r.stderr
print("Replay edge cases passed.")
check('SELL A 100 2\nSELL B 100 1\nSELL C 102 1\nBUY D 99 2\nTOP\nDEPTH\nFOK_BUY E 100 4\nIOC_BUY F 100 5\nBOOK\n',
      'BID 99 2\nASK 100 3\nEND\nBID 99 2\nASK 100 3\nASK 102 1\nEND\nEXPIRED E 4\nTRADE A F 100 2\nTRADE B F 100 1\nEXPIRED F 2\nBID D 99 2\nASK C 102 1\nEND\n')
check('SELL F 101 3\nBUY E 100 2\nSELL G 99 1\nBOOK\n','TRADE E G 100 1\nBID E 100 1\nASK F 101 3\nEND\n')
check('BUY A 100 3\nBUY B 100 5\nAMEND A 100 2\nMSELL C 1\nAMEND A 100 4\nMSELL D 2\nBOOK\n',
      'TRADE A C 100 1\nTRADE B D 100 2\nBID B 100 3\nBID A 100 4\nEND\n')
actual=subprocess.check_output(['./build/book','--quotes'],input='BUY A 98 3\nSELL B 101 7\nBUY C 98 2\n',text=True)
assert actual=='step,bid,bid_qty,ask,ask_qty\n2,98,3,101,7\n3,98,5,101,7\n'
